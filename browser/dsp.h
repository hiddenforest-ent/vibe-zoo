/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Vibe Zoo: sound. Portable C, no libraries, single precision, so the same file can be built for the FM-1.
 * Everything is synthesised; there are no samples. */
#pragma once
typedef unsigned char u8; typedef signed char i8; typedef unsigned short u16; typedef unsigned int u32; typedef int i32;
void *memset(void *d, int c, unsigned long n); void *memcpy(void *d, const void *s, unsigned long n);

#define TAB 2048
static float SINT[TAB + 1], SR = 44100.f, ISR = 1.f / 44100.f;
static u32 nseed = 22222;
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float noise(void) { nseed = nseed * 1664525u + 1013904223u; return (float)(i32)nseed * (1.f / 2147483648.f); }
static float ex2(float x)                      /* 2^x */
{
    union { float f; i32 i; } u; float f; i32 n;
    x = clampf(x, -120.f, 120.f); n = (i32)x; if (x < 0 && (float)n != x) n--; f = x - (float)n;
    u.f = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * 0.0015041f))));   /* exactly 2 at f = 1 */
    u.i += n << 23; return u.f;
}
static inline float decay(float sec) { float d = 1.f / (sec * SR + 1.f); return 1.f - d + d * d * .5f - d * d * d * (1.f / 6.f); }   /* per sample, to 1/e in sec */
static inline float sn(float ph)               /* sine of ph turns, ph >= 0 */
{
    float p = ph * TAB; i32 i = (i32)p; float f = p - (float)i; i &= TAB - 1;
    return SINT[i] + (SINT[i + 1] - SINT[i]) * f;
}
static inline float wrap(float p) { return p >= 1.f ? p - (float)(i32)p : p; }
static inline float sat(float x) { x = clampf(x, -3.f, 3.f); return x * (27.f + x * x) / (27.f + 9.f * x * x); }
static inline float blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}
static inline float saw(float t, float dt) { return 2.f * t - 1.f - blep(t, dt); }
static inline float hz(float midi) { return 440.f * ex2((midi - 69.f) * (1.f / 12.f)); }
static void dsp_init(float sr)
{
    /* sine by rotation, kept exact enough by renormalising */
    double c = 1, s = 0, cd = 0.99999529380957617, sd = 0.0030679567629659761, t; int i;
    for (i = 0; i <= TAB; i++) { SINT[i] = (float)s; t = c * cd - s * sd; s = s * cd + c * sd; c = t; }
    SR = sr; ISR = 1.f / sr;
}
static void wt_init(void);
/* state-variable filter (trapezoidal) */
typedef struct { float a, b; } svf_t;
typedef struct { float a1, a2, a3, k; } svc_t;
static void svc(svc_t *c, float f, float q)
{
    float w = clampf(f, 16.f, SR * 0.45f) * ISR * 0.5f, g = sn(w) / sn(w + 0.25f);
    c->k = 1.f / q; c->a1 = 1.f / (1.f + g * (g + c->k)); c->a2 = g * c->a1; c->a3 = g * c->a2;
}
static inline void svr(svf_t *z, const svc_t *c, float x, float *lp, float *bp, float *hp)
{
    float v3 = x - z->b, v1 = c->a1 * z->a + c->a2 * v3, v2 = z->b + c->a2 * z->a + c->a3 * v3;
    z->a = 2.f * v1 - z->a; z->b = 2.f * v2 - z->b;
    if (z->a < 1e-15f && z->a > -1e-15f) z->a = 0;
    *lp = v2; *bp = v1 * c->k; *hp = x - c->k * v1 - v2;
}

/* ---------------------------------------------------------------- drums: 16, one voice each */
enum { D_KICK, D_KICK2, D_CLAP, D_SNARE, D_HAT, D_OPEN, D_RIDE, D_SHAKE, D_TAMB, D_RIM, D_CONGA, D_CONGLO, D_BELL, D_TOM, D_CRASH, D_SNAP, ND };
enum { D_CLAVE = ND, D_GUIRO, D_TIMBALE, D_BONGO, D_TANK, D_PIPE, D_ANVIL, D_CLANG, D_STATIC, D_BLOCK, D_LOBLOCK, D_TICK, D_GHOST, D_SOFTHAT, D_SOFTOPEN, D_SOFTRIDE };      /* what rim, tambourine, tom and snap turn into in Toco's kits; and conga, low conga, bell, tom and shaker in techno: all metal */
static u8 KM[16];                                /* the model each drum uses, from the kit */
static float KT[16], KD[16], KL[16], KP[10] = {47.f, 175.f, 34.f, .021f, .05f, .105f, 2.1f, .28f, 1.3f, .55f};     /* the kit in use, worked out by kit_set */
typedef struct { u8 on; float t, v, ph, ph2, e, e2, mp[6]; svf_t f, g; float lp; } drum_t;
static drum_t dr[ND];
static float KO[16];                             /* tone of each drum, from the kit page: under 0 darker, over 0 thinner */
static const float DPAN[ND] = {0, 0, 0, 0, .18f, .18f, -.25f, -.35f, .4f, -.3f, .35f, .2f, -.2f, -.1f, .1f, .25f};
static const float DLEV[ND] = {.9f, .6f, .86f, .62f, .56f, .54f, .32f, .36f, .36f, .42f, .4f, .4f, .2f, .5f, .5f, .6f};
static const float DREV[ND] = {0, 0, .22f, .15f, .02f, .05f, .08f, .05f, .08f, .3f, .2f, .15f, .15f, .15f, .3f, .3f};
static float kick_env;                          /* for the pump and the picture */
static float hitg = 1.f;                         /* how loud what is struck now comes out: an effect that is not at full strength turns it down */
static void drum_hit(int d, float v)
{
    drum_t *x = &dr[d]; int i;
    if (d == D_HAT) dr[D_OPEN].v *= .15f;
    x->on = 1; x->t = 0; x->v = v * hitg; x->e = x->e2 = 1.f; x->ph = 0; x->ph2 = 0;
    if (d != D_HAT && d != D_OPEN) { x->f.a = x->f.b = x->g.a = x->g.b = 0; for (i = 0; i < 6; i++) x->mp[i] = 0; }
    if (d == D_KICK) kick_env = hitg;
}
static const float METAL[6] = {245.f, 306.f, 384.f, 522.f, 659.f, 821.f};
static float metal(drum_t *x, float r)
{
    float s = 0; int i;
    for (i = 0; i < 6; i++) { x->mp[i] = wrap(x->mp[i] + METAL[i] * r * ISR); s += x->mp[i] < .5f ? .166f : -.166f; }
    return s;
}
static void drum_render(float *l, float *r, float *rv, u32 n, float room, float all)      /* room: how much of each one's own share of reverb; all: how much of everything but the kick on top */
{
    int d; u32 i;
    for (d = 0; d < ND; d++) {
        drum_t *x = &dr[d]; svc_t c, c2; float d1, d2, lo, bp, hp, o, pl, pr, g, end, tu, de, sv;
        if (!x->on) continue;
        tu = KT[d]; de = KD[d];
        int md = KM[d];
        switch (md) {
        case D_KICK: d1 = decay(KP[3]); d2 = decay(KP[5]); end = .75f * (KP[5] > .105f ? KP[5] * 9.52381f : 1.f); break;
        case D_KICK2: d1 = decay(.016f * de); d2 = decay(.1f * de); end = .4f * de; break;
        case D_CLAP: svc(&c, 1150.f * tu, 1.6f); svc(&c2, 700.f * tu, .7f); d1 = decay(.0075f * de); d2 = decay(.085f * de); end = .5f * de; break;
        case D_SNARE: svc(&c, 1900.f * tu, .8f); d1 = decay(.05f * de); d2 = decay(.085f * de); end = .45f * de; break;
        case D_HAT: svc(&c, 8200.f * tu, .9f); d1 = decay(.026f * de); d2 = d1; end = .18f * de; break;
        case D_OPEN: svc(&c, 7400.f * tu, .9f); d1 = decay(.12f * de); d2 = d1; end = .7f * de; break;
        case D_RIDE: svc(&c, 5200.f * tu, .8f); d1 = decay(.32f * de); d2 = decay(.03f * de); end = 1.5f * de; break;
        case D_SHAKE: svc(&c, 6200.f * tu, 1.1f); d1 = decay(.035f * de); d2 = d1; end = .22f * de; break;
        case D_TAMB: svc(&c, 7600.f * tu, 1.4f); d1 = decay(.06f * de); d2 = d1; end = .35f * de; break;
        case D_RIM: d1 = decay(.012f * de); d2 = decay(.02f * de); svc(&c, 900.f * tu, .7f); end = .12f * de; break;
        case D_CONGA: d1 = decay(.012f * de); d2 = decay(.1f * de); end = .5f * de; break;
        case D_CONGLO: d1 = decay(.014f * de); d2 = decay(.11f * de); end = .7f * de; break;
        case D_BELL: svc(&c, 2100.f * tu, 1.2f); d1 = decay(.06f * de); d2 = d1; end = .4f * de; break;
        case D_TOM: d1 = decay(.05f * de); d2 = decay(.12f * de); end = .8f * de; break;
        case D_CRASH: svc(&c, 4200.f * tu, .7f); d1 = decay(.55f * de); d2 = decay(.06f * de); end = 2.6f * de; break;
        case D_CLAVE: d1 = decay(.022f * de); d2 = decay(.004f * de); end = .22f * de; break;
        case D_GUIRO: svc(&c, 3900.f * tu, 2.f); d1 = d2 = 1.f; end = .13f * de; break;
        case D_TIMBALE: svc(&c, 3100.f * tu, 1.5f); d1 = decay(.09f * de); d2 = decay(.045f * de); end = .6f * de; break;
        case D_TANK: svc(&c, 1700.f * tu, 2.4f); d1 = decay(.07f * de); d2 = decay(.008f * de); end = .5f * de; break;
        case D_PIPE: svc(&c, 820.f * tu, 2.8f); d1 = decay(.1f * de); d2 = decay(.012f * de); end = .7f * de; break;
        case D_ANVIL: svc(&c, 4800.f * tu, 2.6f); d1 = decay(.045f * de); d2 = decay(.006f * de); end = .32f * de; break;
        case D_CLANG: svc(&c, 1150.f * tu, 1.1f); d1 = decay(.13f * de); d2 = decay(.02f * de); end = .9f * de; break;
        case D_STATIC: svc(&c, 9000.f * tu, 1.f); d1 = decay(.018f * de); d2 = d1; end = .12f * de; break;
        case D_SOFTHAT: svc(&c, 5600.f * tu, .8f); d1 = decay(.02f * de); d2 = d1; end = .16f * de; break;
        case D_SOFTOPEN: svc(&c, 4700.f * tu, .75f); d1 = decay(.075f * de); d2 = d1; end = .5f * de; break;
        case D_SOFTRIDE: svc(&c, 3300.f * tu, .7f); d1 = decay(.16f * de); d2 = decay(.012f * de); end = .9f * de; break;
        case D_BLOCK: d1 = decay(.016f * de); d2 = decay(.005f * de); end = .16f * de; break;
        case D_LOBLOCK: d1 = decay(.024f * de); d2 = decay(.007f * de); end = .22f * de; break;
        case D_TICK: svc(&c, 3400.f * tu, 1.6f); d1 = decay(.007f * de); d2 = d1; end = .07f * de; break;
        case D_GHOST: svc(&c, 2100.f * tu, .8f); d1 = decay(.022f * de); d2 = decay(.04f * de); end = .25f * de; break;
        case D_BONGO: d1 = decay(.006f * de); d2 = decay(.05f * de); end = .3f * de; break;
        default: svc(&c, 2300.f * tu, 2.2f); d1 = decay(.018f * de); d2 = decay(.05f * de); end = .3f * de; break;
        }
        g = x->v * DLEV[d] * KL[d]; sv = g * (DREV[d] * room + (d > D_KICK2 ? all : 0)); pl = g * (1.f - clampf(DPAN[d], 0, 1)); pr = g * (1.f + clampf(DPAN[d], -1, 0));
        for (i = 0; i < n; i++) {
            float ns = noise(); o = 0;
            switch (md) {
            case D_KICK:
                x->ph = wrap(x->ph + (KP[0] + KP[1] * x->e + KP[2] * x->e2) * ISR); x->e *= d1;
                if (x->t > KP[4]) x->e2 *= d2; else x->e2 *= .99998f;
                o = sat(sn(x->ph) * KP[6] * x->e2) * 1.05f + (x->t < .004f ? ns * KP[7] * (1.f - x->t * 250.f) : 0.f); break;
            case D_KICK2:
                x->ph = wrap(x->ph + (62.f + 140.f * x->e) * tu * ISR); x->e *= d1; x->e2 *= d2; o = sn(x->ph) * x->e2; break;
            case D_CLAP: {
                float w = x->t < .033f ? x->t - .011f * (float)(i32)(x->t * 90.909f) : 0.f;
                float en = x->t < .033f ? 1.f - w * 80.f : x->e2; if (en < 0) en = 0; if (x->t >= .033f) x->e2 *= d2;
                svr(&x->f, &c, ns, &lo, &bp, &hp); svr(&x->g, &c2, bp, &lo, &hp, &o); o = o * en * 2.3f; break; }
            case D_SNARE:
                x->ph = wrap(x->ph + (178.f + 90.f * x->e * x->e) * tu * ISR); x->e *= d1; x->e2 *= d2; svr(&x->f, &c, ns, &lo, &bp, &hp);
                o = sn(x->ph) * x->e * .8f + hp * x->e2 * .8f; break;
            case D_HAT: case D_OPEN:
                svr(&x->f, &c, metal(x, 1.62f * tu) * KP[8] + ns * KP[9], &lo, &bp, &hp); x->e *= d1; o = hp * x->e * 1.5f; break;
            case D_RIDE: svr(&x->f, &c, metal(x, 1.93f * tu) + ns * .1f, &lo, &bp, &hp); x->e *= d1; x->e2 *= d2; o = hp * (x->e + x->e2) * 1.2f; break;
            case D_SHAKE: { float a = x->t < .014f ? x->t * 71.4f : 1.f; svr(&x->f, &c, ns, &lo, &bp, &hp); if (x->t > .014f) x->e *= d1; o = bp * a * x->e * 2.2f; break; }
            case D_TAMB: svr(&x->f, &c, ns * .6f + metal(x, 3.1f), &lo, &bp, &hp); x->e *= d1; o = (bp * 1.4f + hp * .5f) * x->e; break;
            case D_RIM: x->ph = wrap(x->ph + 1720.f * tu * ISR); x->ph2 = wrap(x->ph2 + 480.f * tu * ISR); x->e *= d1; x->e2 *= d2;
                svr(&x->f, &c, sn(x->ph) * x->e + sn(x->ph2) * x->e2 * .7f + ns * x->e * .3f, &lo, &bp, &hp); o = hp * 1.4f; break;
            case D_CONGA: x->ph = wrap(x->ph + (318.f + 60.f * x->e) * tu * ISR); x->e *= d1; x->e2 *= d2; o = sn(x->ph) * x->e2 + ns * x->e * .25f; break;
            case D_CONGLO: x->ph = wrap(x->ph + (212.f + 46.f * x->e) * tu * ISR); x->e *= d1; x->e2 *= d2; o = sn(x->ph) * x->e2 + ns * x->e * .2f; break;
            case D_BELL: x->ph = wrap(x->ph + 562.f * tu * ISR); x->ph2 = wrap(x->ph2 + 845.f * tu * ISR); x->e *= d1;
                svr(&x->f, &c, (x->ph < .5f ? .5f : -.5f) + (x->ph2 < .5f ? .5f : -.5f), &lo, &bp, &hp); o = (bp + lo * .3f) * x->e * 1.6f; break;
            case D_TOM: x->ph = wrap(x->ph + (98.f + 85.f * x->e) * tu * ISR); x->e *= d1; x->e2 *= d2; o = sat(sn(x->ph) * 1.4f) * x->e2; break;
            case D_CRASH: svr(&x->f, &c, metal(x, 2.37f) * .7f + ns * .6f, &lo, &bp, &hp); x->e *= d1; x->e2 *= d2; o = hp * (x->e * .8f + x->e2 * .5f); break;
            case D_CLAVE: x->ph = wrap(x->ph + 2450.f * tu * ISR); x->ph2 = wrap(x->ph2 + 3710.f * tu * ISR); x->e *= d1; x->e2 *= d2; o = sn(x->ph) * x->e * 1.1f + sn(x->ph2) * x->e2 * .5f; break;
            case D_GUIRO: { float w; x->ph = wrap(x->ph + (92.f + x->t * 420.f) * ISR); w = 1.f - x->ph; svr(&x->f, &c, ns * w * w, &lo, &bp, &hp); w = x->t / end; o = bp * (w < .2f ? w * 5.f : (1.f - w) * 1.25f) * 3.4f; break; }      /* a stick along the ridges */
            case D_TIMBALE: x->ph = wrap(x->ph + (292.f + 38.f * x->e2) * tu * ISR); x->ph2 = wrap(x->ph2 + 467.f * tu * ISR); x->e *= d1; x->e2 *= d2; svr(&x->f, &c, ns, &lo, &bp, &hp); o = sat(sn(x->ph) * x->e * 1.3f + sn(x->ph2) * x->e2 * .8f) + bp * x->e2 * .9f; break;
            /* two sines multiplied ring like struck steel; the squares behind a hat give the edge */
            case D_TANK: x->ph = wrap(x->ph + 437.f * tu * ISR); x->ph2 = wrap(x->ph2 + 1213.f * tu * ISR); x->e *= d1; x->e2 *= d2; svr(&x->f, &c, metal(x, 1.13f * tu) * .8f + ns * x->e2, &lo, &bp, &hp); o = (sn(x->ph) * sn(x->ph2) * .55f + bp * 1.1f) * x->e * 1.9f + bp * x->e2; break;
            case D_PIPE: x->ph = wrap(x->ph + 171.f * tu * ISR); x->ph2 = wrap(x->ph2 + 689.f * tu * ISR); x->e *= d1; x->e2 *= d2; svr(&x->f, &c, metal(x, .57f * tu) + ns * x->e2 * 1.4f, &lo, &bp, &hp); o = (sn(x->ph) * sn(x->ph2) * .6f + bp * 1.1f) * x->e * 1.9f + bp * x->e2; break;
            case D_ANVIL: x->ph = wrap(x->ph + 2130.f * tu * ISR); x->e *= d1; x->e2 *= d2; svr(&x->f, &c, metal(x, 3.7f * tu) + ns * x->e2, &lo, &bp, &hp); o = (bp * 1.5f + sn(x->ph) * .18f) * x->e * 2.6f; break;
            case D_CLANG: x->ph = wrap(x->ph + 92.f * tu * ISR); x->e *= d1; x->e2 *= d2; svr(&x->f, &c, metal(x, .83f * tu) * 1.4f + ns * (.25f + x->e2 * 2.f), &lo, &bp, &hp); o = sat(bp * x->e * 2.2f) * .9f + sn(x->ph) * x->e2 * .6f; break;
            case D_STATIC: svr(&x->f, &c, metal(x, 2.9f * tu) * 1.2f + ns * .4f, &lo, &bp, &hp); x->e *= d1; o = hp * x->e * 2.6f; break;
            case D_SOFTHAT: case D_SOFTOPEN: svr(&x->f, &c, ns, &lo, &bp, &hp); x->g.a += (bp - x->g.a) * .5f; x->e *= d1; o = x->g.a * x->e * (md == D_SOFTHAT ? 1.5f : .85f); break;      /* only the middle of the noise: no edge at the top, no ring */
            case D_SOFTRIDE: svr(&x->f, &c, ns, &lo, &bp, &hp); x->e *= d1; x->e2 *= d2; o = bp * (x->e * .4f + x->e2 * .6f); break;
            case D_BLOCK: case D_LOBLOCK: { float w = md == D_BLOCK ? 905.f : 548.f; x->ph = wrap(x->ph + w * tu * ISR); x->ph2 = wrap(x->ph2 + w * 2.42f * tu * ISR); x->e *= d1; x->e2 *= d2; o = (sn(x->ph) * x->e + sn(x->ph2) * x->e2 * .5f + ns * x->e2 * .12f) * .75f; break; }      /* wood: two partials, gone at once */
            case D_TICK: svr(&x->f, &c, ns, &lo, &bp, &hp); x->e *= d1; o = bp * x->e * 2.4f; break;
            case D_GHOST: x->ph = wrap(x->ph + (186.f + 60.f * x->e) * tu * ISR); x->e *= d1; x->e2 *= d2; svr(&x->f, &c, ns, &lo, &bp, &hp); o = sn(x->ph) * x->e * .22f + (hp * .5f + bp * .4f) * x->e2 * .56f; break;      /* a snare barely touched */
            case D_BONGO: x->ph = wrap(x->ph + (452.f + 130.f * x->e) * tu * ISR); x->e *= d1; x->e2 *= d2; o = sn(x->ph) * x->e2 + ns * x->e * .5f; break;
            default: svr(&x->f, &c, ns, &lo, &bp, &hp); x->e *= d1; x->e2 *= d2; o = bp * (x->e * 1.8f + x->e2 * .4f) * 1.6f; break;
            }
            if (KO[d] != 0) { x->lp += (o - x->lp) * .1f; o = KO[d] < 0 ? o + (o - x->lp) * KO[d] + x->lp * -KO[d] * .35f : o - x->lp * KO[d] * .92f + (o - x->lp) * KO[d] * .5f; }
            x->t += ISR; l[i] += o * pl; r[i] += o * pr; rv[i] += o * sv;
        }
        if (x->t > end) x->on = 0;
    }
}

/* ---------------------------------------------------------------- notes: one voice, four ways to make a tone */
enum { T_HARM, T_FM, T_SAW, T_VOX, T_FX, T_ACID, T_WT, T_PULSE, T_303 };
#define IS303(t) ((t) == T_ACID || (t) == T_303)
typedef struct {
    const char *name; u8 type;
    float h[6];                                 /* T_HARM: levels of harmonics 1 2 3 4 6 8; T_FM: ratio, index, index decay, ratio 2, index 2, level 2;
                                                 * T_SAW: copies (up to 7), detune (cents), sub level, square mix; T_ACID: 0 saw to 1 square;
                                                 * T_WT: table, start, how far the envelope moves it, how far the wobble does, wobble Hz, detune (cents); T_PULSE: width;
                                                 * T_303: 0 saw to 1 square, overdrive after the filter, how far the filter wanders over eight bars (octaves) */
    float a, d, s, r;                            /* seconds, sustain 0..1 */
    float cut, q, fenv, fdec, ktrk;              /* low-pass Hz, resonance, envelope in octaves, its decay, key tracking 0..1 */
    float drive, level, dly, rev, width, vib;
    float wob, trim;                             /* only on edited sounds: how far the filter wobbles, and the factory sound's loudness */
    float hold, full, slow;                      /* the same: seconds at the top before the decay; 1: short notes still get their whole attack and hold (.5: turned by hand, but no need); an effect's length, 1 or 0 as it was */
} patch_t;
#include "patches.h"
/* sound effects the candy layer places: no pitch */
enum { X_ZAP, X_RISER, X_CRASH, X_REV, X_BLIP, X_DROP, X_RIMECHO, X_CHIRP, X_FUZZ, X_RUMBLE, X_SWOOP, X_LASER, X_METAL, X_TAPE, X_BURST, X_HISS, X_LOTOM, NX };
static const patch_t FXP = {"FX", T_FX, {0}, .001f, 1.f, 1.f, .05f, 16000.f, .7f, 0, 1.f, 0, 1.f, .3f, .35f, .3f, .5f, 0};

static void kit_set(int kit, const u8 *sw, i8 (*tw)[4], int steel)      /* kit: animal times 2, plus which. sw: drums borrowed from another kit (1 up); tw: pitch, length, level, tone of each. steel: in techno's kits, 1 metal for congas, 3 wood blocks, a tick and a soft snare, 0 as they were; 4 more: softer hats */
{
    int i; for (i = 0; i < 16; i++) { int soft = steel & 4, c = sw[i] ? sw[i] - 1 : kit; const dkit_t *q = c < NC * 2 ? &KIT[c >> 1][c & 1] : &KIT4[c & 1]; const float *f = &q->kf; float t = q->tune[i], d = q->dec[i], l = (q->lev[i] ? ex2((float)q->lev[i] * .083048f) : 1.f) * q->gain;
        t += (float)tw[i][0] * .25f; d += (float)tw[i][1] * .28f; if (tw[i][2]) l *= tw[i][2] < -62 ? 0.f : ex2((float)tw[i][2] * (tw[i][2] < 0 ? .06f : .025f));
        KM[i] = (u8)i; if (c >> 1 == C_TOCO) KM[i] = i == D_RIM ? D_CLAVE : i == D_TAMB ? D_GUIRO : i == D_TOM ? D_TIMBALE : i == D_SNAP ? D_BONGO : (u8)i; if (steel & 3 && (c >> 1 == C_SSSVEN || c >= NC * 2)) { int w = (steel & 3) == 3; KM[i] = i == D_CONGA ? w ? D_BLOCK : D_TANK : i == D_CONGLO ? w ? D_LOBLOCK : D_PIPE : i == D_BELL ? w ? D_TICK : D_ANVIL : i == D_TOM ? w ? D_GHOST : D_CLANG : i == D_SHAKE && !w ? D_STATIC : (u8)i;
            if (w && (KM[i] >= D_BLOCK || i == D_SHAKE)) { t = q->tune[i] * .4f + (float)tw[i][0] * .25f; d = (float)tw[i][1] * .28f; if (i == D_SHAKE) l *= .7f; } }
        if (soft && (i == D_HAT || i == D_OPEN || i == D_RIDE || i == D_CRASH)) {
            if (c >> 1 == C_SSSVEN || c >= NC * 2) { KM[i] = i == D_HAT ? D_SOFTHAT : i == D_OPEN ? D_SOFTOPEN : D_SOFTRIDE; t = q->tune[i] * .3f + (float)tw[i][0] * .25f; if (i == D_CRASH) { d += 8.f; l *= 2.2f; } }
            else if (c >> 1 == C_STRETCH || c >> 1 == C_LEROY) l *= .56f; }
        KT[i] = t != 0 ? ex2(t * (1.f / 12.f)) : 1.f; KD[i] = d != 0 ? ex2(d * (1.f / 6.f)) : 1.f; KL[i] = l; KO[i] = (float)tw[i][3] * (1.f / 64.f);
        if (i == 0) { int j; for (j = 0; j < 8; j++) KP[j] = f[j]; if (tw[0][0]) { KP[0] *= KT[0]; KP[1] *= KT[0]; KP[2] *= KT[0]; } if (tw[0][1]) KP[5] *= KD[0]; }
        if (i == 4) { KP[8] = f[8]; KP[9] = f[9]; } }
}

#define NV 30
typedef struct {
    u8 on, layer, rel, fx; i32 tag, gate; u32 age; const patch_t *p;
    float f, tf, ph[7], ph2[2], env, fe, ie, vel, t, pan, seed; u8 atk; svf_t z, zr, v1, v2, v3; float trim, tone, rk;      /* rk: a release of its own, seconds; 0: the sound's */
    i32 hold, min;                               /* samples left at the top, and before the note may end */
} voice_t;
static voice_t vo[NV]; static u32 vage;
static float wander[5];                             /* the filter of each layer's 303s, slowly opening and closing */
static float note_tone, wob_hz = 4.f;               /* brightness of the note about to start (octaves); how fast edited sounds wobble */
static float lay_cut[5], lay_amp[5] = {1.f, 1.f, 1.f, 1.f, 1.f}, acid_open;     /* the moves reach in here: a layer's brightness (octaves) and level, and every 303's filter */
/* moving wavetables: 4 tables of 8 shapes, worked out at the start from their harmonics */
#define WL 256
static float WT[4][8][WL + 1];
static void wt_init(void)
{
    static const u8 VOW[8][2] = {{7, 11}, {6, 9}, {4, 7}, {3, 6}, {3, 14}, {2, 18}, {4, 16}, {6, 12}};          /* a o u oo ih ee eh a, as harmonic numbers */
    int t, k, h, i; for (t = 0; t < 4; t++) for (k = 0; k < 8; k++) { float *w = WT[t][k], pk = 0;
        for (i = 0; i <= WL; i++) w[i] = 0;
        for (h = 1; h <= 40; h++) { float a = 0, x, y;
            if (t == 0) { x = (float)h - 2.f - 2.6f * (float)k; a = (1.f / (float)h) * (.35f + 2.4f / (1.f + x * x * .16f)); if (h & 1) a *= 1.3f; }                    /* growl: a peak climbing the harmonics */
            else if (t == 1) { x = (float)(h - VOW[k][0]); y = (float)(h - VOW[k][1]); a = .5f / (float)(h * h) + .5f / (1.f + x * x) + .34f / (1.f + y * y); if (h > 26) a = 0; }   /* talking: vowels */
            else if (t == 2) { a = (h % (k + 2) == 1 || h == 1) ? 1.f / (.6f + .28f * (float)h) : .04f / (float)h; }                                                      /* metal: gaps that move */
            else { x = sn((float)(h * (k + 3)) * .071f); a = (.2f + x * x) / (float)h; if (h > 22) a = 0; }                                                               /* drone: slow drift */
            for (i = 0; i <= WL; i++) w[i] += a * sn((float)(h * i % WL) * (1.f / WL) + (t == 2 ? .25f * (float)(h & 1) : 0.f)); }
        for (i = 0; i <= WL; i++) { float v = w[i] < 0 ? -w[i] : w[i]; if (v > pk) pk = v; } for (i = 0; i <= WL; i++) w[i] *= .8f / pk; }
}
static inline float wt(const float *a, const float *b, float m, float p) { float q = p * WL, f; i32 i = (i32)q; if (i >= WL) i = WL - 1; f = q - (float)i; { float x = a[i] + (a[i + 1] - a[i]) * f, y = b[i] + (b[i + 1] - b[i]) * f; return x + (y - x) * m; } }
static float trim_of(const patch_t *p)
{
    return p->trim > 0 ? p->trim : p >= PATCH4 && p < PATCH4 + 4 ? TRIM4[p - PATCH4] : p >= &PATCH3[0][0] && p < &PATCH3[0][0] + 16 ? TRIM3[p - &PATCH3[0][0]] : p >= PATCH2 && p < PATCH2 + sizeof PATCH2 / sizeof *PATCH2 ? TRIM2[p - PATCH2] : p >= &PATCH[0][0][0] && p < &PATCH[0][0][0] + NC * 16 ? TRIM[0][0][p - &PATCH[0][0][0]] : 1.f;
}
static float note_r;
static voice_t *note_on(int layer, const patch_t *p, float midi, float vel, int gate, int tag, int fx)
{
    int i, b = 0, ob; u32 best = 0xFFFFFFFFu; voice_t *v;
    for (i = 0; i < NV; i++) {
        u32 s = !vo[i].on ? 0 : vo[i].rel ? 0x20000000u + (vo[i].age & 0xFFFFFFFu) : 0x40000000u + (vo[i].age & 0xFFFFFFFu);
        if (s < best) { best = s; b = i; }
    }
    v = &vo[b]; ob = v->on; memset(v, 0, sizeof *v); (void)ob;
    v->on = 1; v->layer = (u8)layer; v->p = p; v->f = hz(midi); v->vel = vel; v->gate = gate; v->tag = tag; v->age = ++vage;
    v->fe = v->ie = 1.f; v->atk = 1; v->fx = (u8)fx; v->pan = 0;
    for (i = 0; i < 6; i++) { v->ph[i] = p->type == T_SAW ? (noise() + 1.f) * .499f : 0; } v->ph[6] = wrap(v->ph[2] + v->ph[4]); v->tf = v->f;
    v->tone = note_tone; v->trim = trim_of(p) * hitg; v->rk = note_r;
    if (p->full > .9f) v->min = (i32)((p->a + p->hold) * SR) + 32;
    return v;
}
static void note_off(int tag) { int i; for (i = 0; i < NV; i++) if (vo[i].on && vo[i].tag == tag) vo[i].rel = 1; }
static void layer_off(int layer) { int i; for (i = 0; i < NV; i++) if (vo[i].on && vo[i].layer == layer) { vo[i].rel = 1; vo[i].min = 0; } }
static void all_off(void) { int i; for (i = 0; i < NV; i++) { vo[i].rel = 1; vo[i].min = 0; vo[i].atk = 0; } }

static void voice_render(voice_t *v, float *l, float *r, float *dl, float *rv, u32 n, float lev, float ech, float wet, float all)
{
    const patch_t *p = v->p; u32 i, j; float ka = ISR / p->a, kd = decay(p->d), kr = decay(v->rk > 0 ? v->rk : p->r), kf = decay(p->type == T_303 && v->vel > .9f ? p->fdec * .65f : p->fdec), post = p->h[1], ki = decay(p->type == T_FM ? p->h[2] : .1f);
    float g = p->level * lev * v->vel * v->trim * lay_amp[v->layer], w = p->width, dt = v->f * ISR, sdl = ech < 0 ? -ech : p->dly * ech, srv = wet < 0 ? -wet : p->rev * wet + (v->layer == 1 ? 0 : all);      /* below 0: that much, whatever the sound */
    float dts = p->slow > 0 ? ISR / p->slow : ISR;
    static const float HN[6] = {1, 2, 3, 4, 6, 8};
    for (i = 0; i < n; i += 16) {
        u32 m = n - i < 16 ? n - i : 16; svc_t c, f1, f2, f3; float vb = 1.f, fc, wm = 0, wd = 1.f; const float *wa = WT[0][0], *wb = wa; int wi;
        if (v->tf != v->f) { v->f += (v->tf - v->f) * (p->type == T_303 ? .011f : .02f); if (v->f - v->tf < .01f && v->tf - v->f < .01f) v->f = v->tf; dt = v->f * ISR; }
        fc = p->cut * ex2(lay_cut[v->layer] + v->tone + (p->wob > 0 ? p->wob * sn(wrap(v->t * wob_hz + .75f)) : 0.f) + (p->type == T_303 ? acid_open + wander[v->layer] * p->h[2] + (v->vel > .9f ? 1.2f : 0.f) : p->type == T_ACID ? acid_open + (v->vel > .9f ? .7f : 0.f) : 0.f) + p->fenv * v->fe * (.6f + .4f * v->vel) + p->ktrk * (v->f > 0 ? (v->f - 220.f) * .0022f : 0)); if (fc > 17000.f) fc = 17000.f;
        svc(&c, fc, IS303(p->type) ? p->q * (v->vel > .9f ? 1.25f : p->type == T_303 ? .95f : .8f) : p->q); if (IS303(p->type)) svc(&f1, fc * 1.3f, .6f);
        if (p->type == T_WT) { float m = clampf(p->h[1] + p->h[2] * v->fe + p->h[3] * (.5f + .5f * sn(v->t * p->h[4] + .75f)), 0, .999f) * 7.f; int t = (int)p->h[0]; wi = (int)m; wm = m - (float)wi; wa = WT[t][wi]; wb = WT[t][wi + 1]; wd = 1.f + p->h[5] * .00058f; }
        if (p->vib > 0) vb = ex2(p->vib * (1.f / 1200.f) * sn(wrap(v->t * 5.4f)) * clampf(v->t * 4.f, 0, 1));
        if (p->type == T_VOX) { float mo = clampf(v->t * 5.f, 0, 1); svc(&f1, p->h[0] * (1.f - .12f * mo), 7.f); svc(&f2, p->h[1], 9.f); svc(&f3, p->h[2], 8.f); }
        if (p->type == T_FX && (v->fx == X_RISER || v->fx == X_REV)) svc(&f1, v->fx == X_RISER ? 300.f * ex2(5.f * v->t / (v->gate > 0 ? 2.f : 2.f)) : 3000.f, 1.4f);
        for (j = 0; j < m; j++) {
            float a = 0, b = 0, lo, bp, hp, lo2, x; int k; u32 q = i + j;
            switch (p->type) {
            case T_HARM: for (k = 0; k < 6; k++) if (p->h[k] > 0 && v->f * HN[k] < 15000.f) { v->ph[k] = wrap(v->ph[k] + dt * HN[k] * vb); a += p->h[k] * sn(v->ph[k]); }
                if (v->t < .004f) a += noise() * .25f; b = a; break;
            case T_FM: { float ix = p->h[1] * v->ie * (.55f + .45f * v->vel);
                v->ph[0] = wrap(v->ph[0] + dt * vb); v->ph[1] = wrap(v->ph[1] + dt * p->h[0]); v->ph[2] = wrap(v->ph[2] + dt * p->h[3]);
                v->ph[3] = wrap(v->ph[3] + dt * vb * 1.0035f);
                x = p->h[4] * v->ie * v->ie * sn(v->ph[2]);
                a = sn(v->ph[0] + 4.f + ix * .5f * sn(v->ph[1]) + x * .3f); b = sn(v->ph[3] + 4.f + ix * .5f * sn(v->ph[1]) - x * .3f);
                if (v->min <= 0) v->ie *= ki; break; }
            case T_SAW: { int nc = (int)p->h[0]; float gn = nc > 1 ? 1.f / (.6f + .4f * (float)nc) : 1.f;
                for (k = 0; k < nc; k++) { float dd = nc > 1 ? ((float)k / (float)(nc - 1) - .5f) : 0, fd = dt * (1.f + dd * p->h[1] * .00116f);
                    v->ph[k] = wrap(v->ph[k] + fd); x = saw(v->ph[k], fd);
                    if (p->h[3] > 0) { float ps = wrap(v->ph[k] + .5f); x -= p->h[3] * saw(ps, fd); }
                    a += x * gn * (1.f + dd * 1.4f); b += x * gn * (1.f - dd * 1.4f); }
                if (p->h[2] > 0) { v->ph2[0] = wrap(v->ph2[0] + dt); x = p->h[2] * sn(v->ph2[0]); a += x; b += x; } break; }
            case T_VOX: { float s; v->ph[0] = wrap(v->ph[0] + dt * vb * (1.f - .06f * (v->t < .06f ? 1.f - v->t * 16.f : 0))); v->ph[1] = wrap(v->ph[1] + dt * vb * 1.006f);
                s = saw(v->ph[0], dt) + .6f * saw(v->ph[1], dt) + noise() * .12f;
                svr(&v->v1, &f1, s, &lo, &bp, &hp); a = bp * 1.2f; svr(&v->v2, &f2, s, &lo, &bp, &hp); a += bp * .8f; svr(&v->v3, &f3, s, &lo, &bp, &hp); a += bp * .4f; b = a; break; }
            case T_ACID: case T_303: v->ph[0] = wrap(v->ph[0] + dt); x = saw(v->ph[0], dt); if (p->h[0] > 0) { float ps = wrap(v->ph[0] + .5f); x -= p->h[0] * saw(ps, dt); }
                svr(&v->v1, &f1, x, &a, &bp, &hp); b = a; break;
            case T_WT: v->ph[0] = wrap(v->ph[0] + dt * vb * wd); v->ph[1] = wrap(v->ph[1] + dt * vb * (2.f - wd)); a = wt(wa, wb, wm, v->ph[0]); b = wt(wa, wb, wm, v->ph[1]);
                if (w <= 0) { a = (a + b) * .7f; b = a; } break;
            case T_PULSE: { float ps; v->ph[0] = wrap(v->ph[0] + dt * vb); ps = wrap(v->ph[0] + p->h[0]); a = saw(v->ph[0], dt) - saw(ps, dt); b = a; break; }
            default: { float t = v->t;
                switch (v->fx) {
                case X_ZAP: v->ph[0] = wrap(v->ph[0] + (180.f + 3800.f * ex2(-t * 26.f)) * ISR); a = sn(v->ph[0]) * ex2(-t * 11.f); break;
                case X_RISER: svr(&v->v1, &f1, noise(), &lo, &bp, &hp); a = bp * clampf(t * .5f, 0, 1) * 1.3f; break;
                case X_REV: svr(&v->v1, &f1, noise(), &lo, &bp, &hp); a = (bp + hp * .4f) * clampf(t * 2.1f, 0, 1) * clampf(t * 2.1f, 0, 1) * 1.1f; break;
                case X_CRASH: a = 0; break;
                case X_FUZZ: { float d2 = 110.f * ex2(t * 1.5f) * ISR; v->ph[0] = wrap(v->ph[0] + d2); v->ph[1] = wrap(v->ph[1] + d2 * 1.01f); a = sat((saw(v->ph[0], d2) + saw(v->ph[1], d2)) * 2.5f) * clampf(t * .5f, 0, 1) * .5f; break; }
                case X_RUMBLE: v->ph[0] = wrap(v->ph[0] + (43.f + 10.f * ex2(-t * 30.f)) * ISR); a = sat((sn(v->ph[0]) + noise() * .1f) * 3.f) * clampf(t * 40.f, 0, 1) * ex2(-t * 9.f) * 1.6f; break;
                case X_SWOOP: { float d2 = 330.f * ex2(t < .5f ? t * 4.f : 2.f) * ISR; v->ph[0] = wrap(v->ph[0] + d2); v->ph[1] = wrap(v->ph[1] + d2 * 1.012f); v->ph[2] = wrap(v->ph[2] + d2 * .99f); a = (saw(v->ph[0], d2) + saw(v->ph[1], d2) + saw(v->ph[2], d2)) * .2f * clampf(t * 5.f, 0, 1) * (t > .5f ? ex2((.5f - t) * 9.f) : 1.f); break; }
                case X_LASER: v->ph[0] = wrap(v->ph[0] + (90.f + 5200.f * ex2(-t * 13.f)) * ISR); a = sat(sn(v->ph[0]) * 2.f) * ex2(-t * 7.f) * .8f; break;
                case X_LOTOM: v->ph[0] = wrap(v->ph[0] + (86.f + 95.f * ex2(-t * 26.f)) * ISR); a = sat(sn(v->ph[0]) * 1.5f) * ex2(-t * 11.f) * 1.2f; break;      /* a low tom, for the echo to carry off */
                case X_METAL: v->ph[0] = wrap(v->ph[0] + 317.f * ISR); v->ph[1] = wrap(v->ph[1] + 523.7f * ISR); a = sn(v->ph[0] + 1.f + .6f * ex2(-t * 5.f) * sn(v->ph[1])) * ex2(-t * 5.f) + noise() * ex2(-t * 60.f) * .4f; break;
                case X_TAPE: { float d2 = 220.f * (1.f + .12f * sn(wrap(t * 3.1f)) + .05f * sn(wrap(t * 7.3f))) * ex2(-t * .8f) * ISR; v->ph[0] = wrap(v->ph[0] + d2); a = (saw(v->ph[0], d2) * .4f + sn(v->ph[0]) * .4f) * ex2(-t * 3.f); break; }
                case X_BURST: { float d2 = (v->f < 200.f ? v->f : 98.f) * ISR; svc_t s; svc(&s, 260.f * ex2(4.f * (t < .2f ? t * 5.f : 1.f - (t - .2f) * 4.f)), 11.f); v->ph[0] = wrap(v->ph[0] + d2); svr(&v->v1, &s, saw(v->ph[0], d2), &lo, &bp, &hp); a = sat(lo * 1.6f) * ex2(-t * 5.f) * .8f; break; }
                case X_HISS: a = noise() * clampf(t * 3.f, 0, 1) * ex2(-t * 4.f) * .35f; break;
                case X_BLIP: v->ph[0] = wrap(v->ph[0] + v->f * ISR); a = sn(v->ph[0]) * ex2(-t * 34.f); break;
                case X_DROP: v->ph[0] = wrap(v->ph[0] + (42.f + 190.f * ex2(-t * 5.f)) * ISR); a = sat(sn(v->ph[0]) * 2.f) * ex2(-t * 2.4f) * 1.4f; break;
                case X_RIMECHO: v->ph[0] = wrap(v->ph[0] + 1300.f * ISR); a = (sn(v->ph[0]) + noise() * .4f) * ex2(-t * 90.f) * 1.2f; break;
                default: v->ph[0] = wrap(v->ph[0] + (900.f + 700.f * sn(wrap(t * 17.f))) * ISR); a = sn(v->ph[0]) * ex2(-t * 13.f); break;
                } b = a; } }
            if (v->rel && v->min <= 0 && (p->full > 0 || v->rk > 0 || (v->tag >= 0 && v->t > 4.f))) v->atk = 0;      /* let go on the way up: down from there. A key tapped on a slow factory sound as well in the end, or it never stops; loops made before keep their drone */
            if (v->atk) { v->env += ka; if (v->env >= 1.f) { v->env = 1.f; v->atk = 0; v->hold = (i32)(p->hold * SR); } }
            else if (v->hold > 0) v->hold--;
            else if (!v->rel || v->min > 0) v->env = p->s + (v->env - p->s) * kd;
            if (v->min > 0) v->min--; else { if (v->rel) v->env *= kr; v->fe *= kf; }      /* the filter waits at its brightest too */
            if (v->gate > 0 && !--v->gate) v->rel = 1;
            a = sat(a * p->drive * .8f); b = sat(b * p->drive * .8f);
            svr(&v->z, &c, a, &lo, &bp, &hp); if (w > 0) svr(&v->zr, &c, b, &lo2, &bp, &hp); else { if (p->type == T_303) lo = sat(lo * post); lo2 = lo; }      /* the scream: resonance into overdrive */
            { float mid = (lo + lo2) * .5f, sd = (lo - lo2) * .5f * (1.f + w), e = v->env * g; lo = (mid + sd) * e; lo2 = (mid - sd) * e; }
            l[q] += lo; r[q] += lo2; x = (lo + lo2) * .5f; dl[q] += x * sdl; rv[q] += x * srv; if (v->hold <= 0) v->t += dts;
        }
    }
    if ((v->env < 2e-4f && !v->atk) || (p->type == T_FX && v->t > 2.2f)) v->on = 0;
}

/* ---------------------------------------------------------------- echo and room */
#define DLN 65536
static float DL[2][DLN]; static u32 dw; static svf_t dz[2], dzh[2];
static float dl_time = 16000.f;
static void echo(const float *in, float *l, float *r, u32 n, float target, float fb)
{
    svc_t c, h; u32 i; float a, b, lo, bp, hp; svc(&c, 3600.f, .7f); svc(&h, 260.f, .7f);
    if (target > DLN - 8) target = DLN - 8;
    for (i = 0; i < n; i++) {
        float p, f; u32 k; dl_time += (target - dl_time) * .0004f; p = (float)dw + (float)DLN - dl_time; k = (u32)p; f = p - (float)k;
        a = DL[0][k % DLN] * (1 - f) + DL[0][(k + 1) % DLN] * f; b = DL[1][k % DLN] * (1 - f) + DL[1][(k + 1) % DLN] * f;
        svr(&dz[0], &c, a, &a, &bp, &hp); svr(&dzh[0], &h, a, &lo, &bp, &a); svr(&dz[1], &c, b, &b, &bp, &hp); svr(&dzh[1], &h, b, &lo, &bp, &b);
        DL[0][dw] = sat(in[i] + b * fb); DL[1][dw] = sat(a * fb); dw = (dw + 1) % DLN;       /* ping-pong */
        l[i] += a; r[i] += b;
    }
}
/* The reverb: a big smooth hall, after a DJ mixer's: size sets how long it rings, and the kick and bass stay out of it. It
 * runs at half the rate: four short all-passes blur the sound, then eight long lines feed each other. In 16 bits it takes 27 KB. */
#define RVN 2104
static const u16 RL_[8] = {1009, 1171, 1291, 1433, 1601, 1759, 1907, 2081}, RA_[4] = {113, 163, 241, 397};
static float RV[8][RVN], RAP[4][400], rlp[8], rg[8], rin, rng_, r0_, r1_, rpl, rpr, rh1, rh2, rlf; static u16 rwp, rap_[4]; static u8 rodd;
static float rev_len = 2.6f;                    /* seconds until it is gone, on its way to where the size button put it */
static float rev_secs(int pct) { return .45f * ex2((float)pct * .0455f); }      /* 10%: .6 s, 50%: 2.2 s, 100%: 10.5 s */
static void room(const float *in, float *l, float *r, u32 n, int pct)
{
    u32 i; int k; float half = SR * .5f, hc = 1.f - ex2(-9.0647f * 230.f / half), dc_ = 1.f - ex2(-9.0647f * (3600.f + 22.f * (float)pct) / half); rev_len += (rev_secs(pct) - rev_len) * .02f;
    for (k = 0; k < 8; k++) rg[k] = ex2(-9.9658f * (float)RL_[k] / (rev_len * half)); rng_ = .42f * ex2(-.33f * ((float)pct - 50.f) * .02f);
    for (i = 0; i < n; i++) {
        if (!rodd) { rin = in[i]; l[i] += (rpl + r0_) * .5f; r[i] += (rpr + r1_) * .5f; rodd = 1; continue; }
        { float x = (rin + in[i]) * .5f, y[8], a, b, m, o0 = 0, o1 = 0; rodd = 0;
          rh1 += (x - rh1) * hc; x -= rh1; rh2 += (x - rh2) * hc; x -= rh2; x *= rng_;            /* nothing under 230 Hz goes in */
          for (k = 0; k < 4; k++) { float z = RAP[k][rap_[k]], w = x + z * .64f; RAP[k][rap_[k]] = w; x = z - w * .64f; if (++rap_[k] >= RA_[k]) rap_[k] = 0; }
          rlf = wrap(rlf + .37f / half);
          for (k = 0; k < 8; k++) { u32 q = (u32)rwp + RVN - RL_[k]; if (k & 1) y[k] = RV[k][q % RVN]; else { float p = 9.f + 8.f * sn(wrap(rlf + (float)k * .125f)), fr; u32 z = (u32)p; fr = p - (float)z; y[k] = RV[k][(q + z) % RVN] * (1 - fr) + RV[k][(q + z + 1) % RVN] * fr; }      /* every other line drifts a little, so it never rings on one note */
              rlp[k] += (y[k] - rlp[k]) * dc_; y[k] = rlp[k] * rg[k]; }
          for (k = 0; k < 8; k++) { o0 += k & 2 ? -y[k] : y[k]; o1 += k & 4 ? -y[k] : y[k]; }
          for (k = 0; k < 8; k += 2) { a = y[k]; b = y[k + 1]; y[k] = a + b; y[k + 1] = a - b; }
          for (k = 0; k < 8; k++) if (!(k & 2)) { a = y[k]; b = y[k + 2]; y[k] = a + b; y[k + 2] = a - b; }
          for (k = 0; k < 4; k++) { a = y[k]; b = y[k + 4]; y[k] = a + b; y[k + 4] = a - b; }
          for (k = 0; k < 8; k++) { m = y[k] * .353553f + (k & 1 ? -x : x); RV[k][rwp] = m; }
          if (++rwp >= RVN) rwp = 0;
          rpl = r0_; rpr = r1_; r0_ = o0; r1_ = o1; l[i] += rpl; r[i] += rpr; }
    }
}
