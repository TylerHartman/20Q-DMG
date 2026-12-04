from pathlib import Path
p=Path(__file__).resolve().parent
rom=bytearray((p/'cart.gb').read_bytes())
assert len(rom)==8388608
assert not any(rom[16384:32768]) or all(b == 255 for b in rom[16384:32768]), 'fixed code overflow'
rom[16384:62*16384]=(p/'banks.bin').read_bytes()[:61*16384]
music=(p/'music.pcm').read_bytes()
sfx=(p/'sfx.bin').read_bytes()
scale=(p/'scale.bin').read_bytes()
assert len(music)%16384==0 and 80*16384+len(music)<=len(rom)
assert len(sfx)%16384==0 and len(sfx)<=15*16384 and len(scale)==16384
assert all(b==255 for b in rom[64*16384:]), 'audio region overlaps linked code'
rom[64*16384:64*16384+len(sfx)]=sfx
rom[79*16384:80*16384]=scale
rom[80*16384:80*16384+len(music)]=music
scaled=(p/'scaled-sfx.bin').read_bytes()
assert len(scaled)==77*16384 and 80*16384+len(music)<=406*16384
rom[406*16384:483*16384]=scaled
import re
# Fixed-bank code must not overlap data bank 1.
m=re.search(r"^_GSFINAL\s+([0-9A-F]+)\s+([0-9A-F]+)", (p/'cart.map').read_text(),re.M)
assert m and int(m[1],16)+int(m[2],16)<=0x4000
rom[0x134:0x143]=b'20Q V6.0.2'.ljust(15,b'\0')
rom[0x143]=0x80 # Dual-mode DMG/CGB
rom[0x14d]=(-sum(rom[0x134:0x14d])-25)&255
rom[0x14e:0x150]=b'\0\0'
rom[0x14e:0x150]=(sum(rom)%65536).to_bytes(2,'big')
(p.parent/'20Q-V6.0.2.gb').write_bytes(rom)
