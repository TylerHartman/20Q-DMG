from pathlib import Path
p=Path(__file__).resolve().parent
rom=bytearray((p/'cart.gb').read_bytes())
assert len(rom)==2097152
for bank in range(1,128):
    if bank!=62:
        page=rom[bank*16384:(bank+1)*16384]
        assert len(set(page))==1 and page[0] in (0,255), f'code overlaps data bank {bank}'
banks=(p/'banks.bin').read_bytes()
for b in range(1,128):
    if b!=62: rom[b*16384:(b+1)*16384]=banks[(b-1)*16384:b*16384]
rom[0x134:0x143]=b'20Q DMG V3'.ljust(15,b'\0')
rom[0x14d]=(-sum(rom[0x134:0x14d])-25)&255
rom[0x14e:0x150]=b'\0\0'
rom[0x14e:0x150]=(sum(rom)%65536).to_bytes(2,'big')
(p.parent/'20Q_v3.gb').write_bytes(rom)
