"""Execute the compiler's emitted PCM ISR assembly in a small CPU instruction model.
No physical hardware or PPU/APU emulation. Checks exact output and cursor control.
"""
from pathlib import Path
from measure_isr import ISR
import itertools,json,random
root=Path(__file__).resolve().parent.parent
m=ISR(root/'full/pcm-compiled.asm',root/'20Q-V6.0.5.gb');rom=m.rom
B=16384; lut=rom[79*B:80*B]
def sample(bank,addr):return rom[bank*B+addr-0x4000:bank*B+addr-0x4000+16]
def gain(bank,addr):return rom[bank*B+15360+(addr-0x4000)//16]
def get(name,n=1):a=m.sym[name];return int.from_bytes(m.mem[a:a+n],'little')
def mix(a,b):return (a|b)-(((a^b)&0xee)>>1)
def scale(x,low,high):return lut[(low*8+high)*256+x]
def check(mg,eg,ma,ea,mb,eb,left=100,music=1,ready=1):
 c=m.run(mg,eg,ma,ea,mb,eb,left=left,music=music,ready=ready)
 expected=sample(mb,ma) if music else sample(eb,ea)
 if music and left:
  expected=bytes(mix(scale(a,mg,eg) if mg<eg else a,scale(b,eg,mg) if eg<mg else b) for a,b in zip(expected,sample(eb,ea)))
 if music or left:
  a=m.sym['_mixed'];assert m.mem[a:a+16]==expected,(mg,eg,mb,eb,ma,ea,bytes(m.mem[a:a+16]).hex(),expected.hex())
  assert get('_pcm_gain')==17*(max(mg,eg) if music and left else mg if music else eg)
  assert get('_ready')==1
 else:
  assert get('_ready')==0
  if not ready: assert m.mem[0xff07]==0 and m.mem[0xff1a]==0
 if music:
  nb,na=mb,ma+16
  if na==0x7c00:nb+=1;na=0x4000
  if (nb,na)==(405,0x4050):nb,na=80,0x4000
  assert get('_pcm_bank',2)==nb and get('_pcm_addr',2)==na and get('_pcm_gain_addr',2)==0x7c00+(na-0x4000)//16
 if left:
  nb,na=eb,ea+16
  if na==0x7c00:nb+=1;na=0x4000
  assert get('_fx_bank')==nb and get('_fx_addr',2)==na and get('_fx_gain_addr',2)==0x7c00+(na-0x4000)//16
  assert get('_fx_left',2)==left-1
  if left==1:assert get('_fx_priority')==0
 return c
# Check every gain pair at every interesting combination of cursor boundaries.
m.synthetic=True
worst=0
for mg,eg in itertools.product(range(8),repeat=2):
 for mb,ma in [(80,0x4210),(80,0x4ff0),(255,0x7bf0),(405,0x4040)]:
  for ea in (0x4210,0x4ff0,0x7bf0):
   worst=max(worst,check(mg,eg,ma,ea,mb,64,left=1))
print('PASS: 768 synthetic gain/boundary cases, exact PCM output and cursor state; worst no-LCD-wait clocks',worst)
m.synthetic=False
fx=json.loads((root/'full/sfx.json').read_text())['effects']; rng=random.Random(2059)
# Exercise every real effect block against music at a deterministic varied offset.
count=0; worst_real=0
for e in fx:
 for i in range(e['blocks']):
  eb=e['bank']+i//960; ea=0x4000+(i%960)*16
  j=rng.randrange(312005); mb=80+j//960;ma=0x4000+(j%960)*16
  mg,eg=gain(mb,ma),gain(eb,ea)
  worst_real=max(worst_real,check(mg,eg,ma,ea,mb,eb,left=e['blocks']-i))
  check(mg,eg,ma,ea,mb,eb,left=e['blocks']-i,music=0)
  count+=1
print('PASS:',count,'effect blocks each in mixed and effect-only modes, bit-exact; worst no-LCD-wait clocks',worst_real)
for ready in (0,1):check(0,0,0x4000,0x4000,80,64,left=0,music=0,ready=ready)
check(gain(405,0x4040),0,0x4040,0x4000,405,64,left=0)
print('PASS: final-buffer drain, idle shutdown, soundtrack wrap, and MBC5 bank restoration')
# Every stored scaled block matches the original gain mapping for all seven targets.
for t in range(1,8):
 for e in fx:
  for i in range(e['blocks']):
   bank=e['bank']+i//960; addr=0x4000+(i%960)*16;g=gain(bank,addr)
   exp=bytes(scale(b,g,t) if g<t else b for b in sample(bank,addr))
   assert sample(406+(t-1)*11+bank-64,addr)==exp
print('PASS: all',count*7,'pre-scaled effect blocks')
