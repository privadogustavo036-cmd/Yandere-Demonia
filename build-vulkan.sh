#!/usr/bin/env bash
# Build the offscreen Vulkan renderer (renders one frame to a PPM file).
# For the windowed apps see builds/build-linux.sh (Linux/XCB) and
# builds/build-vulkan-windows.sh (Windows/Win32).
set -euo pipefail
cd "$(dirname "$0")"
GLSLANG="${GLSLANG:-glslangValidator}"
command -v "$GLSLANG" >/dev/null 2>&1 || GLSLANG="$HOME/workspace/.vktools/bin/glslangValidator"
VK_HEADERS="${VK_HEADERS:-}"
if [ -z "$VK_HEADERS" ] && [ ! -f /usr/include/vulkan/vulkan.h ]; then
  VK_HEADERS="$HOME/workspace/.vktools/Vulkan-Headers-main/include"
fi
if [ ! -x "$GLSLANG" ]; then
  echo "glslangValidator not found. Install the Vulkan SDK or set GLSLANG=/path/to/glslangValidator" >&2
  echo "Pre-compiled .spv files are in shaders/, so this step can be skipped." >&2
else
  "$GLSLANG" -V --target-env vulkan1.3 shaders/scene.vert -o shaders/scene.vert.spv
  "$GLSLANG" -V --target-env vulkan1.3 shaders/scene.frag -o shaders/scene.frag.spv
fi
mkdir -p build/game
INCLUDE=()
[ -n "$VK_HEADERS" ] && INCLUDE=(-I"$VK_HEADERS")
g++ -std=c++20 -O2 "${INCLUDE[@]}" native/vulkan/vulkan_renderer.cpp -o build/game/yandere_vulkan -l:libvulkan.so.1
echo "Vulkan renderer ready: ./build/game/yandere_vulkan art/vulkan.ppm shaders 1280 720 1.25"
echo "No GPU? Use a software driver (Mesa Lavapipe): VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json"
