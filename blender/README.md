# Yandere Demônia no Blender — v2 (estilo da referência)

Personagens e cenário modelados como **malhas 3D de verdade** no Blender,
gerados por script Python (`bpy`).

A v2 segue a imagem de referência enviada pelo Gustavo: garota anime de
uniforme sailor em pátio escolar com sakuras e fonte. Mudanças em relação
à v1 (chibi):

- **Proporções anime-realistas**: personagens altos (~7 cabeças, 1,68–1,75 m),
  pernas/braços proporcionais, cabeça menor, olhos grandes mas não gigantes.
- **Uniforme sailor para todas as garotas**: blusa branca, gola marinho com
  listra branca, laço vermelho, saia plissada marinho, meias pretas 3/4 e
  sapatos. Yuna mantém chifres curvos, asas de morcego, rabinho com coração
  e pontas rosa discretas no cabelo preto liso.
- **Ren**: uniforme masculino marinho/branco, cabelo escuro arrumado com
  franja lateral (sem espetos caricatura).
- **Rivais**: mesmo uniforme, cabelos castanho e rosa.
- **Cenário da referência**: pátio de pedra clara com juntas e pétalas no
  chão, **fonte central** com jatos de água atrás dos personagens, canteiros
  com arbustos floridos, sakuras grandes dos lados, academia ao fundo e luz
  de manhã/tarde com sombras suaves.

## Arquivos

- `yandere-demonia.blend` — cena completa (Yuna, Ren, rivais, fonte, pátio,
  academia, sakuras, câmera).
- `models/yuna.glb`, `models/ren.glb`, `models/rival.glb` — personagens
  exportados em glTF binário, prontos para engines.
- `build_scene.py` — script reproduzível que constrói tudo do zero.
- `../art/blender.png` — render final 1280×720 (Cycles CPU).

## Abrir e renderizar

```bash
blender blender/yandere-demonia.blend
```

Reconstruir tudo do zero (headless), a partir da raiz do projeto:

```bash
blender --background --python blender/build_scene.py
```

Em máquina com pouca RAM, o build completo pode estourar a memória na etapa
de render. Nesse caso, construa sem renderizar e renderize o `.blend` depois:

```bash
SKIP_RENDER=1 blender --background --python blender/build_scene.py
blender --background blender/yandere-demonia.blend \
  --python-expr "import bpy; s=bpy.context.scene; s.cycles.samples=20; s.render.threads_mode='FIXED'; s.render.threads=2" \
  --render-output "$PWD/art/blender.png" --render-frame 1
mv art/blender.png0001.png art/blender.png
```

## Como foi modelado

- Primitivas suavizadas (esferas/cápsulas/cones) com Subdivision Surface.
- Malhas customizadas: saia plissada por revolução, asas de morcego
  recortadas, telhado, corações extrudados e fonte.
- Cabelo liso com franja reta, mechas laterais e massa atrás até os ombros;
  chifres curvos e rabinho como esferas decrescentes ao longo de curvas.
- Materiais Principled BSDF (cores convertidas de sRGB para linear),
  olhos anime com íris/pupila/brilho, água da fonte translúcida e luz do
  dia (sol + preenchimento + brilho rosa).
- Render em Cycles CPU (24 samples + denoising no script), porque a VM
  não tem GPU e o Eevee não roda nela.

## Limitações honestas

Ainda é estilizado: sem rig/animação, sem texturas pintadas, cabelo em
massas lisas (sem fios), rosto simples e cenário básico. É uma base 3D
real e exportável no estilo da referência — não é modelo profissional final
nem fotorrealista.
