/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Vibe Zoo: sound (the FM-1 version: same sounds, whole-number phases, and echo, room and stutter that fit its memory). Portable C, no libraries, single precision, so the same file can be built for the FM-1.
 * Everything is synthesised; there are no samples. */
#pragma once
typedef unsigned char u8; typedef signed char i8; typedef unsigned short u16; typedef unsigned int u32; typedef int i32;
void *memset(void *d, int c, __SIZE_TYPE__ n); void *memcpy(void *d, const void *s, __SIZE_TYPE__ n);

/* a sine as value and slope, read by a 32-bit phase: a whole turn is 2^32 */
#define TAB 1024
typedef struct { float v, d; } sn_t;
static sn_t SINT[TAB]; static float SR = 44100.f, ISR = 1.f / 44100.f;
static u32 nseed = 22222;
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float noise(void) { nseed = nseed * 1664525u + 1013904223u; return (float)(i32)nseed * (1.f / 2147483648.f); }
static float ex2(float x)                      /* 2^x */
{
    union { float f; i32 i; } u; float f; i32 n;
    x = clampf(x, -120.f, 120.f); n = (i32)x; if (x < 0 && (float)n != x) n--; f = x - (float)n;
    u.f = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * 0.0015041f))));   /* exactly 2 at f = 1 */
    u.i += (i32)((u32)n << 23); return u.f;
}
static inline float decay(float sec) { float d = 1.f / (sec * SR + 1.f); return 1.f - d + d * d * .5f - d * d * d * (1.f / 6.f); }   /* per sample, to 1/e in sec */
static inline float snu(u32 p) { const sn_t *s = &SINT[p >> 22]; return s->v + s->d * (float)(i32)(p & 0x3FFFFFu); }
static inline u32 turns(float x) { return (u32)(i32)(x * 268435456.f) << 4; }   /* to a phase; |x| < 8 */
static inline float sn(float ph) { return snu(turns(ph)); }   /* sine of ph turns */
static inline float noise1(u32 *s) { *s = *s * 1664525u + 1013904223u; return (float)(i32)*s * (1.f / 2147483648.f); }
static inline float wrap(float p) { return p >= 1.f ? p - (float)(i32)p : p; }
static inline float sat(float x) { x = clampf(x, -3.f, 3.f); return x * (27.f + x * x) / (27.f + 9.f * x * x); }
static inline float sawu(u32 p, u32 inc, float rdt)      /* a saw with its corner rounded; inc a sample's step, rdt 1 / inc */
{
    float o = (float)(i32)(p ^ 0x80000000u) * (1.f / 2147483648.f), t;
    if (p < inc) { t = (float)p * rdt; return o - (t + t - t * t - 1.f); }
    if (p > 0u - inc) { t = (float)(i32)p * rdt; return o - (t * t + t + t + 1.f); }
    return o;
}
static inline float hz(float midi) { return 440.f * ex2((midi - 69.f) * (1.f / 12.f)); }
static float sin1(float t)
{
    float x, y; if (t > .5f) return -sin1(1.f - t); if (t > .25f) t = .5f - t; x = t * 6.2831853f; y = x * x;
    return x * (1.f - y * (1.f / 6.f) * (1.f - y * (1.f / 20.f) * (1.f - y * (1.f / 42.f) * (1.f - y * (1.f / 72.f) * (1.f - y * (1.f / 110.f))))));
}
static void dsp_init(float sr)
{
    /* sine from its series, folded to a quarter turn: no libm, no double */
    int i; for (i = 0; i < TAB; i++) SINT[i].v = sin1((float)i * (1.f / TAB));
    for (i = 0; i < TAB; i++) SINT[i].d = (SINT[(i + 1) & (TAB - 1)].v - SINT[i].v) * (1.f / 4194304.f);
    SR = sr; ISR = 1.f / sr;
}
/* state-variable filter (trapezoidal) */
typedef struct { float a, b; } svf_t;
typedef struct { float a1, a2, a3, k; } svc_t;
static void svc(svc_t *c, float f, float q)
{
    float w = clampf(f, 16.f, SR * 0.45f) * ISR * 0.5f, g = sn(w) / sn(w + 0.25f);
    c->k = 1.f / q; c->a1 = 1.f / (1.f + g * (g + c->k)); c->a2 = g * c->a1; c->a3 = g * c->a2;
}
static inline void calm(svf_t *z) { if (z->a < 1e-15f && z->a > -1e-15f) z->a = 0; if (z->b < 1e-15f && z->b > -1e-15f) z->b = 0; }   /* once a block */
static inline void svr(svf_t *z, const svc_t *c, float x, float *lp, float *bp, float *hp)
{
    float v3 = x - z->b, v1 = c->a1 * z->a + c->a2 * v3, v2 = z->b + c->a2 * z->a + c->a3 * v3;
    z->a = 2.f * v1 - z->a; z->b = 2.f * v2 - z->b;
    *lp = v2; *bp = v1 * c->k; *hp = x - c->k * v1 - v2;
}

/* ---------------------------------------------------------------- drums: 16, one voice each */
enum { D_KICK, D_KICK2, D_CLAP, D_SNARE, D_HAT, D_OPEN, D_RIDE, D_SHAKE, D_TAMB, D_RIM, D_CONGA, D_CONGLO, D_BELL, D_TOM, D_CRASH, D_SNAP, ND };
enum { D_CLAVE = ND, D_GUIRO, D_TIMBALE, D_BONGO, D_TANK, D_PIPE, D_ANVIL, D_CLANG, D_STATIC, D_BLOCK, D_LOBLOCK, D_TICK, D_GHOST, D_SOFTHAT, D_SOFTOPEN, D_SOFTRIDE };      /* what rim, tambourine, tom and snap turn into in Toco's kits; and conga, low conga, bell, tom and shaker in techno: all metal */
static u8 KM[16];                                /* the model each drum uses, from the kit */
static float KT[16], KD[16], KL[16], KP[10] = {47.f, 175.f, 34.f, .021f, .05f, .105f, 2.1f, .28f, 1.3f, .55f};     /* the kit in use, worked out by kit_set */
typedef struct { u8 on; float t, v, e, e2, lp; u32 ph, ph2, mp[6]; svf_t f, g; } drum_t;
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
static inline float metal(u32 *p, const u32 *k)            /* six squares */
{
    u32 a = p[0] += k[0], b = p[1] += k[1], c = p[2] += k[2], d = p[3] += k[3], e = p[4] += k[4], f = p[5] += k[5];
    return (float)(i32)(3u - ((a >> 31) + (b >> 31) + (c >> 31) + (d >> 31) + (e >> 31) + (f >> 31))) * .332f;
}
#define DB 128                                             /* the longest stretch drawn at once */
#define DRUM for (i = 0; i < n; i++)
#define STEP(ph, hz_) ph += (u32)(i32)((hz_) * sp) << 4    /* a phase on by one sample of that many Hz */
#define NOISE svr(&f, &c, noise(), &lo, &bp, &hp)
static void drum_render(float *l, float *r, float *rv, u32 n, float room, float all)      /* room: how much of each one's own share of reverb; all: how much of everything but the kick on top */
{
    static float o[DB]; int d; u32 i;
    for (d = 0; d < ND; d++) {
        drum_t *x = &dr[d]; svc_t c, c2; int md = KM[d]; float d1, d2, lo, bp, hp, pl, pr, g, sv, end, tu = KT[d], de = KD[d], t = x->t, e = x->e, e2 = x->e2, sp = ISR * 268435456.f, met = 0; u32 mk[6], ph = x->ph, ph2 = x->ph2; svf_t f = x->f, f2 = x->g;
        if (!x->on) continue;
        switch (md) {
        case D_KICK: d1 = decay(KP[3]); d2 = decay(KP[5]); end = .75f * (KP[5] > .105f ? KP[5] * 9.52381f : 1.f); break;
        case D_KICK2: d1 = decay(.016f * de); d2 = decay(.1f * de); end = .4f * de; break;
        case D_CLAP: svc(&c, 1150.f * tu, 1.6f); svc(&c2, 700.f * tu, .7f); d1 = decay(.0075f * de); d2 = decay(.085f * de); end = .5f * de; break;
        case D_SNARE: svc(&c, 1900.f * tu, .8f); d1 = decay(.05f * de); d2 = decay(.085f * de); end = .45f * de; break;
        case D_HAT: svc(&c, 8200.f * tu, .9f); d1 = decay(.026f * de); d2 = d1; end = .18f * de; met = 1.62f * tu; break;
        case D_OPEN: svc(&c, 7400.f * tu, .9f); d1 = decay(.12f * de); d2 = d1; end = .7f * de; met = 1.62f * tu; break;
        case D_RIDE: svc(&c, 5200.f * tu, .8f); d1 = decay(.32f * de); d2 = decay(.03f * de); end = 1.5f * de; met = 1.93f * tu; break;
        case D_SHAKE: svc(&c, 6200.f * tu, 1.1f); d1 = decay(.035f * de); d2 = d1; end = .22f * de; break;
        case D_TAMB: svc(&c, 7600.f * tu, 1.4f); d1 = decay(.06f * de); d2 = d1; end = .35f * de; met = 3.1f; break;
        case D_RIM: d1 = decay(.012f * de); d2 = decay(.02f * de); svc(&c, 900.f * tu, .7f); end = .12f * de; break;
        case D_CONGA: d1 = decay(.012f * de); d2 = decay(.1f * de); end = .5f * de; break;
        case D_CONGLO: d1 = decay(.014f * de); d2 = decay(.11f * de); end = .7f * de; break;
        case D_BELL: svc(&c, 2100.f * tu, 1.2f); d1 = decay(.06f * de); d2 = d1; end = .4f * de; break;
        case D_TOM: d1 = decay(.05f * de); d2 = decay(.12f * de); end = .8f * de; break;
        case D_CRASH: svc(&c, 4200.f * tu, .7f); d1 = decay(.55f * de); d2 = decay(.06f * de); end = 2.6f * de; met = 2.37f; break;
        case D_CLAVE: d1 = decay(.022f * de); d2 = decay(.004f * de); end = .22f * de; break;
        case D_GUIRO: svc(&c, 3900.f * tu, 2.f); d1 = d2 = 1.f; end = .13f * de; break;
        case D_TIMBALE: svc(&c, 3100.f * tu, 1.5f); d1 = decay(.09f * de); d2 = decay(.045f * de); end = .6f * de; break;
        case D_TANK: svc(&c, 1700.f * tu, 2.4f); d1 = decay(.07f * de); d2 = decay(.008f * de); end = .5f * de; met = 1.13f * tu; break;
        case D_PIPE: svc(&c, 820.f * tu, 2.8f); d1 = decay(.1f * de); d2 = decay(.012f * de); end = .7f * de; met = .57f * tu; break;
        case D_ANVIL: svc(&c, 4800.f * tu, 2.6f); d1 = decay(.045f * de); d2 = decay(.006f * de); end = .32f * de; met = 3.7f * tu; break;
        case D_CLANG: svc(&c, 1150.f * tu, 1.1f); d1 = decay(.13f * de); d2 = decay(.02f * de); end = .9f * de; met = .83f * tu; break;
        case D_STATIC: svc(&c, 9000.f * tu, 1.f); d1 = decay(.018f * de); d2 = d1; end = .12f * de; met = 2.9f * tu; break;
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
        if (met > 0) for (i = 0; i < 6; i++) mk[i] = turns(METAL[i] * met * ISR);
        switch (md) {
        case D_KICK: DRUM { STEP(ph, KP[0] + KP[1] * e + KP[2] * e2); e *= d1; e2 *= t > KP[4] ? d2 : .99998f;
                o[i] = sat(snu(ph) * KP[6] * e2) * 1.05f; if (t < .004f) o[i] += noise() * KP[7] * (1.f - t * 250.f); t += ISR; } break;
        case D_KICK2: DRUM { STEP(ph, (62.f + 140.f * e) * tu); e *= d1; e2 *= d2; o[i] = snu(ph) * e2; } break;
        case D_CLAP: DRUM { float en;
            if (t < .033f) { en = 1.f - (t - .011f * (float)(i32)(t * 90.909f)) * 80.f; if (en < 0) en = 0; } else { en = e2; e2 *= d2; }
            NOISE; svr(&f2, &c2, bp, &lo, &hp, &o[i]); o[i] *= en * 2.3f; t += ISR; } break;
        case D_SNARE: DRUM { STEP(ph, (178.f + 90.f * e * e) * tu); e *= d1; e2 *= d2; NOISE; o[i] = (snu(ph) * e + hp * e2) * .8f; } break;
        case D_HAT: case D_OPEN: DRUM { svr(&f, &c, metal(x->mp, mk) * KP[8] + noise() * KP[9], &lo, &bp, &hp); e *= d1; o[i] = hp * e * 1.5f; } break;
        case D_RIDE: DRUM { svr(&f, &c, metal(x->mp, mk) + noise() * .1f, &lo, &bp, &hp); e *= d1; e2 *= d2; o[i] = hp * (e + e2) * 1.2f; } break;
        case D_SHAKE: DRUM { float a = 1.f; NOISE; if (t < .014f) a = t * 71.4f; else e *= d1; o[i] = bp * a * e * 2.2f; t += ISR; } break;
        case D_TAMB: DRUM { svr(&f, &c, noise() * .6f + metal(x->mp, mk), &lo, &bp, &hp); e *= d1; o[i] = (bp * 1.4f + hp * .5f) * e; } break;
        case D_RIM: { u32 i1 = turns(1720.f * tu * ISR), i2 = turns(480.f * tu * ISR); DRUM { ph += i1; ph2 += i2; e *= d1; e2 *= d2; svr(&f, &c, snu(ph) * e + snu(ph2) * e2 * .7f + noise() * e * .3f, &lo, &bp, &hp); o[i] = hp * 1.4f; } break; }
        case D_CONGA: DRUM { STEP(ph, (318.f + 60.f * e) * tu); e *= d1; e2 *= d2; o[i] = snu(ph) * e2 + noise() * e * .25f; } break;
        case D_CONGLO: DRUM { STEP(ph, (212.f + 46.f * e) * tu); e *= d1; e2 *= d2; o[i] = snu(ph) * e2 + noise() * e * .2f; } break;
        case D_BELL: { u32 i1 = turns(562.f * tu * ISR), i2 = turns(845.f * tu * ISR); DRUM { ph += i1; ph2 += i2; e *= d1; svr(&f, &c, (float)(i32)(1u - (ph >> 31) - (ph2 >> 31)), &lo, &bp, &hp); o[i] = (bp + lo * .3f) * e * 1.6f; } break; }
        case D_TOM: DRUM { STEP(ph, (98.f + 85.f * e) * tu); e *= d1; e2 *= d2; o[i] = sat(snu(ph) * 1.4f) * e2; } break;
        case D_CRASH: DRUM { svr(&f, &c, metal(x->mp, mk) * .7f + noise() * .6f, &lo, &bp, &hp); e *= d1; e2 *= d2; o[i] = hp * (e * .8f + e2 * .5f); } break;
        case D_CLAVE: { u32 i1 = turns(2450.f * tu * ISR), i2 = turns(3710.f * tu * ISR); DRUM { ph += i1; ph2 += i2; e *= d1; e2 *= d2; o[i] = snu(ph) * e * 1.1f + snu(ph2) * e2 * .5f; } break; }
        case D_GUIRO: { float ie = 1.f / end; DRUM { float w; STEP(ph, 92.f + t * 420.f); w = 1.f - (float)(ph >> 1) * (1.f / 2147483648.f); svr(&f, &c, noise() * w * w, &lo, &bp, &hp); w = t * ie; o[i] = bp * (w < .2f ? w * 5.f : (1.f - w) * 1.25f) * 3.4f; t += ISR; } break; }      /* a stick along the ridges */
        case D_TIMBALE: { u32 i2 = turns(467.f * tu * ISR); DRUM { STEP(ph, (292.f + 38.f * e2) * tu); ph2 += i2; e *= d1; e2 *= d2; NOISE; o[i] = sat(snu(ph) * e * 1.3f + snu(ph2) * e2 * .8f) + bp * e2 * .9f; } break; }
        /* two sines multiplied ring like struck steel; the squares behind a hat give the edge */
        case D_TANK: { u32 i1 = turns(437.f * tu * ISR), i2 = turns(1213.f * tu * ISR); DRUM { ph += i1; ph2 += i2; e *= d1; e2 *= d2; svr(&f, &c, metal(x->mp, mk) * .8f + noise() * e2, &lo, &bp, &hp); o[i] = (snu(ph) * snu(ph2) * .55f + bp * 1.1f) * e * 1.9f + bp * e2; } break; }
        case D_PIPE: { u32 i1 = turns(171.f * tu * ISR), i2 = turns(689.f * tu * ISR); DRUM { ph += i1; ph2 += i2; e *= d1; e2 *= d2; svr(&f, &c, metal(x->mp, mk) + noise() * e2 * 1.4f, &lo, &bp, &hp); o[i] = (snu(ph) * snu(ph2) * .6f + bp * 1.1f) * e * 1.9f + bp * e2; } break; }
        case D_ANVIL: { u32 i1 = turns(2130.f * tu * ISR); DRUM { ph += i1; e *= d1; e2 *= d2; svr(&f, &c, metal(x->mp, mk) + noise() * e2, &lo, &bp, &hp); o[i] = (bp * 1.5f + snu(ph) * .18f) * e * 2.6f; } break; }
        case D_CLANG: { u32 i1 = turns(92.f * tu * ISR); DRUM { ph += i1; e *= d1; e2 *= d2; svr(&f, &c, metal(x->mp, mk) * 1.4f + noise() * (.25f + e2 * 2.f), &lo, &bp, &hp); o[i] = sat(bp * e * 2.2f) * .9f + snu(ph) * e2 * .6f; } break; }
        case D_STATIC: DRUM { svr(&f, &c, metal(x->mp, mk) * 1.2f + noise() * .4f, &lo, &bp, &hp); e *= d1; o[i] = hp * e * 2.6f; } break;
        case D_SOFTHAT: case D_SOFTOPEN: { float z = f2.a, k = md == D_SOFTHAT ? 1.5f : .85f; DRUM { NOISE; z += (bp - z) * .5f; e *= d1; o[i] = z * e * k; } f2.a = z; break; }      /* only the middle of the noise: no edge at the top, no ring */
        case D_SOFTRIDE: DRUM { NOISE; e *= d1; e2 *= d2; o[i] = bp * (e * .4f + e2 * .6f); } break;
        case D_BLOCK: case D_LOBLOCK: { float w = md == D_BLOCK ? 905.f : 548.f; u32 i1 = turns(w * tu * ISR), i2 = turns(w * 2.42f * tu * ISR); DRUM { ph += i1; ph2 += i2; e *= d1; e2 *= d2; o[i] = (snu(ph) * e + snu(ph2) * e2 * .5f + noise() * e2 * .12f) * .75f; } break; }      /* wood: two partials, gone at once */
        case D_TICK: DRUM { NOISE; e *= d1; o[i] = bp * e * 2.4f; } break;
        case D_GHOST: DRUM { STEP(ph, (186.f + 60.f * e) * tu); e *= d1; e2 *= d2; NOISE; o[i] = snu(ph) * e * .22f + (hp * .5f + bp * .4f) * e2 * .56f; } break;      /* a snare barely touched */
        case D_BONGO: DRUM { STEP(ph, (452.f + 130.f * e) * tu); e *= d1; e2 *= d2; o[i] = snu(ph) * e2 + noise() * e * .5f; } break;
        default: DRUM { NOISE; e *= d1; e2 *= d2; o[i] = bp * (e * 1.8f + e2 * .4f) * 1.6f; } break;
        }
        if (KO[d] != 0) { float k = KO[d], z = x->lp; if (k < 0) DRUM { z += (o[i] - z) * .1f; o[i] += (o[i] - z) * k - z * k * .35f; } else DRUM { z += (o[i] - z) * .1f; o[i] += (o[i] - z) * k * .5f - z * k * .92f; } x->lp = z; }
        g = x->v * DLEV[d] * KL[d]; sv = g * (DREV[d] * room + (d > D_KICK2 ? all : 0)); pl = g * (1.f - clampf(DPAN[d], 0, 1)); pr = g * (1.f + clampf(DPAN[d], -1, 0));
        if (DPAN[d] == 0 && sv == 0) for (i = 0; i < n; i++) { float a = o[i] * g; l[i] += a; r[i] += a; }
        else for (i = 0; i < n; i++) { float a = o[i]; l[i] += a * pl; r[i] += a * pr; rv[i] += a * sv; }
        calm(&f); calm(&f2); x->f = f; x->g = f2; x->ph = ph; x->ph2 = ph2; x->e = e; x->e2 = e2; x->t += (float)n * ISR;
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

#ifdef HP_FM1                                    /* the FM-1 lets go of a tail at -54 dB instead of -74, has fewer voices, and stacks at most four saws */
#define NV 20
#define V_END 2e-3f
#define NSAW 4
#else
#define NV 30
#define V_END 2e-4f
#define NSAW 7
#endif
typedef struct {
    u8 on, layer, rel, fx, atk; i32 tag, gate; u32 age; const patch_t *p;
    float f, tf, env, fe, ie, vel, t; u32 ph[NSAW < 4 ? 4 : NSAW < 6 ? 6 : NSAW], ph2, seed; svf_t z, zr, v1, v2, v3; float trim, tone, rk;      /* rk: a release of its own, seconds; 0: the sound's */
    i32 hold, min;                               /* samples left at the top, and before the note may end */
} voice_t;
static voice_t vo[NV]; static u32 vage;
static float wander[5];                             /* the filter of each layer's 303s, slowly opening and closing */
static float note_tone, wob_hz = 4.f;               /* brightness of the note about to start (octaves); how fast edited sounds wobble */
static float lay_cut[5], lay_amp[5] = {1.f, 1.f, 1.f, 1.f, 1.f}, acid_open;     /* the moves reach in here: a layer's brightness (octaves) and level, and every 303's filter */
#include "wt.h"                                     /* moving wavetables: 4 tables of 8 shapes */
static inline float wt(const short *a, const short *b, float m, u32 p)
{
    u32 i = p >> 24, k = (i + 1u) & 255u; float f = (float)(i32)(p >> 4 & 0xFFFFFu) * (1.f / 1048576.f), x = (float)a[i] + (float)(a[k] - a[i]) * f, y = (float)b[i] + (float)(b[k] - b[i]) * f; return (x + (y - x) * m) * WTQ;
}
static float trim_of(const patch_t *p)
{
    return p->trim > 0 ? p->trim : p >= PATCH4 && p < PATCH4 + 4 ? TRIM4[p - PATCH4] : p >= &PATCH3[0][0] && p < &PATCH3[0][0] + 16 ? TRIM3[p - &PATCH3[0][0]] : p >= PATCH2 && p < PATCH2 + sizeof PATCH2 / sizeof *PATCH2 ? TRIM2[p - PATCH2] : p >= &PATCH[0][0][0] && p < &PATCH[0][0][0] + NC * 16 ? (&TRIM[0][0][0])[p - &PATCH[0][0][0]] : 1.f;
}
static float note_r;
static voice_t *note_on(int layer, const patch_t *p, float midi, float vel, int gate, int tag, int fx)
{
    int i, b = 0; u32 best = 0xFFFFFFFFu; voice_t *v;
    for (i = 0; i < NV; i++) {
        u32 s = !vo[i].on ? 0 : vo[i].rel ? 0x20000000u + (V_END > 1e-3f ? (u32)(i32)(vo[i].env * 1e6f) : vo[i].age & 0xFFFFFFFu) : 0x40000000u + (vo[i].age & 0xFFFFFFFu);
        if (s < best) { best = s; b = i; }
    }
    v = &vo[b]; memset(v, 0, sizeof *v);
    v->on = 1; v->layer = (u8)layer; v->p = p; v->f = v->tf = hz(midi); v->vel = vel; v->gate = gate; v->tag = tag; v->age = ++vage;
    v->fe = v->ie = 1.f; v->atk = 1; v->fx = (u8)fx; v->seed = vage * 2654435761u + 1u;
    for (i = 0; i < (int)(sizeof v->ph / sizeof *v->ph); i++) { v->ph[i] = p->type == T_SAW ? turns((noise() + 1.f) * .499f) : 0; }
    v->tone = note_tone; v->trim = trim_of(p) * hitg; v->rk = note_r;
    if (p->full > .9f) v->min = (i32)((p->a + p->hold) * SR) + 32;
    return v;
}
static void note_off(int tag) { int i; for (i = 0; i < NV; i++) if (vo[i].on && vo[i].tag == tag) vo[i].rel = 1; }
static void layer_off(int layer) { int i; for (i = 0; i < NV; i++) if (vo[i].on && vo[i].layer == layer) { vo[i].rel = 1; vo[i].min = 0; } }
static void all_off(void) { int i; for (i = 0; i < NV; i++) { vo[i].rel = 1; vo[i].min = 0; vo[i].atk = 0; } }

#define VB 16                                              /* controls move every 16 samples */
#define EACH for (j = 0; j < m; j++)
#define HZ_(f_) ph += (u32)(i32)((f_) * sp) << 4
static void fx_render(voice_t *v, float *a, u32 m, u32 inc, float dts)     /* the sound effects; t runs by dts a sample, which an edited length slows */
{
    svc_t f1; svf_t z1 = v->v1; u32 ph = v->ph[0], pb = v->ph[1], pc = v->ph[2], seed = v->seed, i1, i2, j; float t = v->t, e1, k1, q, x, r1, lo, bp, hp; const float sp = ISR * 268435456.f;
#define FALL(q_, x_, rate) q_ = ex2(-t * (rate)); x_ = ex2(-(rate) * dts)
#define INC(id, r_, hz_) id = turns((hz_) * ISR); r_ = 1.f / ((hz_) * ISR * 4294967296.f)
    switch (v->fx) {
    case X_ZAP: FALL(e1, k1, 26.f); FALL(q, x, 11.f); EACH { HZ_(180.f + 3800.f * e1); a[j] = snu(ph) * q; e1 *= k1; q *= x; } break;
    case X_RISER: svc(&f1, 300.f * ex2(5.f * t * .5f), 1.4f); q = clampf(t * .5f, 0, 1) * 1.3f; EACH { svr(&z1, &f1, noise1(&seed), &lo, &bp, &hp); a[j] = bp * q; } break;
    case X_REV: svc(&f1, 3000.f, 1.4f); q = clampf(t * 2.1f, 0, 1); q *= q * 1.1f; EACH { svr(&z1, &f1, noise1(&seed), &lo, &bp, &hp); a[j] = (bp + hp * .4f) * q; } break;
    case X_CRASH: EACH a[j] = 0; break;
    case X_FUZZ: INC(i1, r1, 110.f * ex2(t * 1.5f)); i2 = i1 + turns(1.1f * ex2(t * 1.5f) * ISR); q = clampf(t * .5f, 0, 1) * .5f; EACH { ph += i1; pb += i2; a[j] = sat((sawu(ph, i1, r1) + sawu(pb, i2, r1 * .9901f)) * 2.5f) * q; } break;
    case X_RUMBLE: FALL(e1, k1, 30.f); FALL(q, x, 9.f); q *= 1.6f; EACH { float u = (t + (float)j * dts) * 40.f; HZ_(43.f + 10.f * e1); a[j] = sat((snu(ph) + noise1(&seed) * .1f) * 3.f) * (u < 1.f ? u : 1.f) * q; e1 *= k1; q *= x; } break;
    case X_SWOOP: { u32 i3; float w = 330.f * ex2(t < .5f ? t * 4.f : 2.f); INC(i1, r1, w); i2 = turns(w * 1.012f * ISR); i3 = turns(w * .99f * ISR); q = .2f * clampf(t * 5.f, 0, 1) * (t > .5f ? ex2((.5f - t) * 9.f) : 1.f);
        EACH { ph += i1; pb += i2; pc += i3; a[j] = (sawu(ph, i1, r1) + sawu(pb, i2, r1 * .98814f) + sawu(pc, i3, r1 * 1.0101f)) * q; } break; }
    case X_LASER: FALL(e1, k1, 13.f); FALL(q, x, 7.f); q *= .8f; EACH { HZ_(90.f + 5200.f * e1); a[j] = sat(snu(ph) * 2.f) * q; e1 *= k1; q *= x; } break;
    case X_LOTOM: FALL(e1, k1, 26.f); FALL(q, x, 11.f); q *= 1.2f; EACH { HZ_(86.f + 95.f * e1); a[j] = sat(snu(ph) * 1.5f) * q; e1 *= k1; q *= x; } break;      /* a low tom, for the echo to carry off */
    case X_METAL: i1 = turns(317.f * ISR); i2 = turns(523.7f * ISR); FALL(q, x, 5.f); FALL(e1, k1, 60.f); EACH { ph += i1; pb += i2; a[j] = snu(ph + turns(.6f * q * snu(pb))) * q + noise1(&seed) * e1 * .4f; e1 *= k1; q *= x; } break;
    case X_TAPE: { float w = 220.f * (1.f + .12f * sn(wrap(t * 3.1f)) + .05f * sn(wrap(t * 7.3f))) * ex2(-t * .8f); INC(i1, r1, w); FALL(q, x, 3.f); q *= .4f; EACH { ph += i1; a[j] = (sawu(ph, i1, r1) + snu(ph)) * q; q *= x; } break; }
    case X_BURST: svc(&f1, 260.f * ex2(4.f * (t < .2f ? t * 5.f : 1.f - (t - .2f) * 4.f)), 11.f); INC(i1, r1, v->f < 200.f ? v->f : 98.f); FALL(q, x, 5.f); q *= .8f; EACH { ph += i1; svr(&z1, &f1, sawu(ph, i1, r1), &lo, &bp, &hp); a[j] = sat(lo * 1.6f) * q; q *= x; } break;
    case X_HISS: FALL(q, x, 4.f); q *= .35f * clampf(t * 3.f, 0, 1); EACH { a[j] = noise1(&seed) * q; q *= x; } break;
    case X_BLIP: FALL(q, x, 34.f); EACH { ph += inc; a[j] = snu(ph) * q; q *= x; } break;
    case X_DROP: FALL(e1, k1, 5.f); FALL(q, x, 2.4f); q *= 1.4f; EACH { HZ_(42.f + 190.f * e1); a[j] = sat(snu(ph) * 2.f) * q; e1 *= k1; q *= x; } break;
    case X_RIMECHO: i1 = turns(1300.f * ISR); FALL(q, x, 90.f); q *= 1.2f; EACH { ph += i1; a[j] = (snu(ph) + noise1(&seed) * .4f) * q; q *= x; } break;
    default: FALL(q, x, 13.f); i1 = turns((900.f + 700.f * sn(wrap(t * 17.f))) * ISR); EACH { ph += i1; a[j] = snu(ph) * q; q *= x; } break;
    }
    v->ph[0] = ph; v->ph[1] = pb; v->ph[2] = pc; v->v1 = z1; v->seed = seed;
}
static void voice_render(voice_t *v, float *l, float *r, float *dl, float *rv, u32 n, float lev, float ech, float wet, float all)
{
    const patch_t *p = v->p; const int ty = p->type; u32 i, j; int k;
    float ka = ISR / p->a, kd = decay(p->d), kr = decay(v->rk > 0 ? v->rk : p->r), kf = decay(ty == T_303 && v->vel > .9f ? p->fdec * .65f : p->fdec), ki = decay(ty == T_FM ? p->h[2] : .1f), post = p->h[1];
    float g = p->level * lev * v->vel * v->trim * lay_amp[v->layer], w = p->width, dt = v->f * ISR, sdl = (ech < 0 ? -ech : p->dly * ech) * .5f, srv = (wet < 0 ? -wet : p->rev * wet + (v->layer == 1 ? 0 : all)) * .5f, drv = p->drive * .8f, kf16 = kf * kf, dts = p->slow > 0 ? ISR / p->slow : ISR, a[VB], b[VB], en[VB];
    int two = w > 0 && (ty == T_SAW || ty == T_FM || ty == T_WT), hot = v->vel > .9f;      /* the others make the same on both sides */
    static const u8 HN[6] = {1, 2, 3, 4, 6, 8};
    kf16 *= kf16; kf16 *= kf16; kf16 *= kf16;
    if (V_END > 1e-3f && v->rel && v->env < .02f) kr *= kr;      /* and it gets there sooner */
    for (i = 0; i < n; i += VB) {
        u32 m = n - i < VB ? n - i : VB, inc; svc_t c; float vb = 1.f, fc, x, lo, bp, hp, t = v->t, oc = lay_cut[v->layer] + v->tone;
        if (v->tf != v->f) { v->f += (v->tf - v->f) * (ty == T_303 ? .011f : .02f); if (v->f - v->tf < .01f && v->tf - v->f < .01f) v->f = v->tf; dt = v->f * ISR; }
        if (p->wob > 0) oc += p->wob * sn(wrap(t * wob_hz + .75f));
        if (ty == T_303) oc += acid_open + wander[v->layer] * p->h[2] + (hot ? 1.2f : 0.f); else if (ty == T_ACID) oc += acid_open + (hot ? .7f : 0.f);
        fc = p->cut * ex2(oc + p->fenv * v->fe * (.6f + .4f * v->vel) + p->ktrk * (v->f > 0 ? (v->f - 220.f) * .0022f : 0)); if (fc > 17000.f) fc = 17000.f;
        svc(&c, fc, IS303(ty) ? p->q * (hot ? 1.25f : ty == T_303 ? .95f : .8f) : p->q);
        if (p->vib > 0) vb = ex2(p->vib * (1.f / 1200.f) * sn(wrap(t * 5.4f)) * clampf(t * 4.f, 0, 1));
        inc = turns(dt * vb);
        switch (ty) {
        case T_HARM: { int first = 1; u32 seed = v->seed;
            for (k = 0; k < 6; k++) if (p->h[k] > 0 && v->f * (float)HN[k] < 15000.f) { u32 ph = v->ph[k], ik = inc * HN[k]; float h = p->h[k];
                if (first) EACH { ph += ik; a[j] = h * snu(ph); } else EACH { ph += ik; a[j] += h * snu(ph); }
                first = 0; v->ph[k] = ph; }
            if (first) EACH a[j] = 0;
            if (t < .004f) EACH a[j] += noise1(&seed) * .25f; v->seed = seed; break; }
        case T_FM: { u32 p0 = v->ph[0], p1 = v->ph[1], p2 = v->ph[2], p3 = v->ph[3], i1 = turns(dt * p->h[0]), i2 = turns(dt * p->h[3]), i3 = turns(dt * vb * 1.0035f); float ie = v->ie, k1 = p->h[1] * (.55f + .45f * v->vel) * .5f, k2 = p->h[4] * .3f, kj = v->min > 0 ? 1.f : ki;
            EACH { u32 mo, mx; p0 += inc; p1 += i1; p2 += i2; mo = turns(k1 * ie * snu(p1)); mx = turns(k2 * ie * ie * snu(p2)); a[j] = snu(p0 + mo + mx); if (two) { p3 += i3; b[j] = snu(p3 + mo - mx); } ie *= kj; }
            v->ph[0] = p0; v->ph[1] = p1; v->ph[2] = p2; v->ph[3] = p3; v->ie = ie; break; }
        case T_SAW: { static const float MORE[8] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.118f, 1.2247f, 1.3229f};      /* four saws as loud as five, six or seven */
            int nc = (int)p->h[0], ns = nc > NSAW ? NSAW : nc; float gn = nc > 1 ? 1.f / (.6f + .4f * (float)nc) : 1.f, sq = p->h[3]; if (nc > ns) gn *= MORE[nc & 7];
            EACH a[j] = b[j] = 0;
            for (k = 0; k < ns; k++) { float dd = ns > 1 ? ((float)k / (float)(ns - 1) - .5f) : 0, fd = dt * (1.f + dd * p->h[1] * .00116f), ga = gn * (1.f + dd * 1.4f), gb = gn * (1.f - dd * 1.4f), rd = 1.f / (fd * 4294967296.f); u32 ph = v->ph[k], id = turns(fd);
                if (sq > 0) EACH { ph += id; x = sawu(ph, id, rd) - sq * sawu(ph + 0x80000000u, id, rd); a[j] += x * ga; b[j] += x * gb; }
                else if (two) EACH { ph += id; x = sawu(ph, id, rd); a[j] += x * ga; b[j] += x * gb; }
                else EACH { ph += id; a[j] += sawu(ph, id, rd) * ga; }
                v->ph[k] = ph; }
            if (p->h[2] > 0) { u32 ph = v->ph2, id = turns(dt); float h = p->h[2]; EACH { ph += id; x = h * snu(ph); a[j] += x; b[j] += x; } v->ph2 = ph; } break; }
        case T_VOX: { svc_t f1, f2, f3; svf_t z1 = v->v1, z2 = v->v2, z3 = v->v3; u32 p0 = v->ph[0], p1 = v->ph[1], i0 = turns(dt * vb * (1.f - .06f * (t < .06f ? 1.f - t * 16.f : 0))), i1 = turns(dt * vb * 1.006f), seed = v->seed; float r0 = 1.f / (dt * 4294967296.f), mo = clampf(t * 5.f, 0, 1);
            svc(&f1, p->h[0] * (1.f - .12f * mo), 7.f); svc(&f2, p->h[1], 9.f); svc(&f3, p->h[2], 8.f);
            EACH { float s, o; p0 += i0; p1 += i1; s = sawu(p0, i0, r0) + .6f * sawu(p1, i1, r0) + noise1(&seed) * .12f;
                svr(&z1, &f1, s, &lo, &bp, &hp); o = bp * 1.2f; svr(&z2, &f2, s, &lo, &bp, &hp); o += bp * .8f; svr(&z3, &f3, s, &lo, &bp, &hp); a[j] = o + bp * .4f; }
            calm(&z1); calm(&z2); calm(&z3); v->v1 = z1; v->v2 = z2; v->v3 = z3; v->ph[0] = p0; v->ph[1] = p1; v->seed = seed; break; }
        case T_ACID: case T_303: { svc_t f1; svf_t z1 = v->v1; u32 ph = v->ph[0], id = turns(dt); float rd = 1.f / (dt * 4294967296.f), sq = p->h[0]; svc(&f1, fc * 1.3f, .6f);
            if (sq > 0) EACH { ph += id; x = sawu(ph, id, rd) - sq * sawu(ph + 0x80000000u, id, rd); svr(&z1, &f1, x, &a[j], &bp, &hp); } else EACH { ph += id; svr(&z1, &f1, sawu(ph, id, rd), &a[j], &bp, &hp); }
            calm(&z1); v->v1 = z1; v->ph[0] = ph; break; }
        case T_WT: { float wd = 1.f + p->h[5] * .00058f, wm = clampf(p->h[1] + p->h[2] * v->fe + p->h[3] * (.5f + .5f * sn(wrap(t * p->h[4] + .75f))), 0, .999f) * 7.f; int wi = (int)wm; const short *wa = WT[(int)p->h[0] * 8 + wi], *wb = wa + 256; u32 p0 = v->ph[0], p1 = v->ph[1], i0 = turns(dt * vb * wd), i1 = turns(dt * vb * (2.f - wd)); wm -= (float)wi;
            if (two) EACH { p0 += i0; p1 += i1; a[j] = wt(wa, wb, wm, p0); b[j] = wt(wa, wb, wm, p1); } else EACH { p0 += i0; p1 += i1; a[j] = (wt(wa, wb, wm, p0) + wt(wa, wb, wm, p1)) * .7f; }
            v->ph[0] = p0; v->ph[1] = p1; break; }
        case T_PULSE: { u32 ph = v->ph[0], pw = turns(p->h[0]); float rd = 1.f / (dt * vb * 4294967296.f); EACH { ph += inc; a[j] = sawu(ph, inc, rd) - sawu(ph + pw, inc, rd); } v->ph[0] = ph; break; }
        default: fx_render(v, a, m, inc, dts);
        }
        if (v->rel && v->min <= 0 && (p->full > 0 || v->rk > 0 || (v->tag >= 0 && t > 4.f))) v->atk = 0;      /* let go on the way up: down from there. A key tapped on a slow factory sound as well in the end, or it never stops; loops made before keep their drone */
        { float e = v->env;
            if (v->atk || v->hold > 0 || v->min > 0) {
                EACH { if (v->atk) { e += ka; if (e >= 1.f) { e = 1.f; v->atk = 0; v->hold = (i32)(p->hold * SR); } } else if (v->hold > 0) v->hold--; else if (!v->rel || v->min > 0) e = p->s + (e - p->s) * kd;
                    if (v->min > 0) v->min--; else { if (v->rel) e *= kr; v->fe *= kf; }      /* the filter waits at its brightest too */
                    en[j] = e * g; }
            } else {
                if (v->rel) EACH { e *= kr; en[j] = e * g; } else { float q = e - p->s, sg = p->s * g; EACH { q *= kd; en[j] = sg + q * g; } e = p->s + q; }
                if (m == VB) v->fe *= kf16; else EACH v->fe *= kf;
            }
            v->env = e; }
        if (v->gate > 0 && (v->gate -= (i32)m) <= 0) { v->gate = 0; v->rel = 1; }
        { svf_t z = v->z; float *L = l + i, *R = r + i, *D = dl + i, *V = rv + i;
            if (two) { svf_t y = v->zr; float wa = 1.f + w * .5f, wb = -w * .5f, lo2;
                EACH { float e = en[j], pq; svr(&z, &c, sat(a[j] * drv), &lo, &bp, &hp); svr(&y, &c, sat(b[j] * drv), &lo2, &bp, &hp);
                    lo *= e; lo2 *= e; L[j] += lo * wa + lo2 * wb; R[j] += lo2 * wa + lo * wb; pq = lo + lo2; D[j] += pq * sdl; V[j] += pq * srv; }
                calm(&y); v->zr = y; }
            else if (ty == T_303 && w <= 0) EACH { svr(&z, &c, sat(a[j] * drv), &lo, &bp, &hp); lo = sat(lo * post) * en[j]; L[j] += lo; R[j] += lo; lo *= 2.f; D[j] += lo * sdl; V[j] += lo * srv; }      /* the scream: resonance into overdrive */
            else EACH { svr(&z, &c, sat(a[j] * drv), &lo, &bp, &hp); lo *= en[j]; L[j] += lo; R[j] += lo; lo *= 2.f; D[j] += lo * sdl; V[j] += lo * srv; }
            calm(&z); v->z = z; }
        if (v->hold <= 0) v->t = t + (float)m * dts;
    }
    if ((v->env < 2e-4f && !v->atk) || (v->rel && !v->atk && v->env < V_END) || (ty == T_FX && v->t > 2.2f)) v->on = 0;
}

/* ---------------------------------------------------------------- echo and reverb, both at half the rate in whole numbers:
 * the echo is filtered to 3.6 kHz and the reverb is dark anyway, and the FM-1 has 460 KB of memory for everything */
#ifndef POOL
#define POOL
#endif
#define DLN 16640                                          /* three steps at 60 BPM, 0.75 s */
static short DL[2][DLN] POOL; static u32 dw; static svf_t dz[2], dzh[2];
static float dl_time = 8000.f, fx_e, fx_l0, fx_r0, fx_l1, fx_r1; static u8 fx_odd;
static inline i32 s16(float x) { i32 v = (i32)x; return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }
static inline float dl_read(const short *b, u32 k, float f) { u32 k1 = k + 1 >= DLN ? 0 : k + 1; return ((float)b[k] * (1.f - f) + (float)b[k1] * f) * (1.f / 30000.f); }
static void echo(const float *in, float *l, float *r, u32 n, float target, float fb)
{
    svc_t c, h; u32 i; int k; svc(&c, 7200.f, .7f); svc(&h, 520.f, .7f);        /* (twice the pitch: half the rate) */
    target *= .5f; if (target > DLN - 4) target = DLN - 4;
    for (i = 0; i < n; i++) {
        if (!fx_odd) { fx_e = in[i]; fx_odd = 1; l[i] += (fx_l0 + fx_l1) * .5f; r[i] += (fx_r0 + fx_r1) * .5f; continue; }
        fx_odd = 0; l[i] += fx_l1; r[i] += fx_r1;
        { float x = (fx_e + in[i]) * .5f, a, b, lo, bp, hp, p, f; u32 q;
            dl_time += (target - dl_time) * .0008f; p = (float)dw - dl_time; if (p < 0) p += DLN; q = (u32)p; f = p - (float)q; if (q >= DLN) q = DLN - 1;
            a = dl_read(DL[0], q, f); b = dl_read(DL[1], q, f);
            svr(&dz[0], &c, a, &a, &bp, &hp); svr(&dzh[0], &h, a, &lo, &bp, &a); svr(&dz[1], &c, b, &b, &bp, &hp); svr(&dzh[1], &h, b, &lo, &bp, &b);
            DL[0][dw] = (short)s16(sat(x + b * fb) * 30000.f); DL[1][dw] = (short)s16(sat(a * fb) * 30000.f); if (++dw >= DLN) dw = 0;
            fx_l0 = fx_l1; fx_r0 = fx_r1; fx_l1 = a; fx_r1 = b; }
    }
    for (k = 0; k < 2; k++) { calm(&dz[k]); calm(&dzh[k]); }
}
/* The reverb: a big smooth hall, after a DJ mixer's: size sets how long it rings, and the kick and bass stay out of it. Four
 * short all-passes blur the sound, then eight long lines feed each other, each only as long as it needs: 27 KB */
static const u16 RL_[8] = {1009, 1171, 1291, 1433, 1601, 1759, 1907, 2081}, RA_[4] = {113, 163, 241, 397};
static float rev_secs(int pct) { return .45f * ex2((float)pct * .0455f); }      /* 10%: .6 s, 50%: 2.2 s, 100%: 10.5 s */
#define R16Q 16384.f
static const u16 R16O[9] = {0, 1030, 2222, 3534, 4988, 6610, 8390, 10318, 12420}, R16A[5] = {0, 113, 276, 517, 914};
static short R16V[12420] POOL, R16P[914] POOL; static float lp16[8], g16[8], in16, gin16, a16, b16, c16, d16, h16a, h16b, lf16, len16 = 2.6f; static u16 w16[8], wa16[4]; static u8 odd16;
static void room(const float *in, float *l, float *r, u32 n, int pct)
{
    u32 i; int k; float half = SR * .5f, hc = 1.f - ex2(-9.0647f * 230.f / half), dc_ = 1.f - ex2(-9.0647f * (3600.f + 22.f * (float)pct) / half), gi, mod[4], ms[4];
    len16 += (rev_secs(pct) - len16) * .02f; for (k = 0; k < 8; k++) g16[k] = ex2(-9.9658f * (float)RL_[k] / (len16 * half)) * .353553f; gin16 = .42f * ex2(-.33f * ((float)pct - 50.f) * .02f); gi = gin16 * .5f * R16Q;
    { float st = .37f / half * (float)(n / 2), e = wrap(lf16 + st); for (k = 0; k < 4; k++) { mod[k] = 9.f + 8.f * sn(wrap(lf16 + (float)k * .25f)); ms[k] = (9.f + 8.f * sn(wrap(e + (float)k * .25f)) - mod[k]) / (float)(n / 2); } lf16 = e; }      /* the drift: one straight line a block */
    for (i = 0; i < n; i++) {
        if (!odd16) { in16 = in[i]; l[i] += (c16 + a16) * .5f; r[i] += (d16 + b16) * .5f; odd16 = 1; continue; }
        { float x = (in16 + in[i]) * gi, y[8], a, b, o0, o1; odd16 = 0;
          h16a += (x - h16a) * hc; x -= h16a; h16b += (x - h16b) * hc; x -= h16b;
          for (k = 0; k < 4; k++) { u32 at = wa16[k]; short *p = &R16P[R16A[k] + at]; float z = (float)*p, w = x + z * .64f; *p = (short)s16(w); x = z - w * .64f; if (++at >= RA_[k]) at = 0; wa16[k] = (u16)at; }
          for (k = 0; k < 8; k++) { const short *B = &R16V[R16O[k]]; u32 sz = (u32)(R16O[k + 1] - R16O[k]), q = w16[k] + sz - RL_[k]; float v;
              if (k & 1) { if (q >= sz) q -= sz; v = (float)B[q]; }
              else { float p = mod[k >> 1], fr; u32 z = (u32)p, q1; mod[k >> 1] = p + ms[k >> 1]; fr = p - (float)z; q += z; if (q >= sz) q -= sz; q1 = q + 1; if (q1 >= sz) q1 = 0; v = (float)B[q]; v += ((float)B[q1] - v) * fr; }
              lp16[k] += (v - lp16[k]) * dc_; y[k] = lp16[k] * g16[k]; }
          { float s0 = y[0] + y[1], d0 = y[0] - y[1], s1 = y[2] + y[3], d1 = y[2] - y[3], s2 = y[4] + y[5], d2 = y[4] - y[5], s3 = y[6] + y[7], d3 = y[6] - y[7], e0, e1, e2, e3, f0, f1, f2, f3;
            o0 = s0 - s1 + s2 - s3; o1 = s0 + s1 - s2 - s3;
            e0 = s0 + s1; e2 = s0 - s1; e1 = d0 + d1; e3 = d0 - d1; f0 = s2 + s3; f2 = s2 - s3; f1 = d2 + d3; f3 = d2 - d3;
            y[0] = e0 + f0 + x; y[4] = e0 - f0 + x; y[1] = e1 + f1 - x; y[5] = e1 - f1 - x; y[2] = e2 + f2 + x; y[6] = e2 - f2 + x; y[3] = e3 + f3 - x; y[7] = e3 - f3 - x; }
          for (k = 0; k < 8; k++) { u32 at = w16[k]; R16V[R16O[k] + at] = (short)s16(y[k]); if (++at >= (u32)(R16O[k + 1] - R16O[k])) at = 0; w16[k] = (u16)at; }
          a = o0 * (1.f / (.353553f * R16Q)); b = o1 * (1.f / (.353553f * R16Q)); c16 = a16; d16 = b16; a16 = a; b16 = b; l[i] += c16; r[i] += d16; }
    }
}
