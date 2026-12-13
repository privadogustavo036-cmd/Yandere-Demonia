#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
DOTNET="${DOTNET:-$HOME/.dotnet10/dotnet}"
command -v "$DOTNET" >/dev/null 2>&1 || DOTNET=dotnet
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native -j
ctest --test-dir build/native --output-on-failure
"$DOTNET" build csharp/YandereDemonia.csproj -c Release -o build/game
cp build/native/libyandere_core.so build/game/
echo "Build pronto: ./build/game/YandereDemonia"
echo "Demo/screenshot: ./build/game/YandereDemonia --demo --render art/screenshot.ppm"
