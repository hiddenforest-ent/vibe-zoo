/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Vibe Zoo on the FM-1: loops packed small. A loop is 7 KB, mostly repeats and empty steps, and packs to about 1 KB;
 * a bar of a kept take is written as what changed since the bar before it. Portable C, no libraries.
 *
 * The packed form, one byte then what it asks for:
 *   0nnnnnnn          n + 1 bytes as they are
 *   10nnnnnn lo hi    n + 3 bytes again from (lo hi) back; n = 63: the count follows as lo hi
 *   11nnnnnn          n + 1 bytes the same as the bar before; n = 63: the count follows as lo hi */
#pragma once
#define PK_H 512
static u16 pk_h[PK_H];                            /* where these four bytes were last; one packer at a time */
static inline u32 pk_4(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }
/* n bytes of s into o, at most max; prev, if there is one, np bytes long. Answers how many, or 0 if they do not fit */
static u32 pack(const u8 *s, u32 n, const u8 *prev, u32 np, u8 *o, u32 max, u16 *tab)
{
    u32 i = 0, lit = 0, w = 0; if (!prev) np = 0; memset(tab, 0, PK_H * 2);
    while (i < n) {
        u32 best = 0, off = 0, k, h = 0;
        for (k = 0; i + k < n && i + k < np && s[i + k] == prev[i + k]; k++) {}
        if (k >= 2) best = k;
        if (i + 4 <= n) { u32 v = pk_4(s + i), at; h = v * 2654435761u >> 23; at = tab[h];
            if (at) { at--; for (k = 0; i + k < n && s[at + k] == s[i + k]; k++) {} if (k >= 4 && k > best + 2) { best = k; off = i - at; } }
            tab[h] = (u16)(i + 1); }
        if (!best) { i++; lit++; if (lit < 128 && i < n) continue; }
        if (lit) { if (w + 1 + lit > max) return 0; o[w++] = (u8)(lit - 1); memcpy(o + w, s + i - lit, lit); w += lit; lit = 0; }
        if (!best) continue;
        if (w + 5 > max) return 0;
        if (off) { u32 c = best - 3; o[w++] = (u8)(0x80 | (c < 63 ? c : 63)); o[w++] = (u8)off; o[w++] = (u8)(off >> 8); if (c >= 63) { o[w++] = (u8)best; o[w++] = (u8)(best >> 8); } }
        else { u32 c = best - 1; o[w++] = (u8)(0xC0 | (c < 63 ? c : 63)); if (c >= 63) { o[w++] = (u8)best; o[w++] = (u8)(best >> 8); } }
        for (k = 1; k < best && k < 64 && i + k + 4 <= n; k += 4) tab[pk_4(s + i + k) * 2654435761u >> 23] = (u16)(i + k + 1);
        i += best;
    }
    return w;
}
/* the other way: answers how many bytes came out, or 0 if p is not a packed thing of at most n bytes. Never writes past n, so a
 * damaged clip can do no harm */
static u32 unpack(const u8 *p, u32 len, const u8 *prev, u32 np, u8 *o, u32 n)
{
    u32 i = 0, w = 0; if (!prev) np = 0;
    while (i < len) {
        u32 c = p[i++], k, m;
        if (c < 0x80) { k = c + 1; if (k > len - i || k > n - w) return 0; memcpy(o + w, p + i, k); i += k; w += k; continue; }
        m = c & 63;
        if (c < 0xC0) { u32 off; if (len - i < 2) return 0; off = (u32)p[i] | (u32)p[i + 1] << 8; i += 2; k = m + 3; if (m == 63) { if (len - i < 2) return 0; k = (u32)p[i] | (u32)p[i + 1] << 8; i += 2; }
            if (!off || off > w || k > n - w) return 0; while (k--) { o[w] = o[w - off]; w++; } }
        else { k = m + 1; if (m == 63) { if (len - i < 2) return 0; k = (u32)p[i] | (u32)p[i + 1] << 8; i += 2; }
            if (w > np || k > np - w || k > n - w) return 0; memcpy(o + w, prev + w, k); w += k; }
    }
    return w;
}
