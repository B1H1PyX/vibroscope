#!/bin/sh
# Builds web/public/vibroscope.wasm. Needs only the Zig toolchain: pip install ziglang
set -eu
cd "$(dirname "$0")/.."
${ZIG:-python3 -m ziglang} c++ -target wasm32-wasi -mexec-model=reactor -std=c++20 -O2 \
  -fno-exceptions -fno-rtti -DNDEBUG -Wall -Wextra -Wl,--strip-all -Iinclude src/*.cpp wasm/api.cpp \
  -o web/public/vibroscope.wasm
