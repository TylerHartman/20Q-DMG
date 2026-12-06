from pathlib import Path
from PIL import Image
p=Path(__file__).resolve().parent
im=Image.open(p/'splash_v8.png')
assert im.size==(160,144) and im.mode=='P' and {c for _,c in im.getcolors()}==set(range(4))
tiles=[]; ids=[]; lookup={}
for y in range(0,144,8):
 for x in range(0,160,8):
  t=bytes(sum(((im.getpixel((x+i,y+j))>>k)&1)<<(7-i) for i in range(8)) for j in range(8) for k in range(2))
  if t not in lookup: lookup[t]=len(tiles);tiles.append(t)
  ids.append(lookup[t])
assert len(tiles)<256
for n,t in enumerate(ids):
 for y in range(8):
  for x in range(8):
   assert (((tiles[t][2*y]>>(7-x))&1)|(((tiles[t][2*y+1]>>(7-x))&1)<<1))==im.getpixel((n%20*8+x,n//20*8+y))
def arr(name,data):
 return 'static const uint8_t '+name+'[] = {\n'+''.join('    '+','.join(f'0x{v:02x}' for v in data[i:i+16])+',\n' for i in range(0,len(data),16))+'};\n'
(p/'splash_data.h').write_text(f'/* Generated from splash_v8.png. */\n#define SPLASH_TILES {len(tiles)}\n'+arr('splash_tiles',b''.join(tiles))+arr('splash_map',ids))
print(f'{len(tiles)} tiles; {16*len(tiles)+len(ids)} bytes; pixel round-trip verified')
