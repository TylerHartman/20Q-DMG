"""Offline 4-bit second-order error feedback encoder, with deterministic dither."""
import numpy as np
from numba import njit
@njit
def _encode(levels, dither):
    y=np.empty(len(levels),np.uint8)
    e1=e2=0.0
    for i in range(len(levels)):
        v=levels[i]+1.5*e1-0.6*e2
        q=max(0,min(15,int(v+dither[i]+0.5)))
        y[i]=q
        e2=e1
        e1=max(-0.75,min(0.75,v-q))
    return y

def quantize(x, seed):
    rng=np.random.default_rng(seed)
    return _encode((x+1)*7.5,0.12*(rng.random(len(x))-rng.random(len(x))))
QUANTIZER='second-order error feedback (1.5, -0.6), +/-0.12 LSB TPDF dither, bounded error +/-0.75 LSB'
