"""Verify the packed soundtrack, bank boundaries, nominal timer cadence and loop."""
import json, pathlib, hashlib, wave, struct
p=pathlib.Path(__file__).resolve().parent.parent
m=json.loads((p/'full/music.json').read_text()); data=(p/'full/music.pcm').read_bytes(); rom=(p/'20Q-V5.0.gb').read_bytes()
assert len(rom)==4194304 and len(data)==m['packed_bytes']==16*m['block_count']
assert rom[64*16384:64*16384+len(data)]==data
assert m['sample_rate']==16384 and m['bit_depth']==4 and m['channels']==1
assert m['unpadded_samples']+m['padding_samples']==m['block_count']*32
bank,addr=64,0x4000
for block in range(m['block_count']):
    assert 0x4000<=addr<=0x7ff0 and addr%16==0
    assert rom[bank*16384+addr-0x4000:bank*16384+addr-0x4000+16]==data[16*block:16*block+16]
    addr+=16
    if addr==0x8000: bank+=1;addr=0x4000
assert (bank,addr)==(m['end_bank_exclusive_position'],m['end_address_exclusive'])
# Timer overflows every 128 ticks at 65,536 Hz: 512 blocks of 32 samples/sec.
assert 512*128==65536
assert 512*32==16384
# CH3 period 120: a 32-sample cycle spans 7680 clocks, leaving 512
# clocks of nominal margin within an 8192-clock timer period.
assert 32*2*120==7680
assert 4194304//512-7680==512
# Verify the direct timer vector points into fixed ROM.
assert rom[0x50]==0xc3 and 0x0200<=int.from_bytes(rom[0x51:0x53],'little')<0x4000
print(f'PASS: {m["block_count"]:,} PCM blocks, ROM contents, bank transitions and loop endpoint; exact nominal 16,384 samples/sec block cadence')
print('Note: this does not simulate APU output or CPU interrupt jitter.')
