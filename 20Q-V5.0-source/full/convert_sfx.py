#!/usr/bin/env python3
"""Convert the four original PSP VAG effects to bank-aligned DMG CH3 blocks."""
import sys, subprocess, pathlib, json, hashlib
import numpy as np
p=pathlib.Path(__file__).resolve().parent
src=pathlib.Path(sys.argv[1]); first=217; data=bytearray(); meta=[]
files=['20q_move_sel_up_v02.vag','20q_select_feedback_v01.vag','20q_Win_v01.vag','20q_Lose_v01.vag']
for name in files:
    source=src/name
    raw=subprocess.check_output(['ffmpeg','-v','error','-i',str(source),'-ac','1','-af','highpass=f=35,lowpass=f=7400,aresample=16384','-f','f32le','-'])
    x=np.frombuffer(raw,dtype='<f4').astype(np.float64)
    peak=float(np.max(np.abs(x))); x/=peak
    y=np.rint((x+1)*7.5).clip(0,15).astype(np.uint8)
    n=len(y); y=np.pad(y,(0,(-n)%32),constant_values=8)
    z=np.roll(y.reshape(-1,32),1,axis=1); packed=((z[:,::2]<<4)|z[:,1::2]).tobytes()
    bank=first+len(data)//16384
    meta.append(dict(name=name,source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),bank=bank,blocks=len(packed)//16,samples=n,bytes=len(packed),seconds=n/16384,peak_gain=1/peak))
    data+=packed;data+=bytes([0x88])*((-len(data))%16384)
assert first*16384+len(data)<=4194304
(p/'sfx.bin').write_bytes(data)
# 1/3 music + 2/3 effect, no saturation; effect absent means bypass LUT.
L=[]
for m in range(16):
    for e in range(16):
        L.append(round((m+2*e)/3))
(p/'sfx_data.h').write_text('#define SFX_FIRST_BANK 217u\nstatic const uint8_t sfx_banks[4]={'+','.join(str(x['bank']) for x in meta)+'};\nstatic const uint16_t sfx_blocks[4]={'+','.join(str(x['blocks']) for x in meta)+'};\nstatic const uint8_t mix_lut[256]={\n'+',\n'.join(','.join(map(str,L[i:i+16])) for i in range(0,256,16))+'\n};\n')
(p/'sfx.json').write_text(json.dumps(dict(rate=16384,bit_depth=4,first_bank=first,padded_bytes=len(data),effects=meta),indent=2)+'\n')
print(meta)
