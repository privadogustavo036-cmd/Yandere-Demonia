#!/usr/bin/env bash
# Windows build (win-x64): self-contained C# client + yandere_core.dll (C++ via zig cc).
# Requires: dotnet 10, curl, tar, zip. Zig is downloaded automatically if missing.
set -euo pipefail
cd "$(dirname "$0")/.."
DOTNET="${DOTNET:-$HOME/.dotnet10/dotnet}"
command -v "$DOTNET" >/dev/null 2>&1 || DOTNET=dotnet
TOOLS="${YD_TOOLS:-$PWD/builds/.tools}"
mkdir -p "$TOOLS" dist

ZIG="$(command -v zig || true)"
if [ -z "$ZIG" ]; then
  if [ ! -x "$TOOLS/zig-x86_64-linux-0.17.1/zig" ]; then
    echo "Downloading zig 0.17.1 (official, ziglang.org)..."
    curl -fsSL https://ziglang.org/download/0.17.1/zig-x86_64-linux-0.17.1.tar.xz \
      -o "$TOOLS/zig.tar.xz"
    tar -xJf "$TOOLS/zig.tar.xz" -C "$TOOLS"
  fi
  ZIG="$TOOLS/zig-x86_64-linux-0.17.1/zig"
fi

STAGE="$TOOLS/win-stage"
rm -rf "$STAGE"; mkdir -p "$STAGE/YandereDemonia"

echo "Publishing C# client for win-x64 (self-contained)..."
# Note: PublishSingleFile failed on this SDK (MSB4018 GenerateBundle); self-contained
# multi-file works and the ZIP is still a single download.
"$DOTNET" publish csharp/YandereDemonia.csproj -c Release -r win-x64 \
  --self-contained true \
  -o "$STAGE/YandereDemonia"

echo "Cross-compiling yandere_core.dll with zig c++ (x86_64-windows-gnu)..."
"$ZIG" c++ -target x86_64-windows-gnu -std=c++20 -O2 -shared \
  -Inative native/yandere_core.cpp -o "$STAGE/YandereDemonia/yandere_core.dll"

rm -f "$STAGE/YandereDemonia/yandere_core.pdb" "$STAGE/YandereDemonia/yandere_core.lib"
cp builds/windows-README.txt "$STAGE/YandereDemonia/README.txt"
rm -f dist/YandereDemonia-Windows.zip
(cd "$STAGE" && zip -qr "$OLDPWD/dist/YandereDemonia-Windows.zip" YandereDemonia)
echo "Done: dist/YandereDemonia-Windows.zip"
unzip -l dist/YandereDemonia-Windows.zip
