# Coração Obsessivo: Academia Sakura

Protótipo jogável em **C++20 + C#/.NET 10**, criado para o Gustavo.

Você controla **Yuna**, uma demônia anime adulta (21) infiltrada numa academia universitária. Ela é obcecada por **Ren** (22), mas precisa coletar 5 fragmentos de coração, evitar a Professora Kaede, espantar rivais com terror demoníaco (sem violência gráfica) e se confessar sob a sakura antes que a obsessão saia do controle.

## Downloads

- **Windows (.exe)**: baixe `YandereDemonia-Windows.zip` na aba **Releases**, extraia e abra `YandereDemonia.exe` (self-contained, sem instalar .NET).
- **Android (.apk)**: baixe `YandereDemonia.apk` na aba **Releases** e instale no celular (Android 7.0+, permitir fontes desconhecidas).

Detalhes e SHA-256 em `dist/README-DOWNLOADS.md`; scripts em `builds/`.

## Como jogar

```bash
./build.sh
./run.sh
```

Controles:

- `WASD` ou setas — mover
- `E` — interagir, se esconder no armário ou confessar perto do Ren
- `Q` — dash demoníaco
- `P` — renderizar screenshot em `art/screenshot.ppm`
- `Esc` — sair

Legenda: `Y` Yuna, `R` Ren, `r` rivais, `T` professora, `H` coração, `L` armário, `S` sakura.

## Blender + Canva

- `blender/` — personagens modelados no **Blender 5.3** via script reproduzível (`build_scene.py`), cena em `yandere-demonia.blend`, modelos exportados em `blender/models/*.glb` (Yuna, Ren, rival) e render em `art/blender.png`. Pacote baixável na Release: `YandereDemonia-Modelos3D.zip`.
- `art/canva-poster.png` — poster oficial criado no **Canva** a partir do screenshot Vulkan.

## Arquitetura

- `native/` — núcleo em C++20: mapa da escola, IA/patrulhas, obsessão, suspeita, sanidade, vitória/derrota e renderizador de software 960×540 que desenha a cena anime (academia, sakuras, chifres, asas, HUD).
- `csharp/` — cliente em C# que chama o núcleo C++ via P/Invoke e apresenta o jogo no terminal.
- `tests/` — testes automatizados do núcleo.
- `docs/design.md` — visão do jogo completo e caminho para gráficos 3D realistas.

## Renderizador Vulkan

Pedido do Gustavo: “API gráfica Vulkan 1.8”. Correção carinhosa: **Vulkan 1.8 não existe** — a versão mais recente da API é a **1.4** (especificação 1.4.371 em dez/2026). Então o jogo ganhou um renderizador **Vulkan 1.4** de verdade:

- `native/vulkan/vulkan_renderer.cpp` — instância/device/pipeline Vulkan, renderização offscreen e readback do frame.
- `shaders/scene.vert` + `shaders/scene.frag` — cena 3D raymarched (SDF) em GLSL compilado para SPIR-V: academia com janelas acesas, sakuras e personagens anime 3D detalhados (proporções anime, cabelo com franja e mechas, olhos grandes com brilho, saia com babado, chifres curvos, asas de morcego em camadas e rabinho com coração).
- **Modo Ultra**: sombras suaves ray-traced, reflexos ray-traced no pátio molhado e nos vidros, ambient occlusion, GI aproximado com bounce rosa das sakuras, materiais PBR-ish com Fresnel, nuvens FBM, bloom, tonemapping ACES, vinheta, grão de filme e supersampling 2× (renderiza 2560×1440, entrega 1280×720).
- Frame verificado no driver de software Mesa Lavapipe (`llvmpipe`, Vulkan 1.4.318), já que esta VM não tem GPU. Numa GPU real roda igual, só que rápido.

```bash
./build-vulkan.sh
./build/game/yandere_vulkan art/vulkan.ppm shaders 1280 720 1.25
```

## Sobre “gráficos realistas”

Sendo honesta: ainda **não** é fotorrealista — agora é 3D anime estilizado renderizado via Vulkan, com luz e sombra reais. Fotorrealismo exige modelos/texturas de alta qualidade, PBR, ray tracing e GPU — o caminho está em `docs/design.md`, e a **Angius** é a aposta para rodar engines pesadas no futuro.
