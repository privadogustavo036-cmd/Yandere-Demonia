#!/usr/bin/env bash
# Native Vulkan for Windows: Win32 window + swapchain + embedded SPIR-V,
# cross-compiled with zig (x86_64-windows-gnu), linking vulkan-1.dll
# through a generated import library. Output:
# dist/ObsessiveHeart-Vulkan-Windows.zip
set -euo pipefail
cd "$(dirname "$0")/.."
TOOLS="${YD_TOOLS:-$PWD/builds/.tools}"
ZIG="$TOOLS/zig-x86_64-linux-0.17.1/zig"
VK_INCLUDE="${VK_INCLUDE:-$HOME/workspace/.vktools/Vulkan-Headers-main/include}"
WORK="$TOOLS/vulkan-win-work"
mkdir -p "$WORK" dist

bash builds/build-vulkan-common.sh

# Import library for vulkan-1.dll from a .def with the entry points used.
python3 - <<'EOF'
import re
src = open('native/vulkan/vulkan_app.cpp').read()
syms = sorted(set(re.findall(r'\bvk[A-Z][A-Za-z0-9]*', src)))
syms = [s for s in syms if s not in ('vkCreateAndroidSurfaceKHR', 'vkCreateXcbSurfaceKHR')]
with open('builds/.tools/vulkan-win-work/vulkan-1.def', 'w') as f:
    f.write('LIBRARY vulkan-1\nEXPORTS\n')
    for s in syms:
        f.write('    %s\n' % s)
print('vulkan-1.def:', len(syms), 'exports')
EOF
"$ZIG" dlltool -m i386:x86-64 -d "$WORK/vulkan-1.def" -l "$WORK/libvulkan-1.a"

"$ZIG" c++ -target x86_64-windows-gnu -O2 -std=c++17 \
  -I"$VK_INCLUDE" \
  native/vulkan/vulkan_app.cpp \
  -L"$WORK" -lvulkan-1 -luser32 -lgdi32 \
  -Wl,--subsystem,windows \
  -o "$WORK/ObsessiveHeart-Vulkan.exe"

cat > "$WORK/README.txt" <<'EOF'
Obsessive Heart: Sakura Academy v0.6.0 — Native Vulkan (Windows)
==========================================================

Double-click ObsessiveHeart-Vulkan.exe. It opens a window rendering the
raymarched Sakura Academy scene with native Vulkan (swapchain + embedded
SPIR-V shaders, animated over time). Esc quits; resizing is supported.
The window title shows the Vulkan version your GPU driver reports.

Requirements: Windows 10/11 with a Vulkan-capable GPU and an up-to-date
driver (NVIDIA/AMD/Intel). The app requests Vulkan 1.0 and adapts to
whatever the driver offers above that — Vulkan 1.4 is not required.
If no Vulkan driver is found, the app shows an error dialog instead of
crashing. No .NET, no WebView, no OpenGL translation layer.

Unsigned build: if SmartScreen complains, choose More info -> Run anyway.
EOF

rm -f dist/ObsessiveHeart-Vulkan-Windows.zip
(cd "$WORK" && zip -q "$OLDPWD/dist/ObsessiveHeart-Vulkan-Windows.zip" \
  ObsessiveHeart-Vulkan.exe README.txt)
echo "Done: dist/ObsessiveHeart-Vulkan-Windows.zip"
ls -lh dist/ObsessiveHeart-Vulkan-Windows.zip
file "$WORK/ObsessiveHeart-Vulkan.exe"
