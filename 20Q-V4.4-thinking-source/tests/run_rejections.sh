#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
python3 tests/prepare.py
${CC:-cc} -O2 -std=c11 -Itests tests/test_rejections.c tests/opening.c tests/test_banks.s -o tests/test_rejections
./tests/test_rejections
