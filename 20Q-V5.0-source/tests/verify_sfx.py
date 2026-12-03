"""Check actual packed effects and execute the compiled mixer in a tiny
instruction interpreter (only the opcodes used in that routine). Not an APU emulator."""
from pathlib import Path
import json, re, hashlib
p=Path(__file__).resolve().parent.parent
r=(p/'20Q-V5.0.gb').read_bytes(); f=p/'full'; meta=json.loads((f/'sfx.json').read_text()); data=(f/'sfx.bin').read_bytes()
assert r[217*16384:217*16384+len(data)]==data
assert meta['rate']==16384 and meta['bit_depth']==4
for e in meta['effects']:
    assert e['blocks']*16==e['bytes'] and (e['samples']+31)//32==e['blocks']
    off=e['bank']*16384; end=off+e['bytes']; assert 217*16384<=off<end<=223*16384
    assert r[off:end]==data[off-217*16384:end-217*16384]
    assert all(0<=b<=255 for b in r[off:end])
# Find the exact compiled routine by signature, then interpret its LR35902 instructions.
sig=bytes.fromhex('f5 c5 d5 e5 21'); starts=[i for i in range(0x4000) if r[i:i+len(sig)]==sig]; assert len(starts)==1
start=starts[0]; addr=int.from_bytes(r[start+5:start+7],'little'); mixed=int.from_bytes(r[start+11:start+13],'little')
# 65,536 possible packed music/effect byte pairs, grouped in 16-byte blocks.
# Execute the actual linked code, including LUT addressing, loop and register saves.
mem=bytearray(65536);mem[:0x4000]=r[:0x4000]
maxcycles=0
for m in range(256):
  for first in range(0,256,16):
    mem[addr:addr+2]=b'\x00\x40';mem[mixed:mixed+16]=bytes([m])*16;mem[0x4000:0x4010]=bytes(range(first,first+16))
    a=b=c=d=e=h=l=0;z=carry=False; stack=[];pc=start;cycles=0
    def push(v):stack.append(v)
    def pop():return stack.pop()
    while True:
      op=mem[pc];pc+=1;cycles+=4
      if op==0xf5:push((a<<8)|(128*z+16*carry));cycles+=12
      elif op==0xc5:push(b<<8|c);cycles+=12
      elif op==0xd5:push(d<<8|e);cycles+=12
      elif op==0xe5:push(h<<8|l);cycles+=12
      elif op in (0x21,0x11):
        lo,hi=mem[pc:pc+2];pc+=2;cycles+=8
        if op==0x21:l,h=lo,hi
        else:e,d=lo,hi
      elif op==0x2a:
        hl=h<<8|l;a=mem[hl];hl=(hl+1)&65535;h,l=hl>>8,hl&255;cycles+=4
      elif op==0x4f:c=a
      elif op==0x46:b=mem[h<<8|l];cycles+=4
      elif op==0x0a:a=mem[b<<8|c];cycles+=4
      elif op==0x03:bc=(b*256+c+1)&65535;b,c=bc>>8,bc&255;cycles+=4
      elif op==0x1a:a=mem[d<<8|e];cycles+=4
      elif op==0x47:b=a
      elif op==0xe6:a&=mem[pc];pc+=1;carry=False;z=a==0;cycles+=4
      elif op==0x6f:l=a
      elif op==0x0f:a=(a>>1)|((a&1)<<7);carry=bool(a&128);z=False
      elif op==0x85:total=a+l;a=total&255;carry=total>255;z=a==0
      elif op==0x84:total=a+h;a=total&255;carry=total>255;z=a==0
      elif op==0x7c:a=h
      elif op==0x79:a=c
      elif op==0xcb:assert mem[pc]==0x37;pc+=1;a=((a<<4)|(a>>4))&255;carry=False;z=a==0;cycles+=4
      elif op==0xb5:a|=l;carry=False;z=a==0
      elif op in (0xc6,0xce):
        total=a+mem[pc]+(carry if op==0xce else 0);pc+=1;a=total&255;carry=total>255;z=a==0;cycles+=4
      elif op==0x3e:a=mem[pc];pc+=1;cycles+=4
      elif op==0x67:h=a
      elif op==0x7e:a=mem[h<<8|l];cycles+=4
      elif op==0x78:a=b
      elif op==0x6e:l=mem[h<<8|l];cycles+=4
      elif op==0xf1:v=pop();a=v>>8;z=bool(v&128);carry=bool(v&16);cycles+=8
      elif op==0x12:mem[d<<8|e]=a;cycles+=4
      elif op==0x13:de=(d*256+e+1)&65535;d,e=de>>8,de&255;cycles+=4
      elif op==0xc1:v=pop();b,c=v>>8,v&255;cycles+=8
      elif op==0x7b:a=e
      elif op==0xfe:z=a==mem[pc];carry=a<mem[pc];pc+=1;cycles+=4
      elif op==0x20:
        rel=mem[pc];pc+=1;cycles+=4
        if not z:pc+=rel if rel<128 else rel-256;cycles+=4
      elif op==0xe1:v=pop();h,l=v>>8,v&255;cycles+=8
      elif op==0xd1:v=pop();d,e=v>>8,v&255;cycles+=8
      elif op==0xc9:cycles+=12;assert not stack;break
      else:raise AssertionError(hex(op))
    exp=bytes(((((m>>4)+(x>>4)+1)//2)<<4)|(((m&15)+(x&15)+1)//2) for x in range(first,first+16))
    assert mem[mixed:mixed+16]==exp
    maxcycles=max(maxcycles,cycles)
print(f'PASS: {len(meta["effects"])} PSP effect assets, {sum(e["bytes"] for e in meta["effects"]):,} packed bytes, all 65,536 packed-byte input combinations on compiled mixer, {maxcycles} CPU clocks per mixer call (excludes ISR, LCD and copying).')
