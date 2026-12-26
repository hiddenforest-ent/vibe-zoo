/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Vibe Zoo on the FM-1: the panel, the lights, the screen and the saving around the engine (hp.c). Part of fm1-base's single
 * compile, after the platform.
 *
 * Buttons, keys and knobs are read in the main loop and played by the sound: they go through a queue that app_render
 * empties, so the engine never meets itself half way through something. */
#include "engine.h"
#include "art.h"
#include "scene.h"
#include "voice.h"
#ifdef LOGO_FIRST
#include "logo.h"
#endif

/* ---------------------------------------------------------------- the engine's needs */
uint32_t hpx_lock(void) { return plat_lock(); }
void hpx_unlock(uint32_t f) { plat_unlock(f); }
int hpx_save(int o, const void *p, uint32_t n) { return plat_store_save(OBJ_LOOP + (uint32_t)o, p, n); }
int hpx_load(int o, void *p, uint32_t max) { return plat_store_load(OBJ_LOOP + (uint32_t)o, p, max); }
int hpx_par(void (*fn)(uint32_t), uint32_t a) { return plat_cpu2_run(fn, a); }
int hpx_join(void) { return plat_cpu2_wait(); }

/* ---------------------------------------------------------------- from the panel to the sound */
enum { Q_BTN, Q_KEY, Q_MOVE, Q_TURN };
typedef struct { uint8_t what, a; int8_t b, c; } qev_t;
#define QN 64u
static qev_t q[QN];
static volatile uint32_t q_in, q_out;
static int q_put(int what, int a, int b, int c)
{
    if (q_in - q_out >= QN) return 0;
    q[q_in % QN] = (qev_t){(uint8_t)what, (uint8_t)a, (int8_t)b, (int8_t)c};
    plat_cpu2_sync(); q_in++; return 1;
}
/* the animal that is picked says its name, a moment after the last click, so a spin only says the last one. The music makes room */
static struct { uint8_t who, on; uint32_t wait, at, end, ph; int32_t a, b; float room; } talk = {.room = 1.0f};
static int32_t vo_next(void) { if (talk.at >= talk.end) { talk.on = 0; return 0; } return VOICE_OUT[VOICE[talk.at++]]; }      /* one more sample, 16 thousand to the second */
static void vo_mix(int32_t *lr, uint32_t n, float vol)
{
    uint32_t i; int f = hp_called(); if (f) { talk.who = (uint8_t)f; talk.wait = 44100u * 15u / 100u; }
    if (talk.wait) { if (talk.wait > n) talk.wait -= n; else { talk.wait = 0; f = talk.who - 1; talk.at = VOICE_AT[f]; talk.end = VOICE_AT[f + 1]; talk.ph = 0; talk.a = talk.b = 0; talk.on = 1; } }
    if (!talk.on && talk.room > .999f) return;
    for (i = 0; i < n; i++) {
        float s = 0; talk.room += ((talk.on ? .3f : 1.0f) - talk.room) * (talk.on ? .004f : .0004f);
        if (talk.on) { s = ((float)talk.a + (float)(talk.b - talk.a) * (float)(int32_t)talk.ph * (1.0f / 44100.0f)) * (1.1f / 32768.0f) * vol; talk.ph += 16000u; if (talk.ph >= 44100u) { talk.ph -= 44100u; talk.a = talk.b; talk.b = vo_next(); } }
        lr[2u * i] = clamp((int32_t)((float)lr[2u * i] * talk.room + s * 8000000.0f), -8388607, 8388607); lr[2u * i + 1u] = clamp((int32_t)((float)lr[2u * i + 1u] * talk.room + s * 8000000.0f), -8388607, 8388607);
    }
}
static uint8_t quiet;                                     /* app_panic: nothing more is played */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, at = 0; const float *l = hp_left(), *r = hp_right();
    if (quiet) { for (i = 0; i < 2u * n; i++) lr[i] = 0; return; }
    while (q_out != q_in) { qev_t e = q[q_out % QN]; q_out++;
        if (e.what == Q_BTN) hp_button(e.a, e.b); else if (e.what == Q_KEY) hp_key(e.a, e.b); else if (e.what == Q_MOVE) hp_move(e.a, e.b); else { hp_turn(e.a, e.b, e.c); if (e.a <= HPE_CHAR) break; } }      /* a new loop or animal is a millisecond's work: one at a time */
    hp_gain((float)(int32_t)master_q12 * (1.0f / 4096.0f));
    while (at < n) {
        uint32_t m = n - at > 128u ? 128u : n - at; hp_render((int)m);
        for (i = 0; i < m; i++) { lr[2u * (at + i)] = clamp((int32_t)(l[i] * 8000000.0f), -8388607, 8388607); lr[2u * (at + i) + 1u] = clamp((int32_t)(r[i] * 8000000.0f), -8388607, 8388607); }
        at += m;
    }
    vo_mix(lr, n, (float)(int32_t)master_q12 * (1.0f / 4096.0f));
}
void app_overload(void) { hp_shed(); }
void app_panic(void) { quiet = 1; }

/* ---------------------------------------------------------------- the panel
 * left to right, as printed: the buttons are the engine's in its own order; SELECT is NEW LOOP, PRESETS is CHARACTER, ALGORITHM is
 * GROOVE, KNOB 1 to 4 are ENERGY, TONE, BOUNCE, REVERB; white keys play, black keys are the moves */
/* every name here is what is printed on the FM-1, letter for letter (read off a photo of the unit). The last black key has nothing on it */
static const char *const P_BTN[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY/STOP", "REC", "OCT-", "OCT+"}, *const P_BLACK[11] = {"OP1", "OP2", "OP3", "OP4", "OP5", "OP6", "PIT", "GLO", "MONO", "POLY", ""},
    *const P_TURN[7] = {"ALGORITHM", "PRESETS", "SELECT", "KNOB1", "KNOB2", "KNOB3", "KNOB4"};      /* in the engine's order */
static char used[28]; static uint32_t used_t;              /* what was pressed or turned last, with the button held under it: "SEL + KNOB2" */
static struct { uint32_t held_t; uint32_t btn, keys; int32_t clicks; uint32_t click_t; uint32_t turns; int32_t fx; } in;      /* fx: the black key that is down, plus one */
static void use(uint32_t held, const char *what)
{
    uint32_t k; char *o = used, *e = used + sizeof used - 1; const char *h = 0, *q; used_t = plat_ms(); for (k = 0; k < NB && !h; k++) if (held >> k & 1u) h = P_BTN[k]; if (!h && in.fx && *P_BLACK[in.fx - 1] && what != P_BLACK[in.fx - 1]) h = P_BLACK[in.fx - 1];
    for (q = h ? h : ""; *q && o < e; ) *o++ = *q++; for (q = h && *what ? " + " : ""; *q && o < e; ) *o++ = *q++; for (q = what; *q && o < e; ) *o++ = *q++; *o = 0;
}
static void spun(void)                                     /* what ALGORITHM was turned, now */
{
    if (in.clicks) use(in.btn, P_TURN[HPE_NEW]); if (in.clicks >= 3) q_put(Q_TURN, HPE_NEW, 1, 1); else if (in.clicks < 0) q_put(Q_TURN, HPE_NEW, -1, 0); else while (in.clicks-- > 0) q_put(Q_TURN, HPE_NEW, 1, 0);
    in.clicks = 0;
}
enum { EP_STEPS, EP_SOUND, EP_SHAPE, EP_CHORDS, EP_KIT, EP_ENV };      /* the edit pages, in the engine's order */
/* KNOB2 with an instrument held is two settings: a click by itself, or two, is the delay's time, a spin is how much
 * delay, both ways. Three clicks without a break of DLY_GAP make a spin. It lasts until the knob has rested for DLY_REST, so its last
 * slow clicks still count, and a time that its slow first clicks had moved goes back to what it was, and they count as part of the spin */
#define DLY_GAP 250u
#define DLY_REST 500u
static struct { uint32_t t; int32_t n, count, was, early; uint8_t spin, moved; } dly;
static void dly_time_(void) { if (!dly.count) return; if (!dly.moved) { dly.was = hp_disp()[141]; dly.moved = 1; dly.early = 0; } dly.early += dly.n; q_put(Q_TURN, HPE_K1 + 1, dly.n, 2); dly.n = dly.count = 0; }
static void dly_turn(uint32_t now, int32_t e)
{
    if (now - dly.t >= DLY_REST) dly.spin = dly.moved = 0; dly.t = now;
    if (!dly.spin) { dly.n += e; dly.count += e < 0 ? -e : e; if (dly.count < 3) return; dly.spin = 1; if (dly.moved && dly.was != hp_disp()[141]) q_put(Q_TURN, HPE_K1 + 1, dly.was - hp_disp()[141], 2); e = dly.n + (dly.moved ? dly.early : 0); dly.n = dly.count = 0; }
    q_put(Q_TURN, HPE_K1 + 1, e ? (int)clamp(e, -40, 40) : 0, e ? 0 : 2);
}
static void input(void)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons() & ((1u << NB) - 1u), keys = plat_keys(), now = plat_ms(), ch, k; int32_t e;
    ch = btn ^ in.btn; if (ch & 31u) { spun(); dly_time_(); dly.spin = dly.moved = 0; }               /* turned before the button went down or up: it belongs to how things were then */
    for (k = 0; k < NB; k++) if (ch >> k & 1u) { if (btn >> k & 1u) use(in.btn & ~(1u << k), P_BTN[k]); if (q_put(Q_BTN, (int)k, (int)(btn >> k & 1u), 0)) in.btn ^= 1u << k; }
    if (!(in.btn & 31u)) in.held_t = now;
    ch = keys ^ in.keys;
    for (k = 0; k < 16u; k++) if (ch >> WK[k] & 1u) { if (keys >> WK[k] & 1u) use(in.btn, ""); if (q_put(Q_KEY, (int)k, (int)(keys >> WK[k] & 1u), 0)) in.keys ^= 1u << WK[k]; }
    for (k = 0; k < 11u; k++) if (ch >> BK[k] & 1u) { if (keys >> BK[k] & 1u) { in.fx = 0; use(0, P_BLACK[k]); } if (q_put(Q_MOVE, (int)k, (int)(keys >> BK[k] & 1u), 0)) { in.keys ^= 1u << BK[k]; in.fx = in.keys >> BK[k] & 1u ? (int32_t)k + 1 : in.fx == (int32_t)k + 1 ? 0 : in.fx; } }
    if ((e = plat_enc(EN_SELECT)) != 0) { use(btn, P_TURN[HPE_CHAR]); q_put(Q_TURN, HPE_CHAR, e > 0 ? 1 : -1, 0); in.turns++; }
    if ((e = plat_enc(EN_PRESET)) != 0) { use(btn, P_TURN[HPE_GROOVE]); q_put(Q_TURN, HPE_GROOVE, e > 0 ? 1 : -1, 0); in.turns++; }
    for (k = 0; k < 4u; k++) if ((e = plat_enc(EN_K1 + (int)k)) != 0) { use(btn, P_TURN[HPE_K1 + k]); if (k == 1 && btn & 30u && !(hp_disp()[3] == 4 && hp_disp()[80] % 6 == EP_ENV)) dly_turn(now, e); else q_put(Q_TURN, HPE_K1 + (int)k, hp_disp()[3] == 1 ? e > 0 ? 1 : -1 : (int)clamp(e, -40, 40), 0); in.turns++; }
    /* new riffs: a moment's wait tells a slow click (a small variation) from a spin (a fresh idea). On the edit pages each click is
     * busier or simpler, at once */
    if ((e = plat_enc(EN_ALGO)) != 0) { in.turns++; if (!(btn & 31u) && hp_disp()[3] == 4) { use(btn, P_TURN[HPE_NEW]); q_put(Q_TURN, HPE_NEW, e > 0 ? 1 : -1, 0); in.clicks = 0; } else { in.clicks += e; in.click_t = now; } }
    if (in.clicks && now - in.click_t >= 130u) spun();
    if (dly.count && now - dly.t >= DLY_GAP) dly_time_();
}

/* ---------------------------------------------------------------- the screen: 240 x 240, drawn in six strips, two each time round,
 * so the buttons are never kept waiting for a whole picture */
#define SH 40
static uint16_t strip[2][240 * SH] PLAT_POOL; static uint16_t *cvs; static int32_t sy0, sy1;       /* the strip being drawn, and its rows */
static int32_t d[143]; static uint32_t pic_t, frames, fps, fps_t; static uint8_t part, sbuf;
static char note_a[24], note_b[24]; static uint32_t note_until;                                    /* the platform's messages */
#define HEX_(c) RGB((c) >> 16 & 255, (c) >> 8 & 255, (c) & 255)
#define C_INK 0x14101cu
#define C_YEL 0xffe52eu
static const uint32_t LC[5] = {0xff6b5e, 0xffb02e, 0x4fd18b, 0x54b8ff, 0xd58bff};
static const char *const LAYER[5] = {"DRUMS", "BASS", "CHORDS", "LEAD", "CANDY"}, *const LAY4[5] = {"DRUM", "BASS", "CHRD", "LEAD", "CNDY"};
#define NF 7
/* the cast, in the engine's order. back: the one plain colour behind the animal; sig: what its own move, the last black key, is called */
static const struct { const char *name, *style, *sig; uint32_t acc, back; const char *groove[8]; } CAST[NF] = {
    {"TUSK", "HOUSE", "PIANO SOLO", 0xffe52e, 0xffcfa0, {"FRONT PORCH", "LOFT PARTY", "SUNDAY ORGAN", "DEEP END", "PORCH LIGHT", "PIANO STAIRS", "ATTIC DUB", "RAISE THE ROOF"}},
    {"STRETCH", "INDIE DANCE", "HALF SPEED", 0xffe52e, 0xa9dcf5, {"BACK ROOM", "LEATHER TEE", "SIDE B", "FUZZ PEDAL", "BUS TOUR", "NEON DINER", "CHEWED TAPE", "ENCORE"}},
    {"HUMPHREY", "TECH HOUSE", "CAMEL RIDE", 0xff9a2e, 0xbfe8c4, {"POOL RULES", "BUCKET HAT", "LOW RIDER", "SNACK BAR", "TERRACE 4PM", "RUBBER DUCK", "BAD DOG", "LOST SANDAL"}},
    {"SSSVEN", "TECHNO", "HISS", 0xff4a5c, 0xc9cedb, {"CONCRETE", "RED LIGHT", "FREIGHT LIFT", "NIGHT SHIFT", "SHEET METAL", "TUNNEL", "BLACK ICE", "POWER CUT"}},
    {"SQUELCH", "ACID", "FROG HOP", 0x39f06a, 0xf8c8dc, {"WET PAINT", "LIME CORDIAL", "SLIP ROAD", "GOO LAGOON", "SUNRISE FIELD", "RUBBER ROOM", "OOZE CONTROL", "MELT"}},
    {"LEROY", "FUNK / DISCO", "SLAP SOLO", 0xffe52e, 0xcdbdf2, {"MIRROR LAKE", "ROLLER RINK", "VELVET ROPE", "GOLD LAM\x05", "TAXI HOME", "SEQUIN STORM", "MOON BOOTS", "BROKEN HEEL"}},
    {"TOCO", "LATIN TECH HOUSE", "CONGA SOLO", 0xff9a2e, 0xa6e3dc, {"MANGO STAND", "LOUD SHIRT", "ROOFTOP", "HOT PAVEMENT", "STREET PARADE", "LAST FERRY", "BEACH BUS", "CONGA LINE"}}};
static const char *const MOVE[11] = {"STUTTER", "ROLL", "TAPE STOP", "BUILD UP", "DROP!", "LOW SWEEP", "HIGH SWEEP", "ECHO", "FILL", "NO KICK", ""};
/* how an effect's timing is said, from what the engine calls it */
static const char *timing(int32_t m, int32_t v)
{
    static const char *const BEATS[7] = {"8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2 BAR", "1 BEAT", "1/2 BEAT"}, *const PART[5] = {"1 BEAT", "1/2 BEAT", "1/4 BEAT", "1/8 BEAT", "1/16 BEAT"}, *const NOTES[4] = {"1/4 NOTES", "1/8 NOTES", "1/16 NOTES", "1/32 NOTES"}, *const ECHO_[4] = {"1 BEAT", "3/4 BEAT", "1/2 BEAT", "1/4 BEAT"};
    return m == 7 ? ECHO_[clamp(v + 1, 0, 3)] : m == 1 ? NOTES[clamp(v + 1, 0, 3)] : m < 1 ? PART[clamp(v + 1, 0, 4)] : BEATS[clamp(v + (m == 2 ? 4 : m == 3 ? 1 : 2), 0, 6)];
}
static const char *const BEAT_[4] = {"1/4", "1/2", "3/4", "1"};      /* the delay's time, in beats */
static const char *move_name(int32_t m);
static const char *groove_name(int32_t f, int32_t g) { return g ? CAST[f].groove[g - 1] : "BLANK"; }
static const char *const SCALE[6] = {"minor", "major", "dorian", "phrygian", "mixolydian", "harmonic minor"};
static const uint8_t SEMI[6][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 3, 5, 7, 8, 11}};
static inline uint16_t px_of(uint32_t rgb) { return swap16(HEX_(rgb)); }
static uint32_t mix(uint32_t a, uint32_t b, uint32_t t)    /* t 0..256 of b */
{
    uint32_t rb = (a & 0xff00ffu) * (256u - t) + (b & 0xff00ffu) * t, gg = (a & 0xff00u) * (256u - t) + (b & 0xff00u) * t;
    return (rb >> 8 & 0xff00ffu) | (gg >> 8 & 0xff00u);
}
static int32_t isin(uint32_t a) { return ART_SIN[a & 255u]; }      /* 256 to the turn, -127..127 */
static void rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgb)
{
    uint16_t c = px_of(rgb); int32_t x1 = x + w, y1 = y + h, i; if (x < 0) x = 0; if (x1 > 240) x1 = 240; if (y < sy0) y = sy0; if (y1 > sy1) y1 = sy1;
    for (; y < y1; y++) { uint16_t *p = cvs + (y - sy0) * 240; for (i = x; i < x1; i++) p[i] = c; }
}
static int32_t corner(int32_t r, int32_t j)                /* how far in a rounded corner of r starts, j rows from its edge */
{
    int32_t v = r - 1 - j, k = 0; if (j >= r) return 0; while (k < r && (2 * (r - k) - 1) * (2 * (r - k) - 1) + (2 * v + 1) * (2 * v + 1) > 4 * r * r) k++; return k;
}
static void box(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t rgb)
{
    int32_t j; if (y >= sy1 || y + h <= sy0) return; if (r * 2 > h) r = h / 2; if (r * 2 > w) r = w / 2;
    for (j = 0; j < h; j++) { int32_t c = corner(r, j < h - 1 - j ? j : h - 1 - j); if (y + j >= sy0 && y + j < sy1) rect(x + c, y + j, w - 2 * c, 1, rgb); }
}
static void frame_(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgb) { rect(x, y, w, 2, rgb); rect(x, y + h - 2, w, 2, rgb); rect(x, y, 2, h, rgb); rect(x + w - 2, y, 2, h, rgb); }
static void veil(int32_t x, int32_t y, int32_t w, int32_t h)       /* half of what is there, half white */
{
    int32_t i, j; for (j = y < sy0 ? sy0 : y; j < y + h && j < sy1; j++) for (i = x; i < x + w; i++) { uint16_t *p = cvs + (j - sy0) * 240 + i; *p = swap16((swap16(*p) >> 1 & 0x7BEFu) + 0x7BEFu); }
}
static uint32_t gidx(const font_t *f, char c) { uint32_t g = f->map[(uint8_t)c & 127]; if (g == 255u && c >= 'a' && c <= 'z') g = f->map[c - 32]; return g; }      /* the big sizes have capitals only */
static int32_t text_wide(const font_t *f, const char *s) { int32_t w = 0; for (; *s; s++) { uint32_t g = gidx(f, *s); if (g != 255u) w += f->adv[g]; } return w; }
/* letters at x, y (their box's top) */
static void letters(const font_t *f, int32_t x, int32_t y, const char *s, uint32_t rgb)
{
    uint16_t c[4]; int32_t i, j; c[0] = 0; c[1] = px_of(C_INK); c[2] = px_of(mix(rgb, C_INK, 128)); c[3] = px_of(rgb);
    if (y >= sy1 || y + f->h <= sy0) return;
    for (; *s; s++) {
        uint32_t g = gidx(f, *s); int32_t w, st; const uint8_t *px; if (g == 255u) continue; w = f->w[g]; st = (w + 3) / 4; px = f->px + f->off[g];
        for (i = 0; i < w; i++) { int32_t X = x - f->edge + i, j0 = sy0 - y, j1 = sy1 - y; uint16_t *p; if (X < 0 || X >= 240) continue; if (j0 < 0) j0 = 0; if (j1 > f->h) j1 = f->h;
            p = cvs + (y + j0 - sy0) * 240 + X;
            for (j = j0; j < j1; j++, p += 240) { uint32_t v = px[j * st + (i >> 2)] >> (2 * (i & 3)) & 3u; if (v == 1u ? *p != c[3] : v) *p = v == 2u && !f->edge ? swap16((swap16(*p) >> 1 & 0x7BEFu) + (swap16(c[3]) >> 1 & 0x7BEFu)) : c[v]; } }
        x += f->adv[g];
    }
}
static void mid(const font_t *f, int32_t x, int32_t y, const char *s, uint32_t rgb) { letters(f, x - text_wide(f, s) / 2, y, s, rgb); }
static void cap(int32_t x, int32_t y, const char *s)         /* a white cap with the name printed on the FM-1, its middle at x: always white, always the printed name */
{
    int32_t w = text_wide(&F_SM, s) + 14; if (!*s) return; box(x - w / 2 - 2, y - 2, w + 4, 21, 7, C_INK); box(x - w / 2, y, w, 17, 5, 0xffffff); mid(&F_SM, x, y - 1, s, C_INK);
}
/* whatever comes up over something else has this under it: solid and dark, with a thin light edge, so it is plain what is on top. pop_cap:
 * the name of the control that was used, which goes into the panel's top */
static const char *pop_cap; static uint8_t flat_;
static void pop(int32_t x, int32_t y, int32_t w, int32_t h)
{
    if (pop_cap) { y -= 21; h += 21; } box(x, y, w, h, 12, 0xffffff); box(x + 2, y + 2, w - 4, h - 4, 10, 0x0e0b14); if (pop_cap) cap(x + w / 2, y + 5, pop_cap);
}
static int32_t up_, mx_ = 120;                             /* how far the words move up while the knobs' boxes are there, and their middle */
static void big(const char *s, int32_t y, uint32_t rgb)    /* as big as fits, on a panel. On the main page beside the boxes on the left, if there is room for it */
{
    int32_t mx = mx_ == 120 && !d[3] && text_wide(&F_NAME, s) <= 150 ? 151 : mx_, w, p; const font_t *f = text_wide(&F_BIG, s) <= 214 - 2 * (mx - 120) ? &F_BIG : text_wide(&F_MID, s) <= (mx > 120 ? 152 : 222) ? &F_MID : &F_NAME; w = text_wide(f, s); y -= up_;
    p = w + 18; if (pop_cap && text_wide(&F_SM, pop_cap) + 22 > p) p = text_wide(&F_SM, pop_cap) + 22; if (!flat_) { int32_t x = mx - p / 2; if (x + p > 239) x = 239 - p; pop(x, y + 2, p, 42); mx = x + p / 2; } letters(f, mx - w / 2, y + (f == &F_BIG ? 0 : f == &F_MID ? 6 : 12), s, rgb);
}
static char *cat(char *o, const char *s) { while (*s) *o++ = *s++; *o = 0; return o; }
static char *num(char *o, int32_t v) { char t[8]; int n = 0; if (v < 0) { *o++ = '-'; v = -v; } do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7); while (n) *o++ = t[--n]; *o = 0; return o; }
static const char *const MIN_[12] = {"C", "C\x01", "D", "E\x02", "E", "F", "F\x01", "G", "G\x01", "A", "B\x02", "B"}, *const MAJ_[12] = {"C", "D\x02", "D", "E\x02", "E", "F", "F\x01", "G", "A\x02", "A", "B\x02", "B"};
static int32_t camelot(int32_t k, int32_t maj) { return ((maj ? k : k + 3) * 7 % 12 + 7) % 12 + 1; }
static char *key_words(char *o, int32_t k, int32_t maj) { o = num(o, camelot(k, maj)); return cat(o, maj ? "B" : "A"); }
static void key_sign(void)                                 /* the key, on every page; * means there is more than one */
{
    char t[40], *o = key_words(t, d[28], d[29]); int32_t w; o = cat(o, " / "); o = cat(o, (d[29] ? MAJ_ : MIN_)[d[28]]); o = cat(o, " "); o = cat(o, SCALE[d[110]]); if (d[58]) cat(o, "*");
    w = text_wide(&F_SM, t) + 12; box(235 - w, 24, w, 17, 8, 0x0e0b14); letters(&F_SM, 241 - w, 23, t, 0xffffff);
}

/* The animal, dancing, on one plain colour that never changes: it is easy on the eyes. Every colour goes through a
 * table made anew for each picture, so the dimming behind a page costs nothing */
static uint16_t back_, lut_who[16]; static int32_t bob, shake; static uint32_t pose; static float hands; static uint8_t was_drop; static int32_t shown;
static uint32_t dim_;
static uint16_t out_(uint32_t c) { return px_of(dim_ ? mix(c, C_INK, dim_) : c); }
static void picture_set(uint32_t now, float dt)
{
    int32_t playing = d[0], building = d[38] >> 16 & 1, dropping = d[38] >> 17 & 1, beat = d[1] >> 2, F, i; float kick = (float)d[37] * .001f;
    static const uint8_t DIM[5] = {0, 236, 236, 236, 236}; dim_ = DIM[d[3] < 5 ? d[3] : 0]; F = shown = d[59];
    if (was_drop && !dropping && playing) hands = 1.f; was_drop = (uint8_t)dropping; hands -= dt * .28f; if (hands < 0) hands = 0;
    pose = 5; if (playing) pose = hands > 0 ? 3 : building ? 4 : (d[15] & 3) == 1 || (d[16] & 3) == 1 ? 1u + (uint32_t)(d[1] >> (F == 3 ? 2 : 1) & 1) : F && beat & 1 ? 1u + (uint32_t)(beat >> 1 & 1) : 0;
    if (d[6] && d[2] && d[3] == 0) { uint32_t k = (uint32_t)d[6] & 0xffffu; int n = 0; while (k >>= 1) n++; pose = 1u + (uint32_t)(~n & 1); }
    bob = playing ? (int32_t)(3.5f - 6.f * kick) : (isin(now * 256u / 5655u) * 3 + 128) / 256; shake = d[42] & 3 ? (now / 40u & 1u ? 4 : -4) : 0;
    back_ = out_(CAST[F].back); for (i = 0; i < 15; i++) lut_who[i + 1] = out_(ART_RGB[F * 15 + i]);
}
static void picture_strip(void)
{
    static int32_t row; int32_t y, x; if (!sy0) { row = -1; draw_from((uint32_t)shown, pose); }
    for (y = sy0; y < sy1; y++) {
        uint16_t *p = cvs + (y - sy0) * 240; int32_t yy = clamp(y - bob, 0, 239); const uint8_t *who = dw_.row; while (row < yy) { draw_row(); row++; }
        for (x = 0; x < 240; x++) { int32_t xx = x + shake - (d[3] ? 0 : 22); uint8_t w = xx < 0 || xx > 239 ? 0 : who[xx]; p[x] = w ? lut_who[w] : back_; }
    }
}
static void face(int32_t f, int32_t x, int32_t y, int32_t z)   /* a small head: z 0 to 2 is 16, 26 or 40 dots */
{
    static const uint8_t Z[3] = {16, 26, 40}; int32_t n = Z[z], i, j; const uint8_t *q = ART_FACE + ART_FACEO[f * 3 + z]; uint16_t c[16]; if (y >= sy1 || y + n <= sy0) return; for (i = 0; i < 15; i++) c[i + 1] = px_of(ART_FACEC[f * 15 + i]);
    for (j = 0; j < n; j++) if (y + j >= sy0 && y + j < sy1) { uint16_t *p = cvs + (y + j - sy0) * 240 + x; for (i = 0; i < n; i++) { uint32_t k = j * n + i, v = q[k >> 1] >> (4 * (k & 1u)) & 15u; if (v) p[i] = c[v]; } }
}
static const char *sound_name(int32_t l, int32_t code)     /* a layer's sound; code over 100: one of your own, and which */
{
    static char t[28]; int32_t p = code % 100, set = l == 4 && p >> 2 == 3 && d[126] & 512 ? 400 : l && p >> 2 == 4 && d[125] >> (3 + l) & 1 ? 300 : !l || d[126] >> (l - 1) & 1 ? 0 : p == 12 && (l == 2 || l == 3) && d[125] >> l & 1 ? 200 : 100; char *o = cat(t, hp_patch_name(l, set + p)); if (code > 99) num(cat(o, " "), code / 100); return t;
}
static const char *drum_name(int32_t i)
{
    static const char *const N[16] = {"KICK", "SOFT KICK", "CLAP", "SNARE", "HAT", "OPEN HAT", "RIDE", "SHAKER", "TAMBOURINE", "RIM", "CONGA", "LOW CONGA", "BELL", "TOM", "CRASH", "SNAP"}; int32_t f = d[18] >> 2, b = d[126];
    if (f == 6) { if (i == 8) return "GUIRO"; if (i == 9) return "CLAVE"; if (i == 13) return "TIMBALE"; if (i == 15) return "BONGO"; }
    if (f == 3 && b & 32) { if (i == 10) return "BLOCK"; if (i == 11) return "LOW BLOCK"; if (i == 12) return "TICK"; if (i == 13) return "GHOST"; }
    if (f == 3 && (b & 48) == 16) { if (i == 7) return "STATIC"; if (i == 10) return "TANK"; if (i == 11) return "PIPE"; if (i == 12) return "ANVIL"; if (i == 13) return "CLANG"; }
    return N[i];
}
static char *ms_(char *o, int32_t v) { if (v < 1000) return cat(num(o, v), " MS"); v = (v + 5) / 10; o = num(o, v / 100); o = cat(o, "."); if (v < 995) o = num(o, v / 10 % 10), o = num(o, v % 10); else o = num(o, v / 10 % 10); return cat(o, " S"); }
static char *sign_(char *o, int32_t v) { if (v > 0) o = cat(o, "+"); return num(o, v); }
static const char *note_name(int32_t m) { return (d[29] ? MAJ_ : MIN_)[(m % 12 + 12) % 12]; }
static char *chord_name(char *o, int32_t deg)
{
    const uint8_t *s = SEMI[d[110]]; int32_t t, f; deg = clamp(deg, 0, 6); t = s[(deg + 2) % 7] + (deg + 2) / 7 * 12 - s[deg]; f = s[(deg + 4) % 7] + (deg + 4) / 7 * 12 - s[deg]; o = cat(o, note_name(d[28] + s[deg])); return cat(o, f == 6 ? "\x07" : f == 8 ? "+" : t == 3 ? "m" : "");
}
/* the envelope as a curve. Times are squeezed, so a click and a two second swell both show; the flat part stands for as long as the note lasts */
static uint8_t env_y[240]; static int32_t env_x, env_w, env_t, env_h, env_k[4][2];
static float log1(float v) { return f_log(1.0f + v * .125f); }
static void env_set(int32_t x, int32_t y, int32_t w, int32_t h)
{
    static const float T[4] = {1200.f, 1300.f, 5000.f, 4000.f}, SHR[4] = {.24f, .2f, .26f, .22f}; float q[6], s = (float)d[131] * .01f; int32_t i, k; q[0] = 0;
    for (i = 0, k = 1; i < 4; i++) { float p = (float)w * SHR[i] * log1((float)d[i == 3 ? 132 : 128 + i]) / log1(T[i]); if (i > 1 && p < 2.f) p = 2.f; q[k] = q[k - 1] + p; if (++k == 4) { q[4] = q[3] + (float)w * .08f; k = 5; } }
    env_x = x; env_t = y; env_h = h; env_w = clamp((int32_t)q[5], 2, w);
    for (i = 0; i <= env_w && i < 240; i++) { float v = (float)i, l; if (v < q[1]) l = v / q[1]; else if (v <= q[2]) l = 1.f; else if (v < q[3]) l = s + (1.f - s) * (f_exp(-4.f * (v - q[2]) / (q[3] - q[2])) - .0183f) / .9817f; else if (v < q[4]) l = s; else l = s * (f_exp(-4.f * (v - q[4]) / (q[5] - q[4])) - .0183f) / .9817f; env_y[i] = (uint8_t)clamp(y + h - (int32_t)(l * (float)h + .5f), y, y + h); }
    env_k[0][0] = x + (int32_t)q[1]; env_k[0][1] = y; env_k[1][0] = x + (int32_t)q[2]; env_k[1][1] = y; env_k[2][0] = x + (int32_t)q[3]; env_k[2][1] = y + h - (int32_t)(s * (float)h); env_k[3][0] = x + (int32_t)q[5]; env_k[3][1] = y + h;
}
static void env_draw(uint32_t rgb)
{
    int32_t i, j, r = env_h > 60 ? 4 : 3; uint32_t in_ = mix(0x0e0b14, rgb, 90);
    for (i = 0; i <= env_w; i++) { int32_t a = env_y[i], b = i ? env_y[i - 1] : env_t + env_h, lo = a < b ? a : b, hi = a > b ? a : b; rect(env_x + i, hi, 1, env_t + env_h - hi, in_); rect(env_x + i - 1, lo - 1, 3, hi - lo + 3, rgb); }
    for (j = 0; j < 4; j++) box(env_k[j][0] - r, env_k[j][1] - r, 2 * r + 1, 2 * r + 1, r, 0xffffff);
}
static const char *move_name(int32_t m) { return m == 10 ? CAST[d[59]].sig : MOVE[clamp(m, 0, 9)]; }
static int32_t held_(void) { int32_t i; for (i = 0; i < 5; i++) if (in.btn >> i & 1u) return i; return -1; }
static int32_t peek(void) { return plat_ms() - in.held_t > 400u ? held_() : -1; }      /* an instrument held for longer than a tap */
static int touching(void) { static const uint8_t WK[16] = PLAT_WHITE_KEYS; int i; for (i = 0; i < 16; i++) if (in.keys >> WK[i] & 1u) return 1; return 0; }
static void message_(uint32_t now)                          /* words only answer something you did. The instruments start at 202: nothing here may reach them */
{
    int32_t m = d[31], a = d[32], b = d[33], age = d[34]; uint32_t c = a >= 0 && a < 5 ? LC[a] : C_YEL; char s[32], *o;
    if ((int32_t)(note_until - now) > 0) { rect(0, 138, 240, 58, 0xffffff); rect(0, 140, 240, 54, 0x0e0b14); mid(&F_MID, 120, note_b[0] ? 136 : 148, note_a, 0xffffff); mid(&F_SM, 120, 170, note_b, C_YEL); return; }
    if (!m || age > (m == 5 ? 1500 : 1100)) return;
    pop_cap = m != 33 && m != 14 && m != 25 && *used && (uint32_t)age + 1500u > now - used_t ? used : 0;
    switch (m) {
    case 1: cat(num(s, a), " BPM"); big(s, 154, C_YEL); break;
    case 2: big("SAVED", 154, C_YEL); break;
    case 4: big(b == 4 ? "\x04 BAR" : b == 8 ? "\x03 BAR" : b == 16 ? "1 BAR" : b == 32 ? "2 BARS" : "4 BARS", 154, c); break;
    case 5: big(sound_name(a, b), 154, c); break;
    case 6: big("ADDED", 154, c); break;
    case 7: if (a == 8) { pop(68, 126, 166, 56); mid(&F_SM, 151, 131, "HOLD ARP FOR", 0xffffff); mid(&F_MID, 151, 150, d[136] ? "EFFECTS" : "LITTLE HANDS", C_YEL); } else big("HOLD TO EDIT", 154, 0xffffff); break;
    case 8: { static const char *const K[7] = {"ENERGY", "TONE", "BOUNCE", "REVERB", "HIGH", "MID", "LOW"}; pop(68, 142 - up_, 166, 54); mid(&F_MID, 151, 142 - up_, K[a % 7], C_YEL); } box(74, 174 - up_, 154, 18, 9, 0x3a3348); if (a == 1 || a > 3) { rect(149, 178 - up_, 4, 12, 0x8d86a0); if (b < 64) box(78 + 146 * b / 127, 178 - up_, clamp((64 - b) * 146 / 127, 3, 77), 12, 5, C_YEL); else box(151, 178 - up_, clamp((b - 64) * 146 / 127, 3, 77), 12, 5, C_YEL); } else box(78, 178 - up_, 146 * b / 127 + 2, 12, 6, C_YEL); break;
    case 9: big(groove_name(d[59], a), 154, C_YEL); break;
    case 10: big("FRESH!", 154, c); break;
    case 11: big("TWIST", 154, c); break;
    case 12: big("BACK", 154, c); break;
    case 13: big("SWAPPED", 154, C_YEL); break;
    case 15: pop(68, 126, 166, 56); mid(&F_MID, 151, 128, LAYER[a], c); box(74, 164, 154, 15, 7, 0x3a3348); box(77, 167, 148 * b / 63 + 1, 9, 4, c); rect(77 + 148 * 40 / 63, 165, 2, 13, 0xffffff); break;
    case 16: big(LAYER[a], 154, c); break;
    case 17: big(b & 1 ? b & 2 ? "BUSIEST" : "BUSIER" : b & 2 ? "SIMPLEST" : "SIMPLER", 154, c); break;
    case 18: pop(8, 128, 224, 70); mid(&F_BIG, 120, 125, CAST[a].name, CAST[a].acc); mid(&F_MID, 120, 164, CAST[a].style, 0xffffff); break;
    case 19: pop(20, 78, 200, 104); face(b, 100, 78, 2); mid(&F_MID, 120, 120, CAST[b].name, c); mid(&F_MID, 120, 152, CAST[b].style, 0xffffff); break;
    case 20: { static const char *const U[4] = {"UNDONE", "REDONE", "NOTHING TO UNDO", "NOTHING TO REDO"}; big(U[a & 3], 154, 0xffffff); break; }
    case 21: { static const char *const U[4] = {"KEPT AS YOURS", "ALL 64 ARE FULL", "REMOVED", "TURN A KNOB FIRST"}; big(U[a & 3], 154, LC[d[2]]); break; }
    case 22: { static const char *const U[6] = {"MINOR", "MAJOR", "DORIAN", "PHRYGIAN", "MIXOLYDIAN", "HARMONIC MINOR"}; big(U[a % 6], 154, C_YEL); break; }
    case 23: cat(cat(s, CAST[a].name), "\x06S CHORDS"); big(s, 154, CAST[a].acc); break;
    case 24: big(a ? hp_patch_name(0, ((a - 1) >> 1) * 4 + ((a - 1) & 1)) : "OWN KIT", 154, LC[0]); break;
    case 26: big(b ? "OWN KEY" : "FOLLOWS THE SONG", 154, c); break;
    case 27: big("NO ROOM FOR MORE", 154, 0xffffff); break;
    case 28: if (a == 1 && b < 2) big(b ? "PUMPING" : "OFF-BEAT", 154, c); else { num(cat(s, "RIFF "), b + 1); big(s, 154, c); } break;
    case 29: big(a ? "SNARE ON" : "SNARE OFF", 154, LC[0]); break;
    case 30: cat(num(cat(s, "REVERB "), a), "%"); big(s, 154, C_YEL); break;
    case 31: sign_(cat(s, "OCTAVE "), a); big(s, 154, LC[b]); break;
    case 32: { int32_t was = mx_; pop_cap = 0; pop(66, 44, 172, 140); env_draw(c); pop_cap = used; mx_ = 151; flat_ = 1; o = cat(s, b == 0 ? "ATTACK " : b == 4 ? "RELEASE " : "LENGTH "); if (b == 5) sign_(o, d[133]); else ms_(o, d[b == 0 ? 128 : 132]); big(s, 140 + up_, c); cap(166, 50, used); flat_ = 0; mx_ = was; break; }
    case 34: if (a == 4) big(MOVE[a], 154, C_YEL); else { cat(cat(s, a == 10 ? CAST[d[59]].sig : MOVE[a]), b ? " ON" : " OFF"); big(s, 154, b ? C_YEL : 0xffffffu); } break;
    case 35: cat(cat(s, LAYER[a]), b ? " ON" : " OFF"); big(s, 154, b ? c : 0xffffffu); break;
    case 36: cat(cat(s, drum_name(a & 15)), b == 2 ? "" : b ? " ON" : " OFF"); big(s, 154, b ? LC[0] : 0xffffffu); break;
    case 37: { static const char *const U[5] = {"PRESS PLAY/STOP", "NOTHING TO KEEP YET", "NO OCTAVES ON DRUMS", "KNOBS RESET", "PLAY SOMETHING FIRST"}; big(U[a % 5], 154, 0xffffff); break; }
    case 38: { const char *v = b & 48 && d[34] < 500 ? b & 16 ? a < 2 ? "FASTEST" : "SHORTEST" : a < 2 ? "SLOWEST" : "LONGEST" : timing(a, (b & 15) - 8); int w = text_wide(&F_BIG, v) <= 156; pop(68, 126, 166, 70); mid(&F_SM, 151, 129, move_name(a), 0xffffff); mid(w ? &F_BIG : &F_MID, 151, w ? 150 : 156, v, C_YEL); break; }
    case 39: pop(68, 126, 166, 70); mid(&F_SM, 151, 127, move_name(a), 0xffffff); cat(num(cat(s, "STRENGTH "), b), "%"); mid(&F_SM, 151, 147, s, C_YEL); box(74, 174, 154, 18, 9, 0x3a3348); box(78, 178, 146 * b / 100, 12, 6, C_YEL); break;
    case 40: pop(68, 126, 166, 70); mid(&F_MID, 151, 128, "LITTLE HANDS", C_YEL);      /* 2: ARP is held for it, and how far that is */
        if (a == 2) { mid(&F_SM, 151, 153, d[136] ? "KEEP HOLDING: EFFECTS" : "KEEP HOLDING: ON", 0xffffff); box(74, 175, 154, 15, 7, 0x3a3348); box(77, 178, 9 + 139 * clamp(b, 0, 100) / 100, 9, 4, C_YEL); } else if (a) mid(&F_BIG, 151, 154, "ON", 0xffffff); else { mid(&F_MID, 151, 150, "OFF", 0xffffff); mid(&F_SM, 151, 174, "EFFECTS ARE BACK", 0xffffff); } break;
    case 41: cat(cat(s, LAYER[a]), a & 1 || a == 4 ? b ? " COMES BACK" : " STAYS OUT" : b ? " COME BACK" : " STAY OUT"); big(s, 154, b ? c : 0xffffffu); break;      /* picked for the drop */
    case 43: pop(68, 126, 166, 70); mid(&F_SM, 151, 127, "KNOB2 TO KNOB4 ARE", 0xffffff); mid(&F_SM, 151, 148, a ? "HIGH, MID, LOW" : "TONE, BOUNCE, REVERB", C_YEL); mid(&F_XS, 151, 174, a ? "TAP ARP TO GO BACK" : "TAP ARP FOR THE MIXER", 0xa49bb5u); break;
    case 44: case 45: { int32_t i, t = m == 45; c = LC[(d[140] >> 8 & 7) % 5]; pop(68, 105, 166, 81); cat(num(cat(s, "DELAY "), d[140] & 127), "%"); mid(&F_MID, 151, 106, s, t ? 0xffffffu : c); box(74, 134, 154, 11, 5, 0x3a3348); if (d[140] & 127) box(77, 137, 148 * (d[140] & 127) / 100 + 1, 5, 2, t ? 0xa49bb5u : c);      /* both of them, the one that changed in the instrument's colour */
        for (i = 0; i < 4; i++) { int32_t on = i == ((d[141] - 1) & 3); box(74 + i * 39, 150, 37, 17, 5, !on ? 0x3a3348u : t ? c : 0xa49bb5u); mid(&F_XS, 92 + i * 39, 152, BEAT_[i], on ? C_INK : 0xa49bb5u); } mid(&F_XS, 151, 170, t ? "SPIN IT: HOW MUCH" : "ONE CLICK: THE TIME", 0xa49bb5u); break; }
    case 46: pop(68, 126, 166, 56); mid(&F_MID, 151, 128, "REVERB", c); box(74, 164, 154, 15, 7, 0x3a3348); if (b) box(77, 167, 148 * b / 100 + 1, 9, 4, c); break;
    case 47: sign_(cat(s, "RIFF OCTAVE "), a); big(s, 154, LC[b]); break;
    case 42: big("CANCELLED", 154, 0xffffff); break;
    case 33: big("NOT SAVED", 154, 0xffffff); break;
    default: break;
    }
}
static void message(uint32_t now) { message_(now); pop_cap = 0; }
/* four boxes along the bottom, one a knob: its name as printed on the FM-1, what it does, and where it is */
static void knob_box(int32_t i, const char *what, const char *val, uint32_t c)
{
    int32_t x = 2 + i * 119 / 2, w = text_wide(&F_SM, val) > 55;
    box(x, 191, 57, 47, 6, val[0] ? c : 0x3a3348u); box(x + 6, 193, 45, 13, 3, val[0] ? 0xffffffu : 0xa49bb5u); mid(&F_XS, x + 28, 193, P_TURN[HPE_K1 + i], C_INK);
    mid(&F_XS, x + 28, 207, what, val[0] ? C_INK : 0xa49bb5u); if (val[0]) mid(w ? &F_XS : &F_SM, x + 28, w ? 221 : 219, val, C_INK);
}
static void page_held(int32_t l)                           /* an instrument is held: what the knobs do for it */
{
    static const char *const W[2][4] = {{"LEVEL", "TONE", "BOUNCE", "REVERB"}, {"LEVEL", "DELAY", "REVERB", "RELEASE"}}; int32_t i; char t[20];
    if (!d[31] || d[34] >= 1100) { int32_t has = d[35] == l + 1; pop_cap = P_BTN[l]; up_ = 37; mx_ = 151; big(LAYER[l], 154, LC[l]); pop_cap = 0; up_ = 0; mx_ = 120; rect(0, 163, 240, 23, 0xffffff); rect(0, 165, 240, 21, 0x0e0b14); mid(&F_SM, 120, 165, has ? "Tap REC to add what you played" : "Play the keys, then REC adds it", has ? LC[l] : 0xa49bb5u); }
    else rect(0, 184, 240, 2, 0xffffff);
    rect(0, 186, 240, 54, 0x0e0b14);
    for (i = 0; i < 4; i++) {
        if (!i) cat(num(t, (d[53 + l] * 100 + 31) / 63), "%"); else if (!l) { if (i == 1) sign_(t, d[24] - 64); else cat(num(t, (d[23 + i] * 100 + 63) / 127), "%"); } else if (i == 1) cat(cat(cat(num(t, d[140] & 127), "%"), " "), BEAT_[(d[141] - 1) & 3]); else if (i == 2) cat(num(t, d[140] >> 16 & 127), "%"); else ms_(t, d[132]);
        knob_box(i, W[l > 0][i], t, LC[l]); }
}
/* the three knobs left of the screen, down its left side in the order they are read on the FM-1: what they do now, for the song or for
 * the instrument that is held */
static const char *const LEFT[3] = {"SELECT", "PRESETS", "ALGORITHM"};
static void left_box(int32_t x, int32_t y, int32_t i, int32_t l)
{
    static const char *const ADD_[5] = {"ADD DRUMS", "ADD BASS", "ADD CHORDS", "ADD LEAD", "ADD CANDY"}; int32_t m = 0; while (m < 5 && d[13 + m] & 5) m++;      /* the next part that is missing */
    const char *w = i == 0 ? l < 0 ? "ANIMAL" : "WHO PLAYS" : i == 1 ? l < 0 ? "SONG" : l ? "SOUND" : "DRUM KIT" : l >= 0 ? d[13 + l] & 5 ? "NEW RIFF" : ADD_[l] : m < 5 ? ADD_[m] : "NEW RIFFS";
    box(x, y, 62, 26, 5, l < 0 ? 0x0e0b14u : LC[l]); box(x + 3, y + 2, 56, 12, 3, 0xffffff); mid(&F_XS, x + 31, y + 1, LEFT[i], C_INK); mid(&F_XS, x + 31, y + 13, w, l >= 0 ? C_INK : i == 2 && m < 5 ? LC[m] : 0xffffffu);
}
static void left_knobs(int32_t l)
{
    int32_t i, m = d[31]; if ((m == 18 || m == 19) && d[34] < 1100) return;      /* an animal's name goes right across */
    for (i = 0; i < 3; i++) left_box(3, 68 + i * 30, i, l);
}
static int32_t knob_line(int32_t x, int32_t y, int32_t i, const char *what, uint32_t c)      /* the same on one line, for the other pages */
{
    int32_t a = text_wide(&F_XS, LEFT[i]) + 3, w = text_wide(&F_XS, what) + 3; box(x, y, a + w + 3, 16, 5, 0x0e0b14); box(x + 2, y + 2, a, 12, 3, 0xffffff); mid(&F_XS, x + 2 + a / 2, y + 1, LEFT[i], C_INK); mid(&F_XS, x + 2 + a + w / 2, y + 1, what, c); return x + a + w + 4;
}
/* An effect's own lines, all on one panel over the instruments. Its key is held: what letting go does, its timing, its strength. It waits:
 * for how long. It is on: what sets its timing */
static void effects(void)
{
    int32_t h = d[135] >> 16 & 1, drop = d[138] != 0, arm = d[135] >> 17 & 1, held = (d[135] & 255) - 1, tm = d[134] != 0, wait = !h && !drop && d[137], n, i, k, y; char t[40], *o;
    if (drop) { h = 1; held = 4; } n = h ? drop || tm || arm ? 3 : 2 : wait + tm; if (!n) return;
    y = n == 3 ? 127 : n == 2 ? 153 : 174; pop(1, y, 238, 200 - y); y += n == 3 ? 5 : 3;
    if (h) { const char *w = drop ? "LET GO TO DROP" : arm ? "LET GO TO START" : move_name(held); int32_t a = *P_BLACK[held] ? text_wide(&F_SM, P_BLACK[held]) + 18 : 0, x = 120 - (a + text_wide(&F_SM, w)) / 2; if (a) cap(x + a / 2 - 4, y + 2, P_BLACK[held]); letters(&F_SM, x + a, y, w, 0xffffff); y += 22; }
    if (wait) { int32_t left = d[137] >> 16, m = (d[137] >> 12 & 15) - 1;      /* whole bars first, and the last bar is counted in, 4 3 2 1 */
        if (left > 16) { o = cat(cat(t, move_name(m)), " IN "); cat(num(o, (left + 15) / 16), " BARS"); mid(&F_SM, 120, y, t, C_YEL); }
        else { mid(&F_SM, 74, y, move_name(m), 0xffffff); left = clamp((left + 3) / 4, 1, 4); for (k = 0; k < 4; k++) { i = 4 - k; if (i == left) box(133 + k * 23, y + 2, 19, 16, 5, C_YEL); num(t, i); mid(&F_SM, 142 + k * 23, y, t, i == left ? C_INK : i > left ? 0x4a4458u : 0xffffffu); } }
        y += 22; }
    if (tm && !drop) { int32_t m = (d[134] & 255) - 1, small; cat(cat(cat(t, move_name(m)), " "), timing(m, (d[134] >> 8 & 255) - 8)); small = text_wide(&F_SM, t) > 130; cap(30, y + 2, "OCT-"); mid(small ? &F_XS : &F_SM, 120, y + (small ? 3 : 0), t, C_YEL); cap(210, y + 2, "OCT+"); y += 22; }
    else if (h && arm && !drop) { mid(&F_SM, 120, y, move_name(held), C_YEL); y += 22; }
    if (h) { cat(num(cat(t, "STRENGTH "), d[135] >> 8 & 255), "%"); cap(42, y + 2, "KNOB1"); mid(&F_SM, 146, y, t, C_YEL); y += 22; }
    if (drop) mid(&F_SM, 120, y, "TAP WHAT STAYS OUT", C_YEL);
}
static void page_main(uint32_t now)
{
    char t[40], *o; int32_t F = d[59], i, k, lit = d[31] >= 10 && d[31] <= 12 && d[34] < 1100 && now % 240u < 120u && d[0];
    letters(&F_MID, 7, 1, CAST[F].name, CAST[F].acc); letters(&F_NAME, 7, 26, CAST[F].style, 0xffffff);
    o = t; if (d[30]) o = cat(cat(o, groove_name(F, d[30])), " "); cat(num(o, d[27]), " BPM"); letters(&F_NAME, 7, 43, t, 0xffffff);
    box(188, 6, 47, 16, 8, 0x0e0b14); for (i = 0; i < 4; i++) { int32_t on = d[0] && i == (d[1] >> 2 & 3), r = on ? 4 : 3; box(196 + i * 21 / 2 - r, 14 - r, 2 * r, 2 * r, r, on ? C_YEL : 0x8d86a0u); }
    if ((i = peek()) >= 0) { page_held(i); left_knobs(i); up_ = 14; mx_ = 151; message(now); up_ = 0; mx_ = 120; return; }
    rect(0, 202, 240, 38, 0x0e0b14); left_knobs(-1);
    if (d[139] & 1 && !((d[31] == 18 || d[31] == 19) && d[34] < 1100)) {      /* the mixer's knobs are on: where they are, under what ALGORITHM does */
        box(3, 157, 62, 18, 5, 0x0e0b14); for (i = 0; i < 3; i++) { int32_t v = d[139] >> (8 + 8 * i) & 127, h = v * 14 / 127; t[0] = "HML"[i]; t[1] = 0; mid(&F_XS, 12 + i * 20, 160, t, v < 2 ? 0x8d86a0u : 0xffffffu); rect(17 + i * 20, 159, 5, 14, 0x3a3348u); rect(17 + i * 20, 173 - h, 5, h, v < 2 ? 0x3a3348u : v == 64 ? 0xffffffu : C_YEL); } }
    for (i = 0; i < 5; i++) {
        int32_t h = d[13 + i], on = d[138] ? d[138] >> i & 1 : (h & 3) == 1, x = 2 + i * 48, len = d[8 + i], n = len < 16 ? 1 : len / 8, sz = n > 4 ? 3 : 5, cell = len / n, at = len ? d[1] % len : 0;
        box(x, 204, 44, 34, 3, on ? LC[i] : 0x2b2636u); if ((i == d[32] || d[32] == 5) && lit) veil(x, 204, 44, 34); if (h & 1 && !on) frame_(x, 204, 44, 34, LC[i]);
        if (i == d[2] && d[46]) rect(x, 200, 44, 3, 0xffffff);
        if (h & 1 && d[18 + i] >> 2 != F) face(d[18 + i] >> 2, x + 9, 175, 1);
        if (d[104 + i]) { int32_t v = d[104 + i] - 1; key_words(t, v % 12, v / 12); } else cat(t, LAY4[i]);
        mid(&F_XS, x + 22, 204, t, on ? C_INK : h & 1 ? LC[i] : 0xa49bb5u);
        box(x + 7, 217, 30, 13, 3, on ? 0xffffffu : 0xa49bb5u); mid(&F_XS, x + 22, 217, P_BTN[i], C_INK);             /* the name printed on its button, so it can be found */
        if (h & 1) for (k = 0; k < n; k++) rect(x + 22 - n * (sz + 2) / 2 + k * (sz + 2) + 1, 232, sz, 4, !on ? 0x6d6480u : d[0] && at / cell == k ? 0xffffffu : C_INK);
    }
    if (!d[136] && (!d[31] || d[34] >= 1100)) effects();
    message(now);
}
static void page_setup(void)
{
    static const uint32_t HUE[12] = {0xfaa442, 0xfafa42, 0x9efa42, 0x42fa42, 0x42fa9e, 0x42fafa, 0x429efa, 0x4242fa, 0x9e42fa, 0xfa42fa, 0xfa429e, 0xfa4242};
    int32_t own = d[85], v = own ? d[104 + own] : 0, k = v ? (v - 1) % 12 : d[28], maj = v ? (v - 1) / 12 : d[29], n = camelot(k, maj), y, i, ring; uint16_t c[25]; char t[32], *o;
    for (i = 0; i < 24; i++) c[i + 1] = px_of(i == n - 1 + 12 * maj ? 0xffffffu : i / 12 == maj ? HUE[i % 12] : mix(HUE[i % 12], C_INK, 154));
    for (y = sy0; y < sy1 && y < 200; y++) { const uint8_t *r = ART_WHEEL + ART_WHEELR[y]; int32_t x = 0; uint16_t *p = cvs + (y - sy0) * 240 + 20; while (x < 200) { if (r[0]) for (i = 0; i < r[1]; i++) p[x + i] = c[r[0]]; x += r[1]; r += 2; } }
    for (ring = 0; ring < 2; ring++) for (i = 1; i <= 12; i++) { uint32_t a = (uint32_t)(i * 256 / 12) + 192u; int32_t rm = ring ? 83 : 58; cat(num(t, i), ring ? "B" : "A"); mid(&F_XS, 120 + (rm * isin(a + 64u) + 64) / 128, 93 + (rm * isin(a) + 64) / 128, t, C_INK); }
    key_words(t, k, maj); mid(&F_BIG, 120, 72, t, 0xffffff); o = cat(t, (maj ? MAJ_ : MIN_)[k]); if (!own) { if (d[110] < 2) o = cat(cat(o, " "), SCALE[d[110]]); if (d[58]) cat(o, "*"); } mid(&F_SM, 120, 108, t, C_YEL);
    if (!own && d[110] > 1) mid(&F_XS, 120, 122, SCALE[d[110]], C_YEL); if (own) mid(&F_SM, 120, 60, v ? LAYER[own] : "FOLLOWS", LC[own]);
    { static const char *const W[4] = {"KEY", "SCALE", "SPEED", ""}, *const SN[6] = {"MINOR", "MAJOR", "DORIAN", "PHRYGIAN", "MIXOLYD", "HARMONIC"}; uint32_t bc = own ? LC[own] : C_YEL;
      for (i = 0; i < 4; i++) { *t = 0; if (i == 0) key_words(t, k, maj); else if (i == 1) cat(t, !own && d[110] > 1 ? SN[d[110]] : maj ? "MAJOR" : "MINOR"); else if (i == 2) { if (own) cat(t, v ? "ON" : "OFF"); else cat(num(t, d[27]), " BPM"); }
          knob_box(i, own && i > 1 ? i == 2 ? "OWN KEY" : "" : W[i], t, bc); } }
    if (d[31] == 30 && d[34] < 1100) { cat(num(cat(t, "REVERB "), d[32]), "%"); big(t, 160, C_YEL); }
}
static void star(int32_t cx, int32_t cy, uint32_t rgb)
{
    static const uint8_t HWD[20] = {0, 1, 1, 2, 2, 2, 9, 8, 7, 5, 4, 5, 5, 6, 6, 7, 5, 4, 0, 0}; int32_t j; for (j = 0; j < 18; j++) { if (j == 16 || j == 17) { rect(cx - 7, cy - 10 + j, 5, 1, rgb); rect(cx + 3, cy - 10 + j, 5, 1, rgb); } else if (HWD[j] || !j) rect(cx - HWD[j], cy - 10 + j, 2 * HWD[j] + 1, 1, rgb); }
}
static void page_shelf(uint32_t now)
{
    int32_t i, l, play = (int8_t)(d[39] & 255), F = d[61]; uint32_t t = now * 256u / 1257u; char s[32]; cat(cat(s, CAST[F].name), "\x06S CLIPS"); mid(&F_MID, 120, 46, d[47] ? "SWAP WHICH?" : s, CAST[F].acc); face(F, 6, 2, 2); letters(&F_NAME, 48, 6, CAST[F].style, 0xffffff);
    knob_line(120 - (text_wide(&F_XS, LEFT[0]) + text_wide(&F_XS, "WHOSE CLIPS") + 13) / 2, 222, 0, "WHOSE CLIPS", CAST[F].acc);
    for (i = 0; i < NF; i++) { int32_t r = i == F ? 5 : 3; box(87 + i * 11 - r, 184 - r, 2 * r, 2 * r, r, d[63] >> i & 1 ? CAST[i].acc : 0x6d6480u); }
    for (i = 0; i < 16; i++) { int32_t x = 4 + (i % 8) * 292 / 10, y = 82 + (i >> 3) * 46 + (i == play ? isin(2u * t) / 32 : 0), on = d[51] >> i & 1; uint32_t c = LC[(i * 2 + (i >> 3)) % 5];
        box(x, y, 26, 40, 6, on ? c : 0x3a3348u); if (on) { if (d[52] >> i & 1) star(x + 13, y + 20, C_INK); else { box(x + 5, y + 12, 16, 16, 8, C_INK); box(x + 9, y + 16, 8, 8, 4, c); }
            for (l = 0; l < 5; l++) { int32_t f = d[64 + i] >> l * 3 & 7; if (f != F && f < NF) { face(f, x + 6, y + 24, 0); break; } } } }      /* a mash-up shows who else is in it */
    if (!d[51]) { mid(&F_SM, 120, 190, "Hold SAVE to keep the loop", 0xffffff); mid(&F_SM, 120, 204, "that is playing", 0xffffff); }
}
static void page_keep(uint32_t now)
{
    int32_t n = d[36] & 255, have = d[36] >> 8, i; char t[24]; flat_ = 1; big("KEEP", 40, C_YEL); flat_ = 0;
    for (i = 0; i < 4; i++) { num(t, i + 1); box(12 + i * 55, 92, 50, 66, 8, i < n ? C_YEL : i < have ? 0x6a5a8au : 0x2b2636u); mid(&F_BIG, 37 + i * 55, 101, t, i < n ? 0xffffffu : 0x8d86a0u); }
    if (n == 1) cat(t, "the last bar"); else cat(num(cat(t, "the last "), n), " bars"); mid(&F_SM, 120, 178, t, 0xffffff);
}
/* ---- Edit: what each knob does on each page, and the pages themselves */
static const char *const *knob_words(int32_t p, int32_t sel, int touch_, int sus)
{
    static const char *const T[10][4] = {{"DRUM", "HARD", "PITCH", "OFTEN"}, {"BRIGHT", "BITE", "SNAP", "WOBBLE"}, {"ATTACK", "LENGTH", "SHAPE", "DIRT"}, {"CHORD", "CHORD", "CHORD", "CHORD"}, {"PITCH", "LENGTH", "LEVEL", "FROM"}, {"ATTACK", "HOLD", "DECAY", "RELEASE"},
        {"NOTE", "HARD", "LONG", "OFTEN"}, {"BRIGHT", "HARD", "LONG", "OFTEN"}, {"BRIGHT", "LENGTH", "LEVEL", "FROM"}, {"ATTACK", "HOLD", "SUSTAIN", "RELEASE"}};
    return T[p == EP_ENV ? sus ? 9 : 5 : p == EP_STEPS && sel ? touch_ ? 7 : 6 : p == EP_KIT && touch_ ? 8 : p];
}
static void page_edit(uint32_t now)
{
    static const char *const TITLE[6] = {"STEPS", "SOUND", "SHAPE", "CHORDS", "KIT", "ENVELOPE"}; static const char *const FXN[16] = {"ZAP", "RISE", "", "SWELL", "BLIP", "BOOM", "TICK", "CHIRP", "", "", "", "", "", "", "", ""};
    int32_t p = d[80] % 6, sel = d[2], i, x, y; uint32_t c = LC[sel]; int tc = touching(), sus = p == EP_ENV && in.btn >> sel & 1u; const char *const *lab = knob_words(p, sel, tc, sus); char val[4][20], t[40]; for (i = 0; i < 4; i++) val[i][0] = 0;
    { char *o = cat(t, TITLE[p]); if (d[142]) sign_(cat(o, " "), d[142]); } letters(&F_MID, 8, 1, t, c); { int32_t h = peek() >= 0; x = knob_line(1, 43, 0, h ? "WHO" : "PAGE", c); x = knob_line(x, 43, 1, sel ? "SOUND" : "KIT", c); knob_line(x, 43, 2, h ? "RIFF" : "BUSY", c); }
#define CELL x = 4 + (i % 8) * 292 / 10; y = 62 + (i >> 3) * 54
    if (p == EP_STEPS) {
        int32_t len = d[8 + sel], bars = len < 16 ? 1 : len / 16, at = d[1] % (len ? len : 16), s = d[88 + (d[82] & 15)], has = d[82] >= 0 && s > 0, of = s >> 20 & 127, l16 = s >> 14 & 63, kind = s >> 27;
        for (i = 0; i < 16; i++) { int32_t v = d[88 + i], on = v > 0, note = v & 127, hard = v >> 7 & 127, k = v >> 27, h; CELL;
            h = !on ? 0 : sel == 0 ? 6 + hard * 38 / 127 : k == 3 ? 10 + note * 11 / 2 : k == 2 ? 20 : 8 + clamp((note - (sel == 1 ? 28 : 58)) * 36 / (sel == 1 ? 32 : 30), 0, 36);
            box(x, y, 26, 48, 5, v == -1 ? 0x1c1826u : i % 4 ? 0x352e44u : 0x4a4060u); if (on) { box(x + 2, y + 46 - h, 22, h, 4, mix(i % 4 ? 0x352e44u : 0x4a4060u, c, (uint32_t)(115 + hard * 141 / 127))); if (v >> 20 & 127) mid(&F_SM, x + 13, y, "?", 0xffffff); }
            if (d[0] && at == d[81] * 16 + i) veil(x, y, 26, 48); if (d[82] == d[81] * 16 + i) frame_(x, y, 26, 48, 0xffffff); }
        for (i = 0; i < bars; i++) box(120 - bars * 13 + i * 26, 176, 22, 7, 3, i == d[81] ? 0xffffffu : i == at >> 4 && d[0] ? c : 0x5a5070u);
        if (sel && (!d[31] || d[34] >= 1100)) { cap(26, 172, "OCT-"); cap(214, 172, "OCT+"); }      /* they move the whole riff here */
        if (!sel) cat(val[0], drum_name(d[83] & 15));
        if (has) { if (sel) { if (tc) sign_(val[0], d[120]); else if (kind == 3) chord_name(val[0], s & 127); else cat(val[0], kind == 2 ? FXN[s & 15] : note_name(s & 127)); } cat(num(val[1], ((s >> 7 & 127) * 100 + 63) / 127), "%"); if (sel) cat(num(val[2], l16), l16 == 1 ? " STEP" : " STEPS"); else sign_(val[2], (s & 127) - 64); if (of) cat(num(val[3], of), "%"); else cat(val[3], "ALWAYS"); }
    } else if (p == EP_ENV) {
        { const char *q = sound_name(sel, d[18 + sel] + 100 * d[111]); const font_t *f = text_wide(&F_SM, q) <= 118 ? &F_SM : &F_XS; box(4, 60, 232, 122, 8, 0x0e0b14); env_draw(c); letters(f, 178 - text_wide(f, q) / 2, 84, q, 0xffffff); }
        cat(num(cat(t, "SUSTAIN "), d[131]), "%"); mid(&F_SM, 178, 66, t, sus ? C_YEL : 0xcfc6ddu);
        ms_(val[0], d[128]); if (d[129]) ms_(val[1], d[129]); else cat(val[1], "OFF"); if (sus) cat(num(val[2], d[131]), "%"); else ms_(val[2], d[130]); ms_(val[3], d[132]);
    } else if (p == EP_CHORDS) {
        static const char *const SC_[6] = {"MIN", "MAJ", "DOR", "PHR", "MIX", "HAR"}; int32_t nb = d[10] / 16, bar = d[0] ? (d[1] >> 4) % (nb < 1 ? 1 : nb) : -1;
        for (i = 0; i < 16; i++) { CELL; if (i < 6) { box(x, y, 26, 48, 5, i == d[110] ? 0xffffffu : 0x4a4060u); mid(&F_XS, x + 13, y + 17, SC_[i], i == d[110] ? C_INK : 0xffffffu); } else if (i > 7 && i < 8 + NF) { box(x, y, 26, 48, 5, 0x352e44u); face(i - 8, x, y + 11, 1); } }
        for (i = 0; i < 4; i++) { chord_name(val[i], d[112 + i]); if (i == bar) box(5 + i * 59, 179, 52, 5, 2, c); }
    } else {
        if (p == EP_KIT) for (i = 0; i < 16; i++) { static const char *const S4[16] = {"KICK", "SOFT", "CLAP", "SNRE", "HAT", "OPEN", "RIDE", "SHAK", "TAMB", "RIM", "CONG", "LOW", "BELL", "TOM", "CRSH", "SNAP"}; const char *q = drum_name(i); int32_t on = d[6] >> i & 1, k; CELL;
            box(x, y, 26, 48, 5, on ? 0xffffffu : i == d[83] ? c : 0x4a4060u); for (k = 0; k < 4 && q[k]; k++) t[k] = q[k]; t[k] = 0; if (i == 3 || i == 14 || (i == 11 && t[0] == 'L')) cat(t, S4[i]); mid(&F_XS, x + 13, y + 17, t, on || i == d[83] ? C_INK : 0xffffffu); }
        else { mid(&F_MID, 120, 62, sound_name(sel, d[18 + sel] + 100 * d[111]), 0xffffff); face(d[18 + sel] >> 2, 100, 100, 2); if (d[87] >= 0) cat(t, "yours"); else cat(num(t, d[109]), " of 64 kept"); mid(&F_SM, 120, 152, t, d[87] >= 0 ? c : 0xcfc6ddu); }
        for (i = 0; i < 4; i++) if (p == EP_KIT && i == 3) cat(val[3], d[119] ? CAST[((d[119] - 1) >> 1) % NF].name : "OWN"); else sign_(val[i], p == EP_KIT && !i && tc ? d[120] : d[116 + i]);
    }
    if (p != EP_ENV && peek() > 0) page_held(peek()); else for (i = 0; i < 4; i++) knob_box(i, lab[i], val[i], c);
    up_ = 14; message(now); up_ = 0;
}
static void draw_two(void)                                 /* the next two strips; a new picture starts every 40 ms at most */
{
    uint32_t now = plat_ms(), i; static uint32_t t0;
    if (part == 0) { const int *e; float dt = (float)(int32_t)(now - pic_t) * .001f; if (now - pic_t < 40u) return; e = hp_disp(); for (i = 0; i < 143u; i++) d[i] = e[i]; if (dt > .1f) dt = .1f; pic_t = t0 = now; picture_set(now, dt);
        if (d[3] == 4 && d[80] == EP_ENV) env_set(12, 72, 216, 100); else if (d[31] == 32) env_set(76, 60, 152, 66); }
    for (i = 0; i < 2u; i++) {
        cvs = strip[sbuf]; sy0 = part * SH; sy1 = sy0 + SH; picture_strip();
        if (d[3] == 1) page_setup(); else { if (d[3] == 2) page_shelf(t0); else if (d[3] == 3) page_keep(t0); else if (d[3] == 4) page_edit(t0); else page_main(t0); key_sign(); }
        if (d[3] > 0 && d[3] < 5) { static const uint8_t OPEN[5] = {0, 5, 7, 11, 9}; const char *s = P_BTN[OPEN[d[3]]]; cap(233 - text_wide(&F_SM, s) / 2 - 7, 4, s); }      /* the button that opens this page */
        lcd_sync(); lcd_blit(0, (uint32_t)sy0, 240, SH, cvs); sbuf ^= 1u; part = (uint8_t)((part + 1) % 6);
    }
    if (!part) { frames++; if (now - fps_t >= 1000u) { fps = frames * 1000u / (now - fps_t); frames = 0; fps_t = now; } }
}

/* ---- the start: Hidden Forest's leaf, then the name and the seven heads, a good second each. The leaf is up while everything starts,
 * and any button, key or knob goes straight on. (The platform's own first screen cuts big letters in half) */
static uint8_t intro; static uint32_t intro_t;             /* 1 the leaf, 2 the name, 0 done */
static void intro_draw(int32_t leaf)
{
    int32_t i, k; for (k = 0; k < 6; k++) {
        cvs = strip[sbuf]; sy0 = k * SH; sy1 = sy0 + SH;
#ifdef LOGO_FIRST
        if (leaf) { uint16_t c[sizeof LOGO_RGB / sizeof *LOGO_RGB]; int32_t x0 = (240 - LOGO_W) / 2, y0 = (240 - LOGO_H) / 2, y; for (i = 0; i < (int32_t)(sizeof c / sizeof *c); i++) c[i] = px_of(LOGO_RGB[i]);
            rect(0, sy0, 240, SH, LOGO_BACK); for (y = sy0 > y0 ? sy0 : y0; y < sy1 && y < y0 + LOGO_H; y++) for (i = 0; i < LOGO_W; i++) cvs[(y - sy0) * 240 + x0 + i] = c[LOGO_PX[(y - y0) * LOGO_W + i]]; }
        else
#endif
        { rect(0, sy0, 240, SH, CAST[0].back); mid(&F_BIG, 120, 74, APP_NAME, CAST[0].acc); for (i = 0; i < NF; i++) face(i, 120 - (NF * 30 - 4) / 2 + i * 30, 132, 1); }
        lcd_sync(); lcd_blit(0, (uint32_t)sy0, 240, SH, cvs); sbuf ^= 1u; }
    lcd_sync(); (void)leaf;
}
static int intro_on(void)
{
    uint32_t now = plat_ms(); if (!intro) return 0; if (in.btn || in.keys || in.turns) { intro = 0; return 0; }
    if (now - intro_t < (intro == 1 ? 1100u : 1300u)) return 1; intro_t = now; if (intro == 1) { intro = 2; intro_draw(0); return 1; } intro = 0; return 0;
}

/* ---------------------------------------------------------------- the lights: lit is on, a slow blink says "press me", dim is there to be pressed */
static void lights(void)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS; const int *e = hp_disp(); uint32_t now = plat_ms(), lit = (uint32_t)e[4], glow = (uint32_t)e[5], keys = 0, dim = 0, i, on = now % 900u < 450u;
    for (i = 0; i < 16u; i++) { if (e[6] >> i & 1) keys |= 1u << WK[i]; else if (e[7] >> i & 1) dim |= 1u << WK[i]; }
    for (i = 0; i < 11u; i++) { if (e[42] >> i & 1 || (e[137] >> i & 1 && now % 300u < 150u)) keys |= 1u << BK[i];      /* one that waits for its turn winks fast */
        else if (e[0] && e[3] == 0 && !e[136]) dim |= 1u << BK[i]; }
    if (glow) lit = on ? lit | glow : lit & ~glow;
    if (lit >> B_PLAY & 1u && e[0]) lit |= LED_PLAY_GREEN;
    plat_lights(lit, keys, ((1u << NB) - 1u) & ~lit, dim, 1);
}

/* ---------------------------------------------------------------- the platform's calls */
void app_init(void)
{
    hp_stop(); q_out = q_in; hp_init(44100.0f, plat_ticks24() | 1u); hp_restore(); plat_cpu2_set(1);
}
void app_ui_init(void) { intro_t = plat_ms(); in.btn = 0; pic_t = plat_ms() - 1000u; part = 0; }
void app_splash(void)
{
#ifdef LOGO_FIRST
    intro = 1;
#else
    intro = 2;
#endif
    intro_draw(intro == 1);
}
void app_input_only(void) { input(); }
void app_frame(void) { input(); lights(); if (!intro_on()) draw_two(); }
void app_loop(void) { hp_work(plat_ms()); }
void app_say(const char *a, const char *b)
{
    int i; for (i = 0; i < 23 && a && a[i]; i++) note_a[i] = a[i] >= 'a' && a[i] <= 'z' ? (char)(a[i] - 32) : a[i]; note_a[i] = 0;
    for (i = 0; i < 23 && b && b[i]; i++) note_b[i] = b[i]; note_b[i] = 0; note_until = plat_ms() + 1300u;
}
#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    static const struct { const char *n; int i; } T[] = {{"playing", 0}, {"step", 1}, {"sel", 2}, {"page", 3}, {"lit", 4}, {"glow", 5}, {"tempo", 27}, {"key", 28}, {"maj", 29}, {"groove", 30}, {"msg", 31}, {"energy", 23}, {"clips", 51}, {"perf", 52}, {"offer", 35}, {"full", 47}, {"clip", 39}, {"any", 46}, {"face", 59}, {"shelf", 61}, {"nclips", 62}, {"edit", 80}, {"scale", 110}, {"reverb", 122}, {"octave", 124}, {"little", 136}};
    const int *e = hp_disp(); uint32_t i; if (!strcmp(what, "layers")) { *got = 0; for (i = 0; i < 5u; i++) if ((e[13 + i] & 3) == 1) *got |= 1 << i; return 1; }
    if (!strcmp(what, "unsaved")) { *got = hp_unsaved(); return 1; } if (!strcmp(what, "fps")) { *got = (int)fps; return 1; }
    for (i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(what, T[i].n)) { *got = T[i].i == 39 ? (int8_t)(e[39] & 255) : e[T[i].i]; return 1; }
    return 0;
}
#endif
