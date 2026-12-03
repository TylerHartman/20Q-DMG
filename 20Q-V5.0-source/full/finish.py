from pathlib import Path
p=Path(__file__).resolve().parent
rom=bytearray((p/'cart.gb').read_bytes())
assert len(rom)==4194304
assert not any(rom[16384:32768]) or all(b == 255 for b in rom[16384:32768]), 'fixed code overflow'
rom[16384:62*16384]=(p/'banks.bin').read_bytes()[:61*16384]
music=(p/'music.pcm').read_bytes()
assert len(music)<=3*1024*1024 and len(music)%16==0
assert all(b==255 for b in rom[64*16384:]), 'audio region overlaps linked code'
rom[64*16384:64*16384+len(music)]=music
sfx=(p/'sfx.bin').read_bytes()
assert 64*16384+len(music)<=217*16384 and 217*16384+len(sfx)<=len(rom)
rom[217*16384:217*16384+len(sfx)]=sfx
rom[0x134:0x143]=b'20Q V5.0 DMG'.ljust(15,b'\0')
rom[0x14d]=(-sum(rom[0x134:0x14d])-25)&255
rom[0x14e:0x150]=b'\0\0'
rom[0x14e:0x150]=(sum(rom)%65536).to_bytes(2,'big')
(p.parent/'20Q-V5.0.gb').write_bytes(rom)
