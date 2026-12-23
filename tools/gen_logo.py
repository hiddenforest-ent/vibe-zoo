# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
"""app/logo.h from art/hidden-forest.png: the leaf with HF on it, cut out of its black circle, for the first screen.
Usage: tools/gen_logo.py [OUT.h]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage as nd
H = Path(__file__).resolve().parent.parent
BACK, HIGH, COLS = (0xff, 0xf6, 0xec), 204, 63             # what is behind it, how tall, how many colours
A = np.array(Image.open(H / "art/hidden-forest.png").convert("RGB")).astype(int); h, w, _ = A.shape
y, x = np.mgrid[:h, :w]; circle = (x - 242) ** 2 + (y - 236) ** 2 < 194 ** 2                        # inside the black circle's edge
m = circle & (A.max(2) - np.array([10, 18, 28]).max() > 34); lab, n = nd.label(nd.binary_closing(m, iterations=2)); m = lab == 1 + np.argmax(nd.sum(m, lab, range(1, n + 1)))
m = nd.binary_opening(nd.binary_fill_holes(m), iterations=1); ys, xs = np.where(m); box = (xs.min() - 2, ys.min() - 2, xs.max() + 3, ys.max() + 3)
near = nd.distance_transform_edt(~nd.binary_erosion(m, iterations=2), return_indices=True)[1]; C = A[near[0], near[1]]      # the leaf's own colour right up to its edge, so no black is left round it
size = (round((box[2] - box[0]) * HIGH / (box[3] - box[1])), HIGH)
rgb = np.array(Image.fromarray(C.astype("uint8")).crop(box).resize(size, Image.LANCZOS)).astype(float); a = np.array(Image.fromarray((m * 255).astype("uint8")).crop(box).resize(size, Image.LANCZOS))[..., None] / 255
out = (rgb * a + np.array(BACK) * (1 - a)).clip(0, 255).astype("uint8"); q = Image.fromarray(out).quantize(COLS, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG)
P = np.array(q.getpalette()[:COLS * 3]).reshape(-1, 3); I = np.array(q) + 1; I[a[..., 0] < .02] = 0; P = np.vstack([BACK, P])
def arr(n, v, t): return f"static const {t} {n}[{len(v)}] = {{" + ",".join(map(str, v)) + "};"
Path(sys.argv[1] if len(sys.argv) > 1 else H / "app/logo.h").write_text("/* made by tools/gen_logo.py from art/hidden-forest.png: do not edit. Hidden Forest's logo belongs to Hidden Forest: the source's licence does not cover it */\n"
    f"#define LOGO_W {size[0]}\n#define LOGO_H {size[1]}\n#define LOGO_BACK 0x{BACK[0]:02x}{BACK[1]:02x}{BACK[2]:02x}u\n" + arr("LOGO_RGB", [int(r) << 16 | int(g) << 8 | int(b) for r, g, b in P], "unsigned int") + "\n" + arr("LOGO_PX", I.ravel().tolist(), "unsigned char") + "\n")
print(size, I.size)
