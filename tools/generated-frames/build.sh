#!/bin/bash
# Builds RTSSGeneratedFrames.exe on Linux (MinGW-w64, posix threads).
# Usage: build.sh <LT-MangoHud-Windows folder> <version> <output folder>
set -euo pipefail
LT="$(cd "$1" && pwd)/fork/src/app"; VERSION="$2"; mkdir -p "$3"; OUT="$(cd "$3" && pwd)"
cd "$(dirname "$0")"
OBJ=$(mktemp -d); trap 'rm -rf "$OBJ"' EXIT
CXX=x86_64-w64-mingw32-g++-posix
FLAGS=(-std=c++20 -O2 -DNDEBUG -DWIN32_LEAN_AND_MEAN -D_WIN32_WINNT=0x0A00 -DNTDDI_VERSION=0x0A000000 -DUNICODE -D_UNICODE
       -I"$LT" -include "$LT/presentmon/mingw_compat.h")
# LT MangoHud Windows' frame counting with PresentMon's PresentData library
for f in lt_etw.cpp presentmon/mingw_compat.cpp \
         presentmon/PresentData/{Debug,GpuTrace,InterPresentActivity,NvidiaTraceConsumer,PresentMonTraceConsumer,PresentMonTraceSession,TraceConsumer,TraceLogging}.cpp \
         presentmon/IntelPresentMon/CommonUtilities/{Hash,Qpc}.cpp; do
  $CXX "${FLAGS[@]}" -w -c "$LT/$f" -o "$OBJ/$(echo "$f" | tr '/' '_').o" &
  while [ "$(jobs -rp | wc -l)" -ge "$(nproc)" ]; do wait -n; done
done
$CXX "${FLAGS[@]}" -Wall -Wno-missing-field-initializers -c main.cpp -o "$OBJ/main.o" &
for p in $(jobs -p); do wait "$p"; done
x86_64-w64-mingw32-windres -DAPP_VERSION="\\\"$VERSION\\\"" -DAPP_VERSION_NUM="${VERSION//./,},0" app.rc "$OBJ/res.o"
$CXX -municode -mwindows -static -s -o "$OUT/RTSSGeneratedFrames.exe" "$OBJ"/*.o \
  -ltdh -ladvapi32 -lshell32 -lole32 -luuid -luser32 -lgdi32 -ldxgi -ld3d11 -lsynchronization -lwinmm
ls -la "$OUT/RTSSGeneratedFrames.exe"
