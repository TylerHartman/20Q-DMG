#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
python3 tests/verify_rom.py
python3 tests/prepare.py
${CC:-cc} -O2 -std=c11 -Itests tests/test_engine.c tests/opening.c tests/test_banks.s -o tests/test_engine
./tests/test_engine
