from pathlib import Path
p=Path(__file__).resolve().parent
rom=bytearray((p/'cart.gb').read_bytes())
assert len(rom)==1048576
assert not any(rom[16384:32768]) or all(b == 255 for b in rom[16384:32768]), 'fixed code overflow'
rom[16384:62*16384]=(p/'banks.bin').read_bytes()[:61*16384]
rom[0x134:0x143]=b'20Q V4.4 DMG'.ljust(15,b'\0')
rom[0x14d]=(-sum(rom[0x134:0x14d])-25)&255
rom[0x14e:0x150]=b'\0\0'
rom[0x14e:0x150]=(sum(rom)%65536).to_bytes(2,'big')
(p.parent/'20Q-V4.4.gb').write_bytes(rom)
