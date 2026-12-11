#!/bin/sh
# Host tests of the GAME LOGIC on a PC (no AVR, no hardware): the lower layers are replaced by stubs.
cd "$(dirname "$0")" || exit 1
OUT=${TMPDIR:-/tmp}
for t in tetris invaders; do
  gcc -std=gnu99 -Wall -Wno-unused-function -I fake -I ../src -DDISPLAY_PROFILE=2 -o $OUT/test_$t test_$t.c || exit 1
  $OUT/test_$t || exit 1
done
