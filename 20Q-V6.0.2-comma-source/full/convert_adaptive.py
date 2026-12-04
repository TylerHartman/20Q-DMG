#!/usr/bin/env python3
"""Full adaptive encoding, 960 aligned blocks plus gain bytes per bank. Input: original PSP audio directory."""
import sys,pathlib,subprocess,json,hashlib,numpy as np
from scipy.ndimage import maximum_filter1d
from scipy.signal import butter,sosfilt
from quantize import quantize, QUANTIZER
p=pathlib.Path(__file__).resolve().parent; src=pathlib.Path(sys.argv[1]); rate=32768

def encode(name,seed,first):
    path=src/name
    raw=subprocess.check_output(['ffmpeg','-v','error','-i',str(path),'-ac','1','-af','highpass=f=35,lowpass=f=7400,aresample=32768','-f','f32le','-'])
    x=np.frombuffer(raw,dtype='<f4').copy(); n=len(x); x/=np.max(np.abs(x))
    # Peak compressor, 8:1, -18 dBFS, 6 dB knee, 5/100 ms attack/release.
    raw=subprocess.check_output(['ffmpeg','-v','error','-f','f32le','-ar','32768','-ac','1','-i','-','-af','acompressor=threshold=0.12589254:ratio=8:attack=5:release=100:knee=2:detection=peak','-f','f32le','-'],input=x.astype('<f4').tobytes())
    y=np.frombuffer(raw,dtype='<f4').astype(float); makeup=1/np.max(np.abs(y)); y*=makeup
    y=np.pad(y,(0,(-n)%32)); b=y.reshape(-1,32)
    req=np.clip(np.ceil(np.max(np.abs(b),axis=1)*8/.90),1,8).astype(np.uint8)
    g=maximum_filter1d(req,size=17,mode='nearest')
    for i in range(1,len(g)):
        if g[i]<g[i-1] and i%16:g[i]=g[i-1]
    scale=np.repeat(g.astype(float)/8,32); q=quantize(np.clip(y/scale,-1,1),seed)
    z=np.roll(q.reshape(-1,32),1,axis=1); packed=(z[:,::2]<<4)|z[:,1::2]
    result=bytearray()
    for i in range(0,len(g),960):
        k=min(960,len(g)-i); bank=np.full(16384,255,np.uint8)
        bank[:k*16]=packed[i:i+k].ravel();bank[15360:15360+k]=g[i:i+k]-1; result+=bank.tobytes()
    model=(q.astype(float)/7.5-1)*scale
    error=10*np.log10(np.mean(sosfilt(butter(8,7400,fs=rate,output='sos'),model-y)**2))
    meta=dict(name=name,source_sha256=hashlib.sha256(path.read_bytes()).hexdigest(),samples=n,seconds=n/rate,blocks=len(g),bank=first,end_bank=first+len(g)//960,end_addr=0x4000+len(g)%960*16,banks=len(result)//16384,gain_counts=np.bincount(g,minlength=9).tolist(),makeup_gain=makeup,model_error_below_7400_dbfs=error)
    print(meta,flush=True);return result,meta
music,m=encode('20QPSPMusic.mp3',2058,80); (p/'music.pcm').write_bytes(music)
(p/'pcm_data.h').write_text(f'#define PCM_FIRST_BANK 80u\n#define PCM_END_BANK {m["end_bank"]}u\n#define PCM_END_ADDR 0x{m["end_addr"]:04X}u\n#define PCM_BLOCKS {m["blocks"]}UL\n#define PCM_BANK_END 0x7c00u\n#define PCM_GAIN_START 0x7c00u\n')
fx=bytearray(); effects=[]
for i,name in enumerate(['20q_move_sel_up_v02.vag','20q_select_feedback_v01.vag','20q_Win_v01.vag','20q_Lose_v01.vag']):
    r,e=encode(name,2059+i,64+len(fx)//16384);fx+=r;effects.append(e)
(p/'sfx.bin').write_bytes(fx)
(p/'sfx_data.h').write_text('static const uint8_t sfx_banks[4]={'+','.join(str(e['bank']) for e in effects)+'};\nstatic const uint16_t sfx_blocks[4]={'+','.join(str(e['blocks']) for e in effects)+'};\n')
assert 64+len(fx)//16384<=79 and 80+len(music)//16384<=512
lut=bytearray()
for low in range(1,9):
    for high in range(1,9):
        v=np.clip(np.rint(7.5+(np.arange(16)-7.5)*min(1.,low/high)),0,15).astype(np.uint8)
        lut+=bytes((int(v[i>>4])<<4)|int(v[i&15]) for i in range(256))
(p/'scale.bin').write_bytes(lut)
settings=dict(rate=rate,bit_depth=4,compression_ratio='8:1',threshold_dbfs=-18,knee_db=6,attack_ms=5,release_ms=100,quantizer=QUANTIZER,blocks_per_bank=960,model='centered ideal DAC; no restart/gain transients')
(p/'music.json').write_text(json.dumps(dict(settings,**m),indent=2)+'\n'); (p/'sfx.json').write_text(json.dumps(dict(settings,effects=effects),indent=2)+'\n')
