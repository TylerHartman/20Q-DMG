#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
python3 full/pack.py
python3 tests/verify_psp.py "$@"
python3 tests/prepare.py
for t in test_opening test_v43 test_rejections test_early test_menu_ui test_category_lock comparison; do
  ${CC:-cc} -O3 -std=c11 -Itests tests/$t.c tests/opening.c tests/test_banks.s -o tests/$t
  if [ "$t" != comparison ]; then ./tests/$t; fi
done
