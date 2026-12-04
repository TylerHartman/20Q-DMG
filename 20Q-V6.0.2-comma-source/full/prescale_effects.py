"""Build gain-normalized effect banks from the exact encoded V5.9 assets."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'sfx.bin').read_bytes(); lut=(p/'scale.bin').read_bytes()
assert len(s)==11*16384 and len(lut)==16384
out=bytearray()
for target in range(1,8):
    for bank in range(11):
        b=bytearray(s[bank*16384:(bank+1)*16384])
        for block in range(960):
            g=b[15360+block]
            if g<target:
                off=(g*8+target)*256
                b[block*16:(block+1)*16]=bytes(b[block*16:(block+1)*16]).translate(lut[off:off+256])
        out+=b
(p/'scaled-sfx.bin').write_bytes(out)
assert len(out)==77*16384
