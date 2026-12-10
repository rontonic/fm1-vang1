#!/bin/sh
# Builds the note test: for Linux (and runs the little host test) and for Windows (.clap = a DLL), with zig as the compiler.
set -e
cd "$(dirname "$0")"
INC="-I../third_party/clap/include"
mkdir -p build
CC="python3 -m ziglang cc"
$CC -O2 -Wall -Wextra -std=c11 $INC -shared -fPIC -o build/notetest-linux.clap notetest.c
gcc -O1 -Wall -std=gnu11 $INC -o build/hosttest hosttest.c -ldl
./build/hosttest build/notetest-linux.clap > build/hosttest.log
$CC -O2 -Wall -Wextra -std=c11 $INC -shared -target x86_64-windows-gnu -o build/fm1-vang1-notetest.clap notetest.c
ls -la build/*.clap
