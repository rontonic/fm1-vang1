#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Deckard: the web simulator with MIDI for a DAW. The engine with -DDECKARD (the MIDI queue and controllers), and the page.
#   web/deckard/build.sh  ->  app/build/deckard/{index.html, worklet.js, amb.wasm}
set -e
cd "$(dirname "$0")/../.."
mkdir -p app/build/deckard
emcc -O2 -ffp-contract=off -std=gnu99 -Wall -Wextra -Wno-unused-function \
    -DEN_HOST -DDECKARD -Iapp/dsp -Ibase/include \
    --no-entry -sSTANDALONE_WASM -sSTACK_SIZE=262144 -sINITIAL_MEMORY=8388608 -sFILESYSTEM=0 \
    -o app/build/deckard/amb.wasm web/app/amb_api.c app/dsp/amb.c
python3 web/deckard/build.py app/build/deckard
echo "deckard: app/build/deckard ($(wc -c < app/build/deckard/amb.wasm) B wasm)"
