#!/usr/bin/env bash
# Compila os shaders GLSL -> SPIR-V e o renderizador Vulkan (alvo 1.4).
set -euo pipefail
cd "$(dirname "$0")"
GLSLANG="${GLSLANG:-glslangValidator}"
VK_HEADERS="${VK_HEADERS:-}"
if ! command -v "$GLSLANG" >/dev/null 2>&1; then
  echo "glslangValidator nao encontrado. Instale o Vulkan SDK ou defina GLSLANG=/caminho/glslangValidator" >&2
  echo "Os .spv ja compilados estao em shaders/, entao da pra pular esta etapa." >&2
else
  "$GLSLANG" -V --target-env vulkan1.3 shaders/scene.vert -o shaders/scene.vert.spv
  "$GLSLANG" -V --target-env vulkan1.3 shaders/scene.frag -o shaders/scene.frag.spv
fi
mkdir -p build/game
INCLUDE=()
[ -n "$VK_HEADERS" ] && INCLUDE=(-I"$VK_HEADERS")
g++ -std=c++20 -O2 "${INCLUDE[@]}" native/vulkan/vulkan_renderer.cpp -o build/game/yandere_vulkan -l:libvulkan.so.1
echo "Renderizador Vulkan pronto: ./build/game/yandere_vulkan art/vulkan.ppm shaders 1280 720 1.25"
echo "Sem GPU? Use um driver de software (Mesa Lavapipe): VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json"
