"""Verify raw source data and ROM tables; optional original decrypted PSP ELF.
Run from project root: python3 tests/verify_psp.py [path/to/20q.elf]
"""
import base64, json, struct, sys, re
from pathlib import Path
p=Path(__file__).resolve().parent.parent
D=json.loads((p/'websrc/data(2).js').read_text().split('=',1)[1].strip().rstrip(';'))
raw=base64.b64decode(D['matrix']);N=D['targetCount'];Q=D['questionCount'];R=D['rawQuestionCount'];O=D['rawQuestionOffset']
def cell(t,q):
    i=t*R+q
    return (raw[D['matrixOffset']+i//2]>>(4*(i%2)))&15
def flag(v):return ((v&8)>>3)|((v&7)>=3)*2
source_only='--source-only' in sys.argv
rom=(p/'20Q-V6.0.5.gb').read_bytes() if not source_only else bytes(16384)+(p/'full/banks.bin').read_bytes()
if not source_only: assert len(rom)==8388608
if not source_only: assert rom[0x147:0x14a]==bytes([0x1b,8,3])
if not source_only: assert rom[0x14d]==(-sum(rom[0x134:0x14d])-25)&255
if not source_only: assert int.from_bytes(rom[0x14e:0x150],'big')==(sum(rom)-sum(rom[0x14e:0x150]))%65536
if not source_only:
    bank_size = 16384
    for filename, first_bank, bank_count in (
        ('banks.bin', 1, 61),
        ('sfx.bin', 64, None),
        ('scale.bin', 79, 1),
        ('music.pcm', 80, None),
        ('scaled-sfx.bin', 406, 77),
    ):
        payload = (p / 'full' / filename).read_bytes()
        if bank_count is not None:
            length = bank_count * bank_size
            assert len(payload) >= length, filename
            payload = payload[:length]
        start = first_bank * bank_size
        assert payload and rom[start:start + len(payload)] == payload, filename
cats=[sum(flag(cell(t,j))<<(2*j) for j in range(4)) for t in range(N)]
header=(p/'full/initial.h').read_text(); packed=list(map(int,re.search(r'masks\[\] = \{([^}]+)\}',header)[1].split(',')))
assert cats==packed
for t in range(N):
    for q in range(Q):
        f=flag(cell(t,q+O))
        a=(20+t//128)*16384+(t%128)*92+q//4
        b=(1+q//20)*16384+(q%20)*771+t//4
        assert f==(rom[a]>>(2*(q%4)))&3==(rom[b]>>(2*(t%4)))&3
# Supply raw cells to the C regression harness without requiring original PSP file.
(p/'raw.bin').write_bytes(bytes(cell(t,q+O) for t in range(N) for q in range(Q)))
(p/'raw-categories.bin').write_bytes(bytes(cell(t,q) for t in range(N) for q in range(4)))
print(f'PASS: '+('packed source banks,' if source_only else 'ROM size/header/checksums,')+f' {N*Q:,} ordinary cells in both orientations, {N*4:,} category cells')
if len(sys.argv)>1 and not source_only:
    e=Path(sys.argv[1]).read_bytes()
    assert e[:4]==b'\x7fELF' and e.find(raw)==0xf73f1
    psp={}
    for i in range(12):
        code,_,side,bonus,penalty,*_=struct.unpack_from('<7I',e,0xc0+0x2045a0+28*i)
        psp[chr(code)]=(side,bonus,penalty)
    order='YNUPDSRWKITB';s=(p/'full/main.c').read_text()
    values=[list(map(int,re.search(r'\b'+a+r'\[\]=\{([^}]+)\}',s)[1].split(','))) for a in ('side','reward','cost')]
    assert all(psp[c]==tuple(v[i] for v in values) for i,c in enumerate(order))
    assert [chr(struct.unpack_from('<I',e,0xc0+0x204710+28*i)[0]) for i in range(5)]==list('UAVMO')
    assert [struct.unpack_from('<I',e,0xc0+0x2047b8+28*i)[0] for i in range(4)]==[255,78,89,67]
    print('PASS: original PSP data block byte-identical; all 12 response constants and category/guess tables verified')
