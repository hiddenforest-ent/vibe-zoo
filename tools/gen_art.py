#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
"""app/art.h from art/: the seven animals' six poses and their heads, the key wheel and the letters.
Usage: tools/gen_art.py [OUT.h]"""
import sys, math
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from fontTools.ttLib import TTFont
H = Path(__file__).resolve().parent.parent; W = 240
out = ["/* made by tools/gen_art.py from art/: do not edit. Letters: Barlow Semi Condensed Bold (SIL Open Font License 1.1) */"]
out.append("typedef struct { unsigned char h, edge; const unsigned char *map, *w, *adv; const unsigned short *off; const unsigned char *px; } font_t;")
def arr(name, a, t="unsigned char"):
    a = [int(v) for v in np.asarray(a).ravel()]
    out.append(f"static const {t} {name}[{len(a)}] = {{" + ",".join(map(str, a)) + "};")

# The animals, six poses each. Four bits at a time, each row told from the row above it (the first from nothing): 0 then a count: the
# same as above; a colour 1..15 less one, or 15 for see-through, then a count; a count is 1..14 as it is, or 15 and two more fours for 1..255;
# 0 0: the rest of the row is the same as above. The drawings are read from the top once a picture.
NAMES = "tusk stretch humphrey sssven squelch leroy toco".split()
FACE = [70, 71, 70, 75, 70, 62, 70], [10, 2, 12, 28, 22, 12, 14]                          # where a head is, 100 x 100
nib, start, pal, npal, sheets = [], [], [], [], []
def count(n): nib.extend([n] if n < 15 else [15, n >> 4, n & 15])
for name in NAMES:
    im = Image.open(H / "art/zoo" / (name + ".png")).convert("RGBA"); A = np.array(im); solid = A[..., 3] > 127; sheets.append(im)
    cols = [tuple(int(v) for v in c) for c in np.unique(A[solid][:, :3], axis=0)]; assert len(cols) <= 14; at = len(nib)
    idx = np.zeros(A.shape[:2], int)
    for k, c in enumerate(cols): idx[solid & (A[..., :3] == c).all(-1)] = k + 1
    for p in range(6):
        if len(nib) & 1: nib.append(0)
        start.append(len(nib) // 2); prev = np.zeros(W, int)
        for y in range(W):
            r = idx[y, p * W:p * W + W]; x = 0
            while x < W:
                c = 0
                while x + c < W and r[x + c] == prev[x + c]: c += 1
                if x + c == W: nib += [0, 0]; break
                q = 1
                while x + q < W and r[x + q] == r[x]: q += 1
                if c and c >= q - 1: nib.append(0); count(c); x += c
                else: nib.append(int(r[x]) or 15); count(q); x += q
            prev = r
    pal += [c[0] << 16 | c[1] << 8 | c[2] for c in cols] + [0] * (15 - len(cols)); print(name, len(cols), "colours", (len(nib) - at) // 2, "bytes")
if len(nib) & 1: nib.append(0)
arr("ART_NIB", [nib[i] << 4 | nib[i + 1] for i in range(0, len(nib), 2)]); arr("ART_AT", start, "unsigned int"); arr("ART_RGB", pal, "unsigned int")

# their heads, small: 4 bits a pixel, 0 see-through, colours of their own
FS = [16, 26, 40]; fd, fo, fp = [], [], []
for f, im in enumerate(sheets):
    big = im.crop((FACE[0][f], FACE[1][f], FACE[0][f] + 100, FACE[1][f] + 100)); q = big.resize((40, 40), Image.LANCZOS).convert("RGB").quantize(15, method=Image.MEDIANCUT, dither=0); P = np.array(q.getpalette()[:45]).reshape(-1, 3); P = np.vstack([P, np.zeros((15 - len(P), 3), int)]) if len(P) < 15 else P
    fp += [int(c[0]) << 16 | int(c[1]) << 8 | int(c[2]) for c in P]
    for z in FS:
        s = np.array(big.resize((z, z), Image.LANCZOS)).astype(int); k = ((s[..., None, :3] - P[None, None]) ** 2).sum(-1).argmin(-1) + 1; k[s[..., 3] < 128] = 0; k = k.ravel(); fo.append(len(fd)); fd += [int(k[i]) | int(k[i + 1]) << 4 for i in range(0, z * z, 2)]
arr("ART_FACE", fd); arr("ART_FACEO", fo, "unsigned short"); arr("ART_FACEC", fp, "unsigned int")

# the key wheel, 200 x 200 about its middle, as runs of (what, count): 0 nothing, 1..12 the inner ring (minor), 13..24 the outer
yy, xx = np.mgrid[0:200, 0:200] - 99.5; r = np.hypot(xx, yy); a = (np.degrees(np.arctan2(yy, xx)) + 90) % 360
s = ((a + 15) // 30).astype(int) % 12; s = np.where(s == 0, 12, s); gap = np.abs((a + 15) % 30 - 15) > 14
wh = np.where((r >= 47) & (r < 70), s, np.where((r >= 71) & (r < 95), s + 12, 0)); wh[gap] = 0
wr, wo = [], []
for y in range(200):
    wo.append(len(wr)); x = 0
    while x < 200:
        n = 1
        while x + n < 200 and n < 255 and wh[y, x + n] == wh[y, x]: n += 1
        wr += [int(wh[y, x]), n]; x += n
arr("ART_WHEEL", wr); arr("ART_WHEELR", wo, "unsigned short")

# letters, 2 bits a pixel: 0 nothing, 1 the ink around it, 2 half and half, 3 the letter
TTF = str(H / "art/BarlowSemiCondensed-Bold.ttf"); have = TTFont(TTF).getBestCmap()
SPEC = {"\x01": "♯", "\x02": "♭", "\x03": "½", "\x04": "¼", "\x05": "É", "\x06": "’", "\x07": "°"}; print("letters the font lacks:", [v for v in SPEC.values() if ord(v) not in have])
def font(name, size, chars, edge, fat):
    f = ImageFont.truetype(TTF, size * 8); asc = size + edge; h = int(size * 1.28) + 2 * edge; adv, off, wid, data = [], [], [], []
    for ch in chars:
        c = SPEC.get(ch, ch); small = 1.
        if ord(c) not in have: c = {"♯": "#", "♭": "b"}[c]
        w = f.getlength(c) / 8 + fat; bw = int(math.ceil(w)) + 2 * edge; big = Image.new("L", (bw * 8, h * 8)); d = ImageDraw.Draw(big)
        d.text(((edge + fat / 2) * 8, asc * 8), c, font=f, fill=255, anchor="ls", stroke_width=int(fat * 4)); fill = np.array(big.resize((bw, h), Image.BOX)) / 255.
        o = Image.new("L", (bw * 8, h * 8)); d = ImageDraw.Draw(o)
        if edge: d.text(((edge + fat / 2) * 8, asc * 8), c, font=f, fill=255, anchor="ls", stroke_width=int(fat * 4 + edge * 8))
        ink = np.array(o.resize((bw, h), Image.BOX)) / 255.
        v = np.where(fill > .72, 3, np.where(fill > .3, 2, np.where(ink > .5, 1, 0))).astype(int)
        off.append(len(data)); wid.append(bw); adv.append(round(w))
        for row in v:
            row = list(row) + [0] * (-bw % 4)
            for i in range(0, len(row), 4): data.append(row[i] | row[i + 1] << 2 | row[i + 2] << 4 | row[i + 3] << 6)
    arr(name + "_D", data); arr(name + "_O", off, "unsigned short"); arr(name + "_W", wid); arr(name + "_A", adv)
    m = [255] * 128
    for i, ch in enumerate(chars): m[ord(ch)] = i
    arr(name + "_M", m); out.append(f"static const font_t {name} = {{{h}, {edge}, {name}_M, {name}_W, {name}_A, {name}_O, {name}_D}};")
    print(name, len(data), "bytes")
CAP = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ?!&-+.%:/\x03\x04\x05\x06\x07"; LOW = "abcdefghijklmnopqrstuvwxyz*,'\x01\x02"
font("F_BIG", 32, CAP, 3, 2.4); font("F_MID", 21, CAP, 3, 1.4)
font("F_NAME", 12, CAP, 2, .5); font("F_SM", 14, "".join(dict.fromkeys(CAP + LOW)), 0, .3); font("F_XS", 10, CAP + "\x01\x02m", 0, .4)
st = [round(127 * math.sin(i * math.pi / 128)) for i in range(256)]; arr("ART_SIN", st, "signed char")
dst = Path(sys.argv[1]) if len(sys.argv) > 1 else H / "app/art.h"; dst.write_text("\n".join(out) + "\n"); print("wheel", len(wr))
