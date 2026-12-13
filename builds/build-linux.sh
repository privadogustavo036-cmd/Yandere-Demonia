#!/usr/bin/env bash
# Linux builds (linux-x64), first-class since v0.6.0:
#   1. dist/ObsessiveHeart-Linux.tar.gz
#      Playable game: self-contained C# terminal client + libyandere_core.so
#      (C++ core). No .NET install, no GPU needed on the player's machine.
#   2. dist/ObsessiveHeart-Vulkan-Linux.tar.gz
#      Native Vulkan window app (XCB surface, embedded SPIR-V raymarched
#      scene). Needs a Vulkan-capable GPU + X11/XWayland at runtime.
# Requires: dotnet 10, g++, tar. Vulkan headers: system headers if present,
# else $VK_INCLUDE, else ~/workspace/.vktools/Vulkan-Headers-main/include.
set -euo pipefail
cd "$(dirname "$0")/.."
DOTNET="${DOTNET:-$HOME/.dotnet10/dotnet}"
command -v "$DOTNET" >/dev/null 2>&1 || DOTNET=dotnet
CXX="${CXX:-g++}"
TOOLS="${YD_TOOLS:-$PWD/builds/.tools}"
mkdir -p "$TOOLS" dist

# --- 1. Playable terminal client -------------------------------------------
STAGE="$TOOLS/linux-stage"
rm -rf "$STAGE"; mkdir -p "$STAGE/ObsessiveHeart"

echo "Publishing C# client for linux-x64 (self-contained)..."
"$DOTNET" publish csharp/YandereDemonia.csproj -c Release -r linux-x64 \
  --self-contained true \
  -o "$STAGE/ObsessiveHeart"

echo "Compiling libyandere_core.so (C++ core)..."
"$CXX" -std=c++20 -O2 -fPIC -shared \
  -Inative native/yandere_core.cpp -o "$STAGE/ObsessiveHeart/libyandere_core.so"

rm -f "$STAGE/ObsessiveHeart"/*.pdb
cp builds/linux-README.txt "$STAGE/ObsessiveHeart/README.txt"
chmod +x "$STAGE/ObsessiveHeart/YandereDemonia"
rm -f dist/ObsessiveHeart-Linux.tar.gz
tar -czf dist/ObsessiveHeart-Linux.tar.gz -C "$STAGE" ObsessiveHeart
echo "Done: dist/ObsessiveHeart-Linux.tar.gz"
ls -lh dist/ObsessiveHeart-Linux.tar.gz

# --- 2. Native Vulkan window app (XCB) --------------------------------------
VK_INCLUDE="${VK_INCLUDE:-}"
if [ -z "$VK_INCLUDE" ] && [ ! -f /usr/include/vulkan/vulkan.h ]; then
  VK_INCLUDE="$HOME/workspace/.vktools/Vulkan-Headers-main/include"
fi
INCLUDE=()
[ -n "$VK_INCLUDE" ] && INCLUDE=(-I"$VK_INCLUDE")
# Link libvulkan.so.1 directly when the -dev symlink (libvulkan.so) is absent.
if [ -e /usr/lib/x86_64-linux-gnu/libvulkan.so ] || [ -e /usr/lib/libvulkan.so ]; then
  VK_LIB="-lvulkan"
else
  VK_LIB="-l:libvulkan.so.1"
fi

bash builds/build-vulkan-common.sh

VSTAGE="$TOOLS/vulkan-linux-stage"
rm -rf "$VSTAGE"; mkdir -p "$VSTAGE/ObsessiveHeart-Vulkan"
echo "Compiling native Vulkan app for Linux (XCB)..."
"$CXX" -std=c++17 -O2 "${INCLUDE[@]}" \
  native/vulkan/vulkan_app.cpp \
  -o "$VSTAGE/ObsessiveHeart-Vulkan/ObsessiveHeart-Vulkan" \
  $VK_LIB -lxcb
chmod +x "$VSTAGE/ObsessiveHeart-Vulkan/ObsessiveHeart-Vulkan"

cat > "$VSTAGE/ObsessiveHeart-Vulkan/README.txt" <<'EOF'
Obsessive Heart: Sakura Academy v0.6.0 — Native Vulkan (Linux)
================================================================

Extract and run:
  tar -xzf ObsessiveHeart-Vulkan-Linux.tar.gz
  cd ObsessiveHeart-Vulkan
  ./ObsessiveHeart-Vulkan

It opens a window rendering the raymarched Sakura Academy scene with
native Vulkan (XCB surface + swapchain + embedded SPIR-V shaders,
animated over time). Esc or Q quits; resizing is supported. The
window title shows the Vulkan version your GPU driver reports.
"./ObsessiveHeart-Vulkan --help" shows options; "--frames N" renders
N frames and exits (smoke test).

Requirements: 64-bit Linux, a Vulkan-capable GPU with an up-to-date
driver (NVIDIA/AMD/Intel; Mesa works), libvulkan.so.1 and libxcb.so.1
(installed by default on most distros), and an X11 session — on
Wayland the app runs through XWayland. The app requests Vulkan 1.0
and adapts to whatever the driver offers above that — Vulkan 1.4 is
not required. No .NET, no WebView, no OpenGL translation layer.

Note: the scene is a heavy raymarcher. A real GPU is strongly
recommended; software Vulkan (Mesa Lavapipe/llvmpipe) renders it
correctly but very slowly.
EOF

rm -f dist/ObsessiveHeart-Vulkan-Linux.tar.gz
tar -czf dist/ObsessiveHeart-Vulkan-Linux.tar.gz -C "$VSTAGE" ObsessiveHeart-Vulkan
echo "Done: dist/ObsessiveHeart-Vulkan-Linux.tar.gz"
ls -lh dist/ObsessiveHeart-Vulkan-Linux.tar.gz
file "$VSTAGE/ObsessiveHeart-Vulkan/ObsessiveHeart-Vulkan"
