from pathlib import Path
from collections import Counter
import base64,json,struct
root=Path(__file__).resolve().parent.parent
rom=(root/'20Q_v3.gb').read_bytes()
old=json.loads((root/'websrc/data(2).js').read_text().split('=',1)[1].strip().rstrip(';'))
raw=base64.b64decode(old['matrix']); n=old['targetCount']; q=old['questionCount']
assert len(rom)==2*1024*1024 and rom[0x147:0x14a]==bytes((0x1b,6,3)),rom[0x147:0x14a].hex()
assert rom[0x14d]==(-sum(rom[0x134:0x14d])-25)&255
assert int.from_bytes(rom[0x14e:0x150],'big')==(sum(rom)-rom[0x14e]-rom[0x14f])&65535
assert rom[0x143]==0 # DMG only, not a GBC build
assert any(rom[62*16384:63*16384])
c=Counter()
for t in range(n):
    for j in range(q):
        idx=t*old['rawQuestionCount']+j+old['rawQuestionOffset']
        v=(raw[old['matrixOffset']+idx//2]>>(4*(idx&1)))&15
        a=(rom[(1+t//80)*16384+(t%80)*183+j//2]>>(4*(j&1)))&15
        b=(rom[(64+j//10)*16384+(j%10)*1542+t//2]>>(4*(t&1)))&15
        assert a==b==v,(t,j,a,b,v)
        c[v]+=1
for i,x in enumerate(old['targets']+old['questions']):
    bank,address=struct.unpack_from('<BH',rom,45*16384+3*i)
    loc=bank*16384+address-16384
    expected=(x['text']+('?' if i>=n else '')).encode('ascii','replace')+b'\0'
    assert rom[loc:loc+len(expected)]==expected
assert sum(c.values())==1125295
print('PASS: both matrix orientations match raw source exactly, all strings, header and global checksums.')
print('Raw counts:',dict(sorted(c.items())))
