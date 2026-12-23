#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
"""app/wt.h: the moving wavetables, as wt_init in the browser's dsp.h works them out, in 16 bits so they can stay in flash."""
import math, sys
VOW = [(7, 11), (6, 9), (4, 7), (3, 6), (3, 14), (2, 18), (4, 16), (6, 12)]          # a o u oo ih ee eh a, as harmonic numbers
WL = 256; sn = lambda p: math.sin(2 * math.pi * p); out = []
for t in range(4):
    for k in range(8):
        w = [0.] * WL
        for h in range(1, 41):
            if t == 0: x = h - 2 - 2.6 * k; a = (1 / h) * (.35 + 2.4 / (1 + x * x * .16)) * (1.3 if h & 1 else 1)                          # growl: a peak climbing the harmonics
            elif t == 1: x = h - VOW[k][0]; y = h - VOW[k][1]; a = 0 if h > 26 else .5 / (h * h) + .5 / (1 + x * x) + .34 / (1 + y * y)     # talking: vowels
            elif t == 2: a = 1 / (.6 + .28 * h) if h % (k + 2) == 1 or h == 1 else .04 / h                                                  # metal: gaps that move
            else: x = sn(h * (k + 3) * .071); a = 0 if h > 22 else (.2 + x * x) / h                                                         # drone: slow drift
            for i in range(WL): w[i] += a * sn((h * i % WL) / WL + (.25 * (h & 1) if t == 2 else 0))
        pk = max(map(abs, w)); out.append("  {" + ",".join(str(round(v * .8 / pk * 32767)) for v in w) + "}")
open(sys.argv[1], "w").write("/* made by tools/gen_wt.py: do not edit */\n#define WTQ (1.f / 32767.f)\nstatic const short WT[32][256] = {\n" + ",\n".join(out) + "};\n")
