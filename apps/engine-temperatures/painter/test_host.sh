#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# build the compositor with a host compiler and verify the resulting PNGs
set -eu
module=$1
root=$module/../../..
art=${2:-"$root/build/engine-temperatures/preview-art"}
if test -f "$art/art.bin"; then
    cp "$art/art.S" "$art/art.bin" .
    echo "temperature painter: using generated Sport-style artwork"
else
    art=$PWD
    python3 -B "$module/test_art.py" "$art"
    echo "temperature painter: using offline artwork fixture"
fi

gcc -c art.S -o temperature_art.o
g++ -std=c++03 -O2 -Wall -Wextra -Werror -I"$root" -I"$art" -I"$module/test_support" \
    "$module/test_frames_host.cpp" "$module/draw.cpp" temperature_art.o -Wl,-z,noexecstack -l:libz.so.1 -o test_frames
mkdir -p out
./test_frames
python3 -B "$module/test_png.py"
