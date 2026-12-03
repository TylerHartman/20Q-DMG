"""Pack supplied web assets into MBC5 ROM banks. Run before compiling."""
import base64, json, struct, re
from pathlib import Path
path=Path(__file__).resolve().parent
def js(name):
    text=(path.parent/'websrc'/name).read_text()
    return json.loads(text.split('=',1)[1].strip().rstrip(';'))
d=js('data(2).js')
layout=json.loads(re.sub(r'(\w+):',r'"\1":',(path.parent/'websrc'/'layout.js').read_text().split('=',1)[1].strip().rstrip(';')))
n,q=d['targetCount'],d['questionCount']
data=base64.b64decode(d['matrix'])
banks=[bytearray(16384) for i in range(128)]
def flag(t,j):
    idx=t*d['rawQuestionCount']+j+d['rawQuestionOffset']
    v=(data[d['matrixOffset']+idx//2]>>(4*(idx%2)))&15
    return v
flags=[bytes(flag(i,j) for j in range(q)) for i in range(n)]
def pack(row):
    out=bytearray((len(row)+1)//2)
    for i,v in enumerate(row): out[i//2]|=v<<(4*(i%2))
    return out
def block(bank,offset,value):
    assert bank!=62 and 0<=offset<=16384-len(value)
    banks[bank][offset:offset+len(value)]=value
for j in range(q): block(64+j//10,(j%10)*1542,pack([r[j] for r in flags]))
for t,row in enumerate(flags): block(1+t//80,(t%80)*183,pack(row))
bank=46; off=0
for i,x in enumerate(d['targets']+d['questions']):
    value=(x['text']+('?' if i>=n else '')).encode('ascii','replace')+b'\0'
    if off+len(value)>16384: bank+=1;off=0
    block(45,i*3,struct.pack('<BH',bank,off+16384))
    block(bank,off,value);off+=len(value)
for rank,i in enumerate(sorted(range(n),key=lambda i:re.sub(r'^(a |an |the )','',d['targets'][i]['text'].lower()))):
    block(56,2*rank,struct.pack('<H',i))
for i in range(n):
    x,y=layout['xy'][2*i:2*i+2]; block(55,i*2,bytes([round(x*79/layout['width']),round(y*63/layout['height'])]))
masks = []
for target in range(n):
    mask = 0
    for category in range(3):
        cell = target * d['rawQuestionCount'] + category
        if data[d['matrixOffset'] + cell // 2] & (8 << (4 * (cell % 2))):
            mask |= 1 << category
    masks.append(mask)

openings = []
for category in range(5):
    rows = [row for row, mask in zip(flags, masks)
            if category == 4 or (mask == 0 if category == 3 else mask & (1 << category))]
    splits = []
    for j in range(q):
        sums = [0, 0]
        for row in rows:
            f = row[j]
            sums[f >> 3] += (0,1,2,3,6,6,6,6)[f & 7]
        splits.append((2 * min(sums) - max(sums), j, *sums[::-1]))
    first = sorted(splits, key=lambda x: (-x[0], x[1]))[:6]
    openings.append('{' + ','.join('{%d,%d,%d,%d}' % (j,y,no,s) for s,j,y,no in first) + '}')
(path/'initial.h').write_text('static const Split opening[5][6] = {' + ','.join(openings) + '};\n'
    + 'static const uint8_t masks[] = {' + ','.join(map(str,masks)) + '};\n')
(path/'banks.bin').write_bytes(b''.join(banks[1:]))
