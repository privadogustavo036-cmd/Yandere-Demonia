# Yandere Demônia no Blender

Personagens e cenário modelados como **malhas 3D de verdade** no Blender,
gerados por script Python (`bpy`) — sem modelar "a dedo" no shader.

## Arquivos

- `yandere-demonia.blend` — cena completa (Yuna, Ren, rivais, academia,
  sakuras, luz de pôr do sol, câmera).
- `models/yuna.glb`, `models/ren.glb`, `models/rival.glb` — personagens
  exportados em glTF binário, prontos para engines (Unity, Godot, web etc.).
- `build_scene.py` — script reproduzível que constrói tudo do zero.
- `../art/blender.png` — render final 1280×720 (Cycles CPU).

## Abrir e renderizar

Interface gráfica:

```bash
blender blender/yandere-demonia.blend
```

Reconstruir tudo do zero (headless), a partir da raiz do projeto:

```bash
blender --background --python blender/build_scene.py
```

Isso regenera o `.blend`, os `.glb` e o render em `art/blender.png`.

## Como foi modelado

- Primitivas suavizadas (esferas/cápsulas/cones) com modificador
  Subdivision Surface para corpo, cabeça, cabelo e membros.
- Malhas customizadas para saia com bainha ondulada, asas de morcego
  recortadas, telhado e corações extrudados.
- Mechas de cabelo, chifres curvos e rabinho como sequências de esferas
  decrescentes ao longo de curvas (Catmull-Rom).
- Materiais Principled BSDF coloridos, olhos anime com íris/pupila/brilho,
  janelas emissivas e iluminação de pôr do sol (sol + preenchimento +
  brilho rosa das sakuras).
- Render em Cycles CPU (32 samples + denoising), porque a VM não tem GPU.
