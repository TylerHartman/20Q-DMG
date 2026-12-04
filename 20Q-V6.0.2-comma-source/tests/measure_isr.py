"""Instruction-level cycle model of SDCC PCM ISR, no PPU/APU emulation.
Usage: python measure_isr.py old.asm old.gb new.asm new.gb
Tests gain combinations, bank boundaries, effect termination and soundtrack wrap.
"""
import re,sys,itertools
from pathlib import Path
class ISR:
 def __init__(self,asm,rom):
  self.rom=Path(rom).read_bytes(); self.sym={'_rROMB0':0x2000,'_rROMB1':0x3000,'__current_bank':0xff90,'_NR30_REG':0xff1a,'_TAC_REG':0xff07,'_LCDC_REG':0xff40,'_STAT_REG':0xff41,'_LY_REG':0xff44}; self.labels={}; self.code=[]; a=0xd000; data=False; name=None
  for line in Path(asm).read_text().splitlines():
   line=line.split(';')[0].strip().lower() # compiler symbols are mostly lower-case; normalize all
   if line.startswith('.area'):
    data=line.split()[1]=='_data'; continue
   if not line:continue
   if line.endswith(':'):
    name=line.rstrip(':'); self.labels[name]=len(self.code); continue
   if line.startswith('.ds') and data:
    self.sym[name]=a; a+=int(line.split()[1]); continue
   if not line.startswith('.'):
    op,*rest=line.split(None,1); self.code.append((op,re.sub(r'\s+','',rest[0]).split(',') if rest else []))
  self.sym={k.lower():v for k,v in self.sym.items()}
 def expr(self,s):
  s=s.strip('#'); lo=s.startswith('<'); hi=s.startswith('>'); s=s.lstrip('<>').strip('()'); parts=s.split('+'); x=sum(self.sym[p] if p in self.sym else int(p,0) for p in parts); return (x&255 if lo else x>>8 if hi else x)
 def r16(self,s):
  if s=='sp':return self.sp
  if s=='af':return self.r['a']*256+int(self.z)*128+int(self.c)*16
  return self.r[s[0]]*256+self.r[s[1]]
 def w16(self,s,x):
  x&=65535
  if s=='sp':self.sp=x
  elif s=='af':self.r['a']=x>>8;self.z=bool(x&128);self.c=bool(x&16)
  else:self.r[s[0]]=x>>8;self.r[s[1]]=x&255
 def read(self,a):
  if 0x4000<=a<0x8000:return self.override.get((self.bank,a),self.rom[self.bank*16384+a-0x4000])
  return self.mem[a]
 def write(self,a,v):
  if a==0x2000:self.bank=(self.bank&256)|v
  elif a==0x3000:self.bank=(self.bank&255)|((v&1)<<8)
  else:self.mem[a]=v
 def addr(self,s):
  s=s[1:-1]; r=s.rstrip('+-')
  if r in ('bc','de','hl'):
   a=self.r16(r)
   if r!=s:self.w16(r,a+(1 if s.endswith('+') else -1))
   return a
  return self.expr(s)
 def get(self,s):
  if s in self.r:return self.r[s]
  if s in ('bc','de','hl','af','sp'):return self.r16(s)
  if s.startswith('('):return self.read(self.addr(s))
  return self.expr(s)
 def set(self,s,v):
  if s in self.r:self.r[s]=v&255
  elif s in ('bc','de','hl','af','sp'):self.w16(s,v)
  else:self.write(self.addr(s),v&255)
 def cost(self,s):
  if s in self.r:return 4
  if s.startswith('('):return 8 if s[1:-1] in ('hl','de','bc','hl+','hl-') else 16
  return 8
 def push(self,v):self.sp-=2;self.mem[self.sp]=v&255;self.mem[self.sp+1]=v>>8
 def pop(self):v=self.read(self.sp)|(self.read(self.sp+1)<<8);self.sp+=2;return v
 def run(self,mg,eg,ma,ea,mb,eb,left=100,music=1,ready=1):
  self.r=dict.fromkeys('abcdefhl',0);self.sp=0xdf00; self.z=self.c=False; self.mem=bytearray(65536);self.bank=45; self.override={}; self.mem[0xff90]=45;self.mem[0xff07]=6;self.mem[0xff1a]=128 if ready else 0
  def var(name,v,n=1):self.mem[self.sym[name]:self.sym[name]+n]=v.to_bytes(n,'little')
  for n,v in [('_pcm_mode',music),('_pcm_no_vram',1),('_ready',ready),('_fx_bank',eb),('_fx_priority',1),('_pcm_gain',0x77)]:var(n,v)
  mga=0x7c00+(ma-0x4000)//16; ega=0x7c00+(ea-0x4000)//16
  for n,v in [('_pcm_bank',mb),('_pcm_addr',ma),('_pcm_gain_addr',mga),('_fx_addr',ea),('_fx_gain_addr',ega),('_fx_left',left)]:var(n,v,2)
  self.override[(mb,mga)]=mg;self.override[(eb,ega)]=eg
  # Override PCM of pre-scaled variant only for synthetic gain tests.
  if eg<mg and getattr(self,'synthetic',False):
   base=79*16384+(eg*8+mg)*256; variant=406+(mg-1)*11+(eb-64)
   for i in range(16):self.override[(variant,ea+i)]=self.rom[base+self.rom[eb*16384+ea-0x4000+i]]
  pc=self.labels['_pcm_timer'];cycles=36;steps=0
  while True:
   steps+=1;assert steps<5000
   op,args=self.code[pc];pc+=1
   x=args[0] if args else ''; y=args[1] if len(args)>1 else ''
   if op=='ld':
    v=self.get(y)
    if y=='sp' and x.startswith('('):
     addr=self.addr(x);self.write(addr,v&255);self.write(addr+1,v>>8);cycles+=20;continue
    self.set(x,v)
    if x in ('bc','de','hl','sp'):cycles+=12 if y.startswith('#') else 8
    elif x.startswith('('):cycles+= (12 if y.startswith('#') else 8) if x[1:-1] in ('hl','hl+','hl-','de','bc') else 16
    else:cycles+=self.cost(y)
   elif op=='ldh':
    if x.startswith('('):self.write(self.addr(x)|0xff00,self.get(y))
    else:self.set(x,self.read(self.addr(y)|0xff00))
    cycles+=12
   elif op=='ldhl':self.w16('hl',self.sp+self.expr(y));cycles+=12
   elif op in ('push','pop'):
    if op=='push':self.push(self.r16(x));cycles+=16
    else:self.w16(x,self.pop());cycles+=12
   elif op in ('inc','dec'):
    v=self.get(x)+(1 if op=='inc' else -1);self.set(x,v)
    if x in ('bc','de','hl','sp'):cycles+=8
    else:self.z=(v&255)==0;cycles+=12 if x.startswith('(') else 4
   elif op in ('add','adc','sub','and','or','xor','cp'):
    a=self.get(x); b=self.get(y)
    if x=='hl':self.w16(x,a+b);self.c=a+b>65535;cycles+=8;continue
    if op=='add':v=a+b
    elif op=='adc':v=a+b+self.c
    elif op in ('sub','cp'):v=a-b
    elif op=='and':v=a&b
    elif op=='or':v=a|b
    else:v=a^b
    self.c=v<0 or v>255;self.z=(v&255)==0
    if op!='cp':self.set(x,v)
    cycles+=self.cost(y)
   elif op in ('swap','rrca','rlca'):
    a=self.get(x or 'a');self.c=bool(a&1) if op=='rrca' else bool(a&128) if op=='rlca' else False
    v=((a>>4)|(a<<4)) if op=='swap' else ((a>>1)|(a<<7)) if op=='rrca' else ((a<<1)|(a>>7));self.set(x or 'a',v);self.z=(v&255)==0 if op=='swap' else False;cycles+=8 if op=='swap' else 4
   elif op=='bit':self.z=not(self.get(y)&(1<<int(x)));cycles+=8
   elif op in ('jr','jp'):
    take=not y or {'z':self.z,'nz':not self.z,'c':self.c,'nc':not self.c}[x]
    if take:pc=self.labels[y or x]
    cycles+=(12 if take else 8) if op=='jr' else (16 if take else 12)
   elif op=='call':self.push(pc);pc=self.labels[x];cycles+=24
   elif op=='ret':pc=self.pop();cycles+=16
   elif op=='reti':cycles+=16;break
   else:raise ValueError(op)
  assert self.bank==45 and self.sp==0xdf00
  return cycles
if __name__=='__main__':
 for asm,rom in zip(sys.argv[1::2],sys.argv[2::2]):
  m=ISR(asm,rom)
  print(rom)
  for name,opts in [('music only',dict(left=0)),('effect only',dict(music=0)),('equal gain',{}),('music quieter',{}),('effect quieter',{})]:
   vals=[m.run(a,b,0x4210,0x4210,80,64,**opts) for a,b in itertools.product(range(8),repeat=2) if name not in ('equal gain','music quieter','effect quieter') or (a==b if name=='equal gain' else a<b if name=='music quieter' else a>b)]
   print(name,min(vals),max(vals))
  vals=[(m.run(a,b,ma,ea,mb,64,left=1),a,b,hex(ma),hex(ea),mb) for a,b in itertools.product(range(8),repeat=2) for ma,mb in [(0x4210,80),(0x4ff0,80),(0x7bf0,255),(0x4040,405)] for ea in [0x4210,0x4ff0,0x7bf0]]
  print('worst tested (including boundary and final effect):',max(vals))
