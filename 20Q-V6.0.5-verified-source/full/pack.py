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
banks=[bytearray(16384) for i in range(64)]
def flag(t,j):
    idx=t*d['rawQuestionCount']+j+d['rawQuestionOffset']
    v=(data[d['matrixOffset']+idx//2]>>(4*(idx%2)))&15
    return (v>>3)+2*((v&7)>=3)
flags=[bytes(flag(i,j) for j in range(q)) for i in range(n)]
def pack(row):
    out=bytearray((len(row)+3)//4)
    for i,v in enumerate(row): out[i//4]|=v<<(2*(i%4))
    return out
def block(bank,offset,value): banks[bank][offset:offset+len(value)]=value
for j in range(q): block(1+j//20,(j%20)*771,pack([r[j] for r in flags]))
for t,row in enumerate(flags): block(20+t//128,(t%128)*92,pack(row))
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
# PSP category scoring scans the four hidden columns (A,V,M,O).
cats = []
for t in range(n):
    cat = 0
    for j in range(4):
        idx=t*d['rawQuestionCount']+j
        v=(data[d['matrixOffset']+idx//2]>>(4*(idx%2)))&15
        cat |= ((v>>3)+2*((v&7)>=3))<<(2*j)
    cats.append(cat)
def category_bonus_penalty(cat, selected):
    bonus=penalty=0
    for j in range(4):
        f=(cat>>(2*j))&3
        m=2 if f&2 else 1
        if (f&1)==(j==selected): bonus+=3*m
        else: penalty+=m
    return bonus,penalty
openings=[]
cycle=(0,1,6,7,4,5,2,3)
def primary_category(mask):
    best, selected = 0, 4
    for j in range(4):
        v = (mask >> (2*j)) & 3
        if v & 1 and v > best:
            best, selected = v, j
    return selected
categories = [primary_category(mask) for mask in cats]
def opening_table(selected,phase,locked=False):
    if selected==4 and phase==0:
        pool=[(i,1) for i in range(n)]
    else:
        scores=[b-p for b,p in (category_bonus_penalty(c,selected) for c in cats)]
        if selected==4:
            scores=[0]*n
        if phase:
            scores=[min(-1,w+cycle[(i+phase)&7]) if w<0 else w+cycle[(i+phase)&7]
                    for i,w in enumerate(scores)]
        order=sorted((i for i in range(n) if not locked or categories[i]==selected),key=lambda i:(-scores[i],i))[:20]
        best=scores[order[0]];drop=int(best/3);keep=max(0,best-drop-32)
        pool=[(i,scores[i]-drop) for i in order if scores[i]>=0 and scores[i]-drop>keep]
        if not pool:pool=[(i,scores[i]) for i in order]
    splits=[]
    for j in range(q):
        sums=[0,0]
        for i,w in pool:
            f=flags[i][j]
            sums[f&1]+=w*(3 if f&2 else 1)
        noise=cycle[(j+phase+3)&7] if phase else 0
        splits.append((2*min(sums)-max(sums)+noise,j,*sums[::-1]))
    first=sorted(splits,key=lambda x:(-x[0],x[1]))[:6]
    return '{'+','.join('{%d,%d,%d,%d}'%(j,y,no,s) for s,j,y,no in first)+'}'
for phase in range(9):
    openings.append('{'+','.join(opening_table(c,phase) for c in range(5))+'}')
(path/'initial.h').write_text('static const Split opening[9][5][6] = {'+','.join(openings)+'};\n'
    +'static const Split locked_opening[9][4][6] = {'+','.join('{'+','.join(opening_table(c,phase,True) for c in range(4))+'}' for phase in range(9))+'};\n'
    +'static const uint8_t masks[] = {'+','.join(map(str,cats))+'};\n')
# Each of these otherwise unused database banks holds 500 offsets and strings.
lines = re.findall(r'^([0-9]{4})  (.+)$', (path/'quips.txt').read_text(), re.M)
assert [int(number) for number, _ in lines] == list(range(1, 1001))
assert len({quip for _, quip in lines}) == 1000
for half in range(2):
    bank = 57 + half
    assert not any(banks[bank])
    offset = 1000
    for i, (_, quip) in enumerate(lines[500*half:500*(half+1)]):
        encoded = quip.encode('ascii') + bytes(1)
        assert 2 <= len(encoded) <= 41 and offset + len(encoded) <= 16384
        block(bank, 2*i, struct.pack('<H', offset))
        block(bank, offset, encoded)
        offset += len(encoded)

(path/'banks.bin').write_bytes(b''.join(banks[1:]))
