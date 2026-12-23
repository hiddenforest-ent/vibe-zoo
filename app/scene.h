/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* The drawings, unpacked a row at a time, and the sums the envelope's curve needs. Part of app.c. */
#pragma once
static const float PI2 = 6.2831853f;
static float f_abs(float x) { return x < 0 ? -x : x; }
static float f_floor(float x) { float q = (float)(int32_t)x; return q > x ? q - 1.0f : q; }
static float f_sqrt(float x) { union { float f; int32_t i; } u; if (x <= 0) return 0; u.f = x; u.i = 0x1fbd1df5 + (u.i >> 1); u.f = .5f * (u.f + x / u.f); return .5f * (u.f + x / u.f); }
static float f_sin(float x)
{
    float y; x *= 1.0f / PI2; x -= f_floor(x + .5f); if (x > .25f) x = .5f - x; if (x < -.25f) x = -.5f - x; x *= PI2; y = x * x;
    return x * (1.0f - y * (1.0f / 6.0f) * (1.0f - y * (1.0f / 20.0f) * (1.0f - y * (1.0f / 42.0f))));
}
static float f_atan2(float y, float x)
{
    float a = f_abs(x), b = f_abs(y), q = a > b ? b / a : a > 0 || b > 0 ? a / b : 0, s = q * q, r = q * (.99997726f + s * (-.33262347f + s * (.19354346f + s * (-.11643287f + s * (.05265332f - s * .01172120f)))));
    if (b > a) r = 1.5707963f - r; if (x < 0) r = 3.1415927f - r; return y < 0 ? -r : r;
}
static float f_log(float x)
{
    union { float f; int32_t i; } u; int32_t e; float t, s; u.f = x; e = (u.i >> 23) - 127; u.i = (u.i & 0x7fffff) | 0x3f800000; if (u.f > 1.4142136f) { u.f *= .5f; e++; }
    t = (u.f - 1.0f) / (u.f + 1.0f); s = t * t; return (float)e * .69314718f + 2.0f * t * (1.0f + s * (1.0f / 3.0f + s * (.2f + s * (1.0f / 7.0f))));
}
static float f_exp(float x)                                /* x under 0 */
{
    union { float f; int32_t i; } u; int32_t n; float f; if (x < -40.0f) return 0; x *= 1.4426950f; n = (int32_t)f_floor(x); f = x - (float)n; u.f = 1.0f + f * (.6931472f + f * (.2402265f + f * (.0555041f + f * (.0096181f + f * .0015041f)))); u.i += n * 8388608; return u.f;
}

/* the drawings, a row at a time from the top: see tools/gen_art.py */
static struct { uint32_t at; uint8_t row[240]; } dw_; 
static uint32_t nib4(void) { uint32_t a = dw_.at++, b = ART_NIB[a >> 1]; return a & 1u ? b & 15u : b >> 4; }
static uint32_t nibn(void) { uint32_t n = nib4(); if (n == 15u) { n = nib4() << 4; n |= nib4(); } return n; }
static void draw_from(uint32_t f, uint32_t p) { dw_.at = ART_AT[f * 6u + p] * 2u; memset(dw_.row, 0, sizeof dw_.row); }
static void draw_row(void)
{
    uint32_t x = 0, c, n; while (x < 240u) { c = nib4(); if (!c) { n = nibn(); if (!n) return; x += n; continue; } n = nibn(); if (c == 15u) c = 0; if (n > 240u - x) n = 240u - x; memset(dw_.row + x, (int)c, n); x += n; }
}
