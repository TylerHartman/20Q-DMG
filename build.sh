#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 build_writeup.py
python3 pack.py
"${GBDK_HOME:-/opt/gbdk}/bin/lcc" -Wf--opt-code-size -Wf--max-allocs-per-node -Wf10000 -Wl-yt0x1B -Wl-ya4 -Wl-yo64 -Wl-m -o cart.gb main.c opening.c
python3 finish.py
