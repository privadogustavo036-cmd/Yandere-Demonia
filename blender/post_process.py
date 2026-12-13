"""
Bloom + vignette post-process for the Blender renders.

Blender 5.3's compositor is GPU-only and cannot run headless in this VM
(no libEGL), so the glow/vignette pass lives here instead: bright-pass
bloom (screen blend of a blurred highlight layer) plus a radial vignette
and a gentle saturation lift. Originals are kept next to the result as
*.raw.png on first run.

    python3 blender/post_process.py art/blender.png art/blender-dark.png
"""
import os
import shutil
import sys

import numpy as np
from PIL import Image, ImageFilter


def bloom_vignette(path, threshold=0.62, strength=0.55, radius=14,
                   vignette=0.42, saturation=1.06):
    img = Image.open(path).convert("RGB")
    raw = path.replace(".png", ".raw.png")
    if not os.path.exists(raw):
        shutil.copyfile(path, raw)
    arr = np.asarray(img).astype(np.float32) / 255.0
    # bright pass with soft knee
    lum = arr.max(axis=2, keepdims=True)
    mask = np.clip((lum - threshold) / max(1.0 - threshold, 1e-4), 0, 1)
    bright = Image.fromarray(
        (np.clip(arr * mask, 0, 1) * 255).astype(np.uint8))
    glow = bright.filter(ImageFilter.GaussianBlur(radius))
    glow = glow.filter(ImageFilter.GaussianBlur(radius * 2))
    g = np.asarray(glow).astype(np.float32) / 255.0
    # screen blend
    out = 1.0 - (1.0 - arr) * (1.0 - g * strength)
    # saturation lift
    gray = out.mean(axis=2, keepdims=True)
    out = np.clip(gray + (out - gray) * saturation, 0, 1)
    # radial vignette
    h, w = out.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w]
    dist = np.sqrt(((xx - w / 2) / (w / 2)) ** 2
                   + ((yy - h / 2) / (h / 2)) ** 2)
    vig = 1.0 - vignette * np.clip(dist - 0.55, 0, 1) ** 2
    out = np.clip(out * vig[..., None], 0, 1)
    Image.fromarray((out * 255).astype(np.uint8)).save(path)
    print(f"post-processed {path} (raw kept at {raw})")


if __name__ == "__main__":
    for target in sys.argv[1:]:
        bloom_vignette(target)
