#!/usr/bin/env python3
"""Generate a 16,384 Hz mono 4-bit PCM stream from the supplied soundtrack.
Each 32-sample block is rotated for DMG CH3's first fetch (sample index 1).
Usage: python3 convert_audio.py /path/to/20QPSPMusic.mp3
"""
import sys, subprocess, pathlib, json, hashlib
import numpy as np
p=pathlib.Path(__file__).resolve().parent
source=pathlib.Path(sys.argv[1])
rate=16384
raw=subprocess.check_output(['ffmpeg','-v','error','-i',str(source),'-ac','1','-af','highpass=f=35,lowpass=f=7400,aresample=16384','-f','f32le','-'])
x=np.frombuffer(raw,dtype='<f4').astype(np.float64)
# Peak normalization to the full quantizer range; no overdrive or clipping.
peak=float(np.max(np.abs(x)))
x=x*(1.0/peak)
y=np.clip(np.rint((x+1)*7.5),0,15).astype(np.uint8)
length=len(y); pad=(-length)%32
if pad:y=np.pad(y,(0,pad),constant_values=8)
blocks=y.reshape(-1,32)
# At trigger the DMG retains the old output; the first new sample fetched is index 1.
# Put the final sample at index 0 and the first sample at index 1.
z=np.roll(blocks,1,axis=1)
b=(z[:,::2]<<4)|z[:,1::2]
packed=b.tobytes()
(p/'music.pcm').write_bytes(packed)
base=64; end_bank=base+len(packed)//16384; end_addr=0x4000+len(packed)%16384
assert len(packed)<=3*1024*1024 and end_bank<=255
(p/'pcm_data.h').write_text(f'#define PCM_FIRST_BANK {base}u\n#define PCM_END_BANK {end_bank}u\n#define PCM_END_ADDR 0x{end_addr:04X}u\n#define PCM_BLOCKS {len(packed)//16}UL\n')
meta={'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'sample_rate':rate,'bit_depth':4,'channels':1,'unpadded_samples':length,'padding_samples':pad,'packed_bytes':len(packed),'duration_seconds':length/rate,'block_count':len(packed)//16,'first_bank':base,'end_bank_exclusive_position':end_bank,'end_address_exclusive':end_addr,'peak_gain':1.0/peak,'normalized_peak':1.0,'lowpass_hz':7400,'master_volume_register':119,'packing':'32-sample blocks rotated one nibble right for DMG CH3'}
(p/'music.json').write_text(json.dumps(meta,indent=2)+'\n');print(meta)
# Reference WAV contains the unrotated, quantized samples, not a hardware capture.
import wave
with wave.open(str(p/'reference.wav'),'wb') as w:
 w.setnchannels(1);w.setsampwidth(2);w.setframerate(rate);w.writeframes(np.rint((y[:length].astype(float)/7.5-1)*32767).astype('<i2').tobytes())
