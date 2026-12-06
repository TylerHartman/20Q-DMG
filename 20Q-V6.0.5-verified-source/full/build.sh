#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 pack.py
python3 make_splash.py
python3 prescale_effects.py
"${GBDK_HOME:-/opt/gbdk}/bin/lcc" -Wf--opt-code-size -Wf--max-allocs-per-node -Wf10000 -Wm-yc -Wl-yt0x1B -Wl-ya4 -Wl-yo512 -Wl-m -o cart.gb main.c opening.c pcm.c pcm_control.c splash.c
"${GBDK_HOME:-/opt/gbdk}/bin/lcc" -S -Wf--opt-code-size -Wf--max-allocs-per-node -Wf10000 -o pcm-compiled.asm pcm.c
python3 finish.py
# Only the packed ROM at the project root is playable.
rm -f cart.gb
