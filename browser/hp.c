/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Vibe Zoo: the animals' loops, playing along, clips and lights. The page (or, later, the FM-1) gives it buttons, keys and
 * knobs, asks for audio, and reads back what to light and draw. */
#include "dsp.h"
#ifdef __wasm__
#define EX(n) __attribute__((export_name(#n)))
#else
#define EX(n)
#include <string.h>
#endif
#ifdef __wasm__
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
#endif

enum { L_DRUM, L_BASS, L_CHORD, L_LEAD, L_CANDY, NL };
enum { B_DRUM, B_BASS, B_CHORD, B_LEAD, B_CANDY, B_SETUP, B_HOME, B_CLIPS, B_TRACK, B_STEPS, B_PLAY, B_KEEP, B_SHORT, B_LONG, NB };
enum { E_NEW, E_GROOVE, E_CHAR, E_K1, E_K2, E_K3, E_K4 };
enum { M_STUT, M_ROLL, M_TAPE, M_BUILD, M_DROP, M_LOW, M_HIGH, M_ECHO, M_FILL, M_NOKICK, M_SIG, NM };
enum { P_MAIN, P_SETUP, P_SHELF, P_KEEP, P_EDIT };
enum { MSG_NONE, MSG_SPEED, MSG_SAVED, MSG_FULL, MSG_LEN, MSG_SOUND, MSG_ADDED, MSG_LATER, MSG_KNOB, MSG_GROOVE, MSG_NEW, MSG_VARY, MSG_BACK, MSG_REPLACED, MSG_KEY, MSG_LEVEL, MSG_PICK, MSG_BUSY, MSG_CHAR, MSG_WHO, MSG_UNDO, MSG_OWN, MSG_SCALE, MSG_CHORDS, MSG_SWAP, MSG_EDIT, MSG_LKEY, MSG_FULLSTEPS, MSG_RIFF, MSG_SNARE, MSG_REVERB, MSG_OCT, MSG_ENV, MSG_LAYER, MSG_FXT, MSG_FXS, MSG_LITTLE, MSG_COMES, MSG_CANCEL, MSG_MIX, MSG_DLY, MSG_DLYT, MSG_REV, MSG_ROCT };      /* NEW, VARY and BACK: layer 5 is all of them; FXT, FXS: an effect's timing and its strength */
#define F_ABS 1                                  /* deg counts from the key, not the chord (a note somebody played) */
#define F_CHORD 2                                /* the whole chord */
#define F_FX 4                                   /* a sound effect, deg says which */
#define F_SNAP 8                                 /* moved to the nearest note of the chord */
#define F_HID 16                                 /* written but silent: a busier or simpler turn put it aside */
#define F_ADD 32                                 /* a turn for busier wrote it, th says which turn */
#define F_CUT 64                                 /* a turn for simpler takes it out, th says which turn */
#define F_SLIDE 128                              /* slides into the next note (303 sounds) */
#define NS 64
#define NP 4
typedef struct { i8 deg; u8 vel, len, fl, th; } ev_t;               /* len in quarter steps; th: ENERGY it needs */
typedef struct { ev_t e[NS][NP]; } mel_t;
typedef struct { u8 v[ND][NS], th[ND][NS]; } kit_t;
typedef struct {
    kit_t k; mel_t m[4]; u8 len[NL], has[NL], mute[NL], patch[NL], prog[4], knob[4];
    u16 dmute; u8 key, maj; u16 bpm; u16 who;                       /* who: three bits a layer, which animal plays it. Tusk is 0 */
    /* loops saved by the first version end here; anything new goes at the end and reads as 0 */
    u8 face, hand, lkey[NL], pump;                                    /* the animal on screen; layers whose sound was picked by hand; a layer's own key; pump: the bass is 1 the off-beat line, 2 the pumping one */
    i8 snd[4][8], ktw[ND][4]; u8 ksw[ND]; struct { u8 l, s, what; i8 v; } lk[48];      /* edited sounds and drums, settings of single steps */
    u8 was; i8 wsnd[8]; u8 ech, rsz, own; i8 oct[4]; u8 ed, full[NL], sty, bank, k0[4]; i8 env[4][5], wenv[5]; u8 neat;                                       /* neat: instruments whose notes make room for each other (neat_r), a bit each; loops from before have none and sound as they did. was: the bass sound to go back to after an off-beat line. ech: how much echo, plus one, from the groove. rsz: reverb size in tens of a percent, 0 is 50%. ed: layers with something put in by hand. bank: instruments with the second set of sounds, bass 1, chords 2, lead 4, candy 8; 16: techno's odd drums replaced, by metal, or with 32 as well by wood blocks and soft snares; 64: ENERGY all the way down leaves kick and snare. sty: chords (1) and lead (2) in the animal's own shape, and (4, 8) with its newer sounds. full: how long a layer has been so far, 0 if never changed. own: layers whose length was set by hand, a bit each. oct: how far the white keys are shifted for each instrument */
} loop_t;
#define OLDL ((int)__builtin_offsetof(loop_t, face))
typedef struct { float at; u8 type, a, b, c; } evt_t;                /* in a bar: 0..16 */
enum { V_NOTE, V_KNOB, V_MOVE, V_MUTE, V_DMUTE, V_FX, V_MIX };      /* V_FX: a: which effect, b: its timing + 8, c: its strength in %. A clip that has none plays them as they always were */
#define NEV 96
typedef struct { loop_t l; u16 ne, moves; evt_t e[NEV]; } bar_t;
#define NCLIP 48                                 /* 16 to an animal's shelf, 48 in all */
typedef struct { u8 used, bars, perf, rsv, pos, face, r[2]; bar_t b[4]; } clip_t;       /* rsv: length in steps; pos: place on the animal's shelf */
static struct { u32 magic; loop_t cur; u8 groove, sel, stored, bpmset, keyset, little, r[2]; } S;      /* little: little hands mode, the black keys play notes. 0: nobody has chosen yet, which is on; 1 on, 2 off */
#define LITTLE (S.little ? S.little != 2 : !little_tests)
static u8 little_tests;                            /* for the tests: off until chosen */
static clip_t clips[NCLIP];                         /* in a browser they all fit in memory; the FM-1 keeps them packed (pack_clip) */
static loop_t nx; static u8 pend[NL], pend_any, pprog;              /* what comes in at the next bar */
typedef struct { kit_t k; u8 ed, full, bank, soft; } hk_t; typedef struct { mel_t m; u8 prog[4], pump, ed, full, sty, bank, len, neat, soft; } hm_t;
#define NH 12
static hk_t hd[NH]; static hm_t hm[4][NH]; static u8 hn[NL], hw[NL];
static u32 hist_s[NL][NH], hseq; static u32 hlost; static u8 hist_none[NL][NH], hjoin;      /* for each: the number of the change it belongs to, and that the layer was not there. hseq: the change being made; hjoin: more than one layer changes at once, as one change */

static u32 rs = 0x9E3779B9u;
static u32 rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static int ri(int n) { return (int)((rnd() >> 8) % (u32)n); }
static int chance(int pct) { return ri(100) < pct; }

#include "cast.h"
/* Two spare bits of hand (26 December): the drums, or the candy, have the softer sounds: techno's hats without metal and its low candy, quieter hats
 * for Stretch and Leroy. Loops from before have neither and keep every sound they had */
#define SOFT(l) ((l) == 0 ? 32 : (l) == 4 ? 64 : 0)
#define SOFTS 96
static void soft_to(u8 *hand, int l, int from) { *hand = (u8)((*hand & ~SOFT(l)) | (from & SOFT(l))); }
#define DRB 112                                  /* the bits of bank that are about the drums */
static int who_of(const loop_t *l, int i) { return l->who >> (i * 3) & 7; }
static void who_set(loop_t *l, int i, int f) { l->who = (u16)((l->who & ~(7 << (i * 3))) | f << (i * 3)); }
static int mood;                                  /* 0 the whole pattern list, 1 or 2 one half of it */
/* Leroy's hooks are two bars long, so that they stick: each of the leads in the cast and the bar that answers it. They come round the same every time */
static const char *const REPLY[10] = {"7..7..9.7.......", "9.7...6.....4...", "4.4...7..9......", "7.9.7...4.......", "..4.7.6.....4...",
    "7..79..7...4....", "4..4.6..4.......", "7.....9.7.......", "7.7...4.........", "...4.7.6..9.7..."};
static const char *reply_bar(const char *a) { int i; for (i = 0; i < 10; i++) if (STYLE[C_LEROY].lead.s[i] == a) return REPLY[i]; return 0; }
static const char *pick(const pl_t *p, int half) { int n = p->n; if (half && n > 1) { n /= 2; return p->s[ri(n) + (mood == 2 ? n : mood ? 0 : ri(2) * n)]; } return p->s[ri(n)]; }

/* ================================================================ Tusk's patterns, written by hand
 * drums: 1-9 is how hard, letters a-i the same but only once ENERGY is up */
static const char *const HATS[] = {"5.7.5.7.5.7.5.7.", "4364436443644364", ".5.4.5.4.5.4.5.6", "6..56..56..56.5.", "..5...5...5...56", "53.553.553.553.5"};
static const char *const OPENS[] = {"..8...8...8...8.", "..8...8...8...8.", "..8...8...8..68.", "..7...8...7...8b"};
static const char *const CLAPS[] = {"....9.......9...", "....9.......9...", "....9.......9..c", "....9..3....9...", "....9.......9.4."};
static const char *const SHAKES[] = {"3264326432643264", "c.5c..5c..5c..5c", "..5.3.5...5.3.5.", "4b5b4b5b4b5b4b5b"};
static const char *const TAMBS[] = {"....6.......6...", "..6...6...6...6.", "c.4c..4c..4c..4c", "..5..5....5..5.."};
static const char *const CONGA[] = {"...5..7....5..6.", "..6..6....6..6.6", "6..5..6...5.6...", "...6.6.....6.64.", ".5.....6.5....6."};
static const char *const CONGL[] = {".......7......5.", "......7........6", "...6......6.....", "7.........7..5..", "....5......6...."};
static const char *const RIMS[] = {"...6..6....6....", "..6..6..6..6....", "......6..6....6.", "...6......6..6..", "6..6..6...6..6.."};
static const char *const BELLS[] = {"6..6..6...6.6...", "..5.5..5..5.5..5", "......6.......6."};
static const char *const SNAPS[] = {"....7.......7...", "............7..5", "....5..5....5..."};
/* bass, lead: digits are steps of the scale up from the chord (bass) or the key (lead); o is the octave, - holds */
static const char *const BASS[] = {
    "..0-..0-..0-..o.", "0-.0..0..0-..46.", "0..0..o...0.6.4.", "..00..0...00..6.", "0-..0.o.0-..6.o.", "0--..0..6-..4...",
    "..0..00...0.o..6", "0.o.0.o.0.o.6.4.", "0-.0-..0.4-..6-.", "..0-.0..o-..6-4-", "0...0..0..0.6.o.", ".0-..0-..0-.4.6."};
static const char *const CHORDS[] = {
    "x..x..x...x..x..", "..x-..x-..x-..x-", "x--x--x---x-x---", "...x..x....x..x.", "x-.x-.x-..x-..x-", "..x..x....x..x..",
    "x-----..x..x..x-", "....x-..x..x..x.", "x..x..x..x..x-x-", "..x-.x-...x-.x-x", "x---------..x-x-"};
static const char *const LEADS[] = {
    "....4..3..2.....", "..6.6...4.......", "......2..3..4...", "0..0....6..0....", "..4...4..6......", "7.....6.4.......",
    "...2..3.....2...", "..7..7....6.....", "......6.7.......", "4..4..4.....3...", "..0...3.2.......", "0.....2..0......"};
static const char *const CHOPS[] = {"......4.........", "..........4..4..", "...0............", "......2.....2...", "............7...", "..4............."};
static const i8 PR4[][4] = {{0, 5, 2, 6}, {0, 3, 5, 6}, {0, 0, 3, 4}, {0, 6, 5, 6}, {0, 2, 3, 5}, {0, 5, 3, 4}, {5, 6, 0, 0}, {0, 3, 0, 6}, {3, 0, 5, 4}, {0, 4, 5, 3}};
#define N(a) ((int)(sizeof(a) / sizeof *(a)))

static void lane(kit_t *k, int d, const char *s, int from, int to)
{
    int i; for (i = from; i < to; i++) { char c = s[i & 15]; k->v[d][i] = c >= '1' && c <= '9' ? (u8)(20 + (c - '0') * 11) : c >= 'a' && c <= 'i' ? (u8)(20 + (c - 'a' + 3) * 11) : 0; k->th[d][i] = c >= 'a' ? (u8)(56 + ri(40)) : 0; }
}
static void extras(kit_t *k)                      /* more hits as ENERGY goes up */
{
    int i; for (i = 0; i < NS; i++) {
        if (!k->v[D_HAT][i]) { k->v[D_HAT][i] = (u8)(34 + ri(20)); k->th[D_HAT][i] = (u8)(52 + ri(50)); }
        if ((i & 3) == 2 && !k->v[D_RIDE][i]) { k->v[D_RIDE][i] = 76; k->th[D_RIDE][i] = 88; }
        if (!k->v[D_SHAKE][i]) { k->v[D_SHAKE][i] = (u8)((i & 3) == 2 ? 66 : 40); k->th[D_SHAKE][i] = 72; }
        if ((i & 15) == 14 && !k->v[D_KICK][i]) { k->v[D_KICK][i] = 78; k->th[D_KICK][i] = 100; }
    }
}
static void fills(kit_t *k)
{
    int a = ri(3), i;
    if (a == 0) { k->v[D_CLAP][30] = 80; k->v[D_CLAP][31] = 60; } else if (a == 1) { k->v[D_CONGLO][29] = 90; k->v[D_CONGA][30] = 84; k->v[D_CONGA][31] = 96; } else k->v[D_TOM][30] = 90;
    for (i = 56; i < 64; i++) if ((a != 1 || i > 58) && (i & 1 || i > 60)) { int d = a == 0 ? D_SNARE : a == 1 ? D_TOM : D_SNAP; k->v[d][i] = (u8)(46 + (i - 56) * 9); k->th[d][i] = 0; }
}
static int layer_perc(int which) { static const u8 D[] = {D_CONGA, D_RIM, D_BELL, D_TAMB, D_SHAKE, D_SNAP}; return D[which % 6]; }
static void clear_lane(kit_t *k, int d) { memset(k->v[d], 0, NS); memset(k->th[d], 0, NS); }
static void perc(kit_t *k, int d)
{
    switch (d) {
    case D_CONGA: { int p = ri(N(CONGA)); lane(k, D_CONGA, CONGA[p], 0, NS); lane(k, D_CONGLO, CONGL[ri(N(CONGL))], 0, NS); break; }
    case D_RIM: lane(k, d, RIMS[ri(N(RIMS))], 0, NS); break;
    case D_BELL: lane(k, d, BELLS[ri(N(BELLS))], 0, NS); break;
    case D_TAMB: lane(k, d, TAMBS[ri(N(TAMBS))], 0, NS); break;
    case D_SHAKE: lane(k, d, SHAKES[ri(N(SHAKES))], 0, NS); break;
    default: lane(k, d, SNAPS[ri(N(SNAPS))], 0, NS);
    }
}
static void no_double(kit_t *k) { int i; for (i = 0; i < NS; i++) if (k->v[D_OPEN][i] && !k->th[D_OPEN][i]) k->v[D_HAT][i] = 0; }
static void clap_lane(kit_t *k, int f, int from)    /* clap or snare. Sssven is all or nothing: a steady backbeat on the driving side, none on the minimal one, and nothing else that sounds like a stray one */
{
    const style_t *y = &STYLE[f]; const char *s = pick(&y->clap, y->half); int both; if (f != C_SSSVEN) { lane(k, y->clapd, s, from, NS); return; }
    clear_lane(k, D_SNARE); clear_lane(k, D_CLAP); clear_lane(k, D_RIM); clear_lane(k, D_SNAP); if (mood != 2) return; both = chance(45); lane(k, D_SNARE, s, from, NS); if (both) lane(k, D_CLAP, "....6.......6...", from, NS);
}
static int snare_in(const kit_t *k) { int i; for (i = 0; i < NS; i++) if ((k->v[D_SNARE][i] && !k->th[D_SNARE][i]) || (k->v[D_CLAP][i] && !k->th[D_CLAP][i])) return 1; return 0; }
static int backbeat(const kit_t *k) { int i; for (i = 4; i < NS; i += 8) if (!k->v[D_SNARE][i] && !k->v[D_CLAP][i]) return 0; return 1; }
static void little_fill(kit_t *k)                  /* techno: a few soft taps before bar 1 comes round, never on the kick or the snare, and only in the busier versions */
{
    static const u8 F[4][4] = {{58, 61, 63, 0}, {57, 59, 62, 0}, {59, 62, 63, 0}, {54, 57, 61, 0}}; const u8 *p = F[ri(4)]; int i, half = chance(40);
    for (i = 0; i < 3; i++) { int d = mood == 2 && i ? D_TOM : i & 1 ? D_CONGLO : D_CONGA, t = p[i]; if (!k->v[d][t]) { k->v[d][t] = (u8)(56 + i * 8); k->th[d][t] = 45; } if (half && t > 57 && !k->v[d][t - 32]) { k->v[d][t - 32] = (u8)(48 + i * 6); k->th[d][t - 32] = 60; } }
}
static void hands(kit_t *k, int i) { static const u8 D[3] = {D_CONGA, D_CONGLO, D_SNAP}; int j; for (j = 0; j < NPERC; j++) clear_lane(k, STYLE[C_TOCO].pd[j]); clear_lane(k, D_SHAKE); for (j = 0; j < 4; j++) lane(k, j < 3 ? D[j] : HANDS[i].d, HANDS[i].p[j], 0, NS); }
static void gen_drums_as(kit_t *k, int f)           /* the others' drums, from their pattern lists */
{
    const style_t *y = &STYLE[f]; int i, n, a, on = 0; memset(k, 0, sizeof *k);
    if (y->half && !mood) mood = f == C_SSSVEN ? 1 : 1 + ri(2);
    lane(k, D_KICK, pick(&y->kick, y->half), 0, NS); clap_lane(k, f, 0); lane(k, D_OPEN, pick(&y->open, y->half), 0, NS); lane(k, D_HAT, pick(&y->hat, y->half), 0, NS);
    n = y->minp + ri(2); if (f == C_TOCO) { hands(k, ri(8)); n = 0; } while (n > 0) { a = ri(NPERC); if (on >> a & 1) continue; on |= 1 << a; n--; if (f == C_SSSVEN && mood != 2 && y->pd[a] == D_TOM) continue; lane(k, y->pd[a], pick(&y->pc[a], y->half), 0, NS); }
    no_double(k);
    if (f == C_SSSVEN) little_fill(k);
    else if (f == C_SQUELCH) { k->v[D_CLAP][30] = 74; for (i = 58; i < 64; i++) k->v[D_SNARE][i] = (u8)(38 + (i - 58) * 13); }
    else if (f == C_STRETCH) { k->v[D_TOM][30] = 88; for (i = 58; i < 64; i++) if (i != 61) k->v[i & 1 ? D_SNARE : D_TOM][i] = (u8)(56 + (i - 58) * 10); }
    else if (f == C_TOCO) { k->v[D_CONGLO][29] = 84; k->v[D_CONGA][31] = 70; k->v[D_SNAP][43] = 62; k->v[D_CONGLO][61] = 92; k->v[D_CONGA][62] = 86; k->v[D_CONGLO][63] = 104; }      /* the hands answer themselves, once in four bars */
    else fills(k);
    extras(k); no_double(k); k->v[D_CRASH][0] = 0;
}
static void vary_drums_as(kit_t *k, int f)
{
    const style_t *y = &STYLE[f]; int w = ri(6), i, a, on = -1, tries = 12; if (y->half && !mood) mood = f == C_SSSVEN ? 1 : 1 + ri(2);
    if (w == 0) lane(k, D_HAT, pick(&y->hat, y->half), 0, NS); else if (w == 1) clap_lane(k, f, 0); else if (w == 2 && f != C_SSSVEN) lane(k, D_KICK, pick(&y->kick, y->half), 0, NS);
    else if (f == C_TOCO) hands(k, ri(8)); else { while (tries-- && on < 0) { a = ri(NPERC); for (i = 0; i < 16; i++) if (k->v[y->pd[a]][i] && !k->th[y->pd[a]][i]) on = y->pd[a]; } if (on >= 0) clear_lane(k, on); a = ri(NPERC); if (f == C_SSSVEN) { if (mood != 2 && y->pd[a] == D_TOM) a = 1; if (on == D_CONGA || on == D_CONGLO || on == D_TOM) little_fill(k); } lane(k, y->pd[a], pick(&y->pc[a], y->half), 0, NS); }
    if (f == C_SSSVEN) clap_lane(k, f, 0);
    extras(k); no_double(k);
}
static void gen_drums(kit_t *k)
{
    int a, b, i; memset(k, 0, sizeof *k);
    lane(k, D_KICK, "9...9...9...9...", 0, NS);
    if (chance(18)) { k->v[D_KICK][31] = 74; k->v[D_KICK][63] = 74; }
    lane(k, D_CLAP, CLAPS[ri(N(CLAPS))], 0, NS); lane(k, D_OPEN, OPENS[ri(N(OPENS))], 0, NS); lane(k, D_HAT, HATS[ri(N(HATS))], 0, NS);
    a = ri(6); b = (a + 1 + ri(5)) % 6; perc(k, layer_perc(a)); if (chance(75)) perc(k, layer_perc(b));
    for (i = 0; i < NS; i++) if (k->v[D_OPEN][i] && !k->th[D_OPEN][i]) { k->v[D_HAT][i] = 0; }
    fills(k); extras(k); for (i = 0; i < NS; i++) if (k->v[D_OPEN][i] && !k->th[D_OPEN][i]) k->v[D_HAT][i] = 0;
    k->v[D_CRASH][0] = 0;
}
static void vary_drums(kit_t *k)
{
    int w = ri(5), i, a;
    if (w == 0) { lane(k, D_HAT, HATS[ri(N(HATS))], 0, NS); }
    else if (w == 1) { lane(k, D_CLAP, CLAPS[ri(N(CLAPS))], 0, NS); clear_lane(k, D_SNAP); if (chance(50)) perc(k, D_SNAP); }
    else { static const u8 P[] = {D_CONGA, D_RIM, D_BELL, D_TAMB, D_SHAKE}; int on = -1, tries = 8;
        while (tries--) { a = P[ri(5)]; for (i = 0; i < 16; i++) if (k->v[a][i] && !k->th[a][i]) on = a; if (on >= 0) break; }
        if (on >= 0) { clear_lane(k, on); if (on == D_CONGA) clear_lane(k, D_CONGLO); } perc(k, P[ri(5)]); }
    extras(k); for (i = 0; i < NS; i++) if (k->v[D_OPEN][i] && !k->th[D_OPEN][i]) k->v[D_HAT][i] = 0;
}
static void put(mel_t *m, int at, int deg, int vel, int len, int fl, int th)
{
    int i; for (i = 0; i < NP; i++) if (!m->e[at][i].vel) { ev_t *e = &m->e[at][i]; e->deg = (i8)deg; e->vel = (u8)vel; e->len = (u8)len; e->fl = (u8)fl; e->th = (u8)th; return; }
}
static void line(mel_t *m, const char *s, int from, int to, int shift, int fl, int base)
{
    int i, j; for (i = from; i < to; i++) { char c = s[i & 15]; int dg, len = 3;
        memset(m->e[i], 0, sizeof m->e[i]);
        if (c == '.' || c == '-' || c == '~') continue;
        dg = c == 'o' ? 7 : c == 'u' ? -3 : c == 'x' ? 0 : c - '0'; for (j = i + 1; j < to && (s[j & 15] == '-' || s[j & 15] == '~'); j++) len += 4;
        if (j < to && s[(j - 1) & 15] == '~') { put(m, i, dg + shift, base + ri(9), len + 2, fl | F_SLIDE, 0); continue; }
        put(m, i, dg + shift, base + ((i & 3) == 0 ? 14 : 0) + ri(9), len, fl | (fl & F_SNAP && (i & 3) ? 0 : 0), 0); }
}
static void gen_bass(mel_t *m)
{
    int a = ri(N(BASS)), b = ri(N(BASS)), i; memset(m, 0, sizeof *m);
    line(m, BASS[a], 0, 16, 0, 0, 92); line(m, BASS[a], 16, 24, 0, 0, 92); line(m, BASS[chance(65) ? b : a], 24, 32, 0, 0, 92);
    line(m, BASS[a], 32, 48, 0, 0, 92); line(m, BASS[a], 48, 56, 0, 0, 92); line(m, BASS[ri(N(BASS))], 56, 64, 0, 0, 92);
    for (i = 0; i < NS; i++) if (!m->e[i][0].vel && (i & 3) && chance(45)) put(m, i, chance(60) ? 0 : 7, 70, 2, 0, 58 + ri(60));
}
static const i8 PRN[8][4] = {{0, 0, 0, 0}, {0, 0, 3, 3}, {0, 0, 5, 5}, {0, 0, 5, 6}, {0, 0, 0, 6}, {0, 3, 0, 3}, {0, 0, 6, 5}, {5, 5, 0, 0}};      /* Tusk's new ideas: sit on a chord, then lean away from it */
static void gen_prog(u8 *p) { const i8 *q = PR4[ri(N(PR4))]; int i; for (i = 0; i < 4; i++) p[i] = (u8)q[i]; if (chance(30)) { p[2] = p[0]; p[3] = p[1]; } }
static void gen_chords(mel_t *m)
{
    int a = ri(N(CHORDS)), b = ri(N(CHORDS)), i; memset(m, 0, sizeof *m);
    line(m, CHORDS[a], 0, 24, 0, F_CHORD, 88); line(m, CHORDS[chance(55) ? b : a], 24, 32, 0, F_CHORD, 88);
    line(m, CHORDS[a], 32, 56, 0, F_CHORD, 88); line(m, CHORDS[b], 56, 64, 0, F_CHORD, 88);
    for (i = 0; i < NS; i++) if (!m->e[i][0].vel && chance(25)) put(m, i, 0, 62, 2, F_CHORD, 66 + ri(55));
}
/* What keeps a riff from sounding like an exercise: it stays on a few notes of the five note scale, and when it comes round again
 * one or two things about it have changed, never the whole of it. */
#define LEAD_FL(f) ((f) == C_TOCO ? F_SNAP : 0)       /* the montuno follows the chords; everyone else's hook stays put over them */
static int near_note(int l, int d)                   /* a neighbour in the five note scale; the bass only knows its root, the octave and the note below */
{
    static const i8 P[9] = {-1, 0, 2, 3, 4, 6, 7, 9, 10}, B[4] = {-1, 0, 0, 7}; int i; if (l == L_BASS) { i = B[ri(4)]; return i == d ? (d ? 0 : 7) : i; }
    for (i = 0; i < 8 && P[i] < d; i++) {} i += P[i] != d ? 0 : chance(50) ? 1 : -1; if (i < 1) i = 2; if (i > 7) i = 6; return P[i];
}
static void develop(mel_t *m, int l, int from, int to, int fl)      /* one small change between two steps */
{
    int on[16], n = 0, i, k; ev_t t; for (i = from; i < to && n < 16; i++) if (m->e[i][0].vel && !(m->e[i][0].fl & F_FX)) on[n++] = i;
    if (!n) { put(m, from + (ri(2) ? 6 : 3), l == L_CHORD ? 0 : l == L_BASS ? 0 : 7, 78, 3, fl, 0); return; }
    k = ri(l == L_CHORD ? 3 : 5); i = on[n - 1];
    if (k == 0 && n > 2) { memset(m->e[on[1 + ri(n - 1)]], 0, sizeof m->e[0]); return; }              /* leave one out */
    if (k <= 1) { int to_ = i + (chance(50) && i + 1 < to ? 1 : -1); if (to_ >= from && !m->e[to_][0].vel) { t = m->e[i][0]; memset(m->e[i], 0, sizeof m->e[0]); if (t.len > 7) t.len = 7; m->e[to_][0] = t; return; } }      /* late, or early */
    if (l == L_CHORD || k == 2) { for (k = to - 1; k > from && m->e[k][0].vel; k--) {} if (k > i + 1) k = i + 2 < to ? i + 2 : k; if (!m->e[k][0].vel) { t = m->e[i][0]; if (t.len > 3) t.len = 3; if (k > i && m->e[i][0].len > (k - i) * 4) m->e[i][0].len = (u8)((k - i) * 4 - 1); t.fl &= (u8)~F_SLIDE; t.vel = (u8)(t.vel * 4 / 5); m->e[k][0] = t; return; } }      /* say the last one again, softer */
    m->e[i][0].deg = (i8)near_note(l, m->e[i][0].deg);                                                /* end somewhere else */
}
static void feel(mel_t *m) { int i, w = (int)(rnd() >> 6); for (i = 0; i < NS; i++) if (m->e[i][0].vel) m->e[i][0].vel = (u8)((w >> (i & 15) & 1 ? 104 : i & 3 ? 88 : 80) + ri(9)); }      /* the weight is not on the beat */
static void hook(mel_t *m, const char *a, const char *b, int fl, int base) { int i; for (i = 0; i < NS; i += 32) { line(m, a, i, i + 16, 0, fl, base); line(m, b, i + 16, i + 32, 0, fl, base); } }
static void unfold(mel_t *m, const char *a, int l, int fl, int base)      /* a 4 bar line from a 1 bar riff: said, turned, said, turned another way */
{
    const char *b = l == L_LEAD ? reply_bar(a) : 0; memset(m, 0, sizeof *m); if (b) { hook(m, a, b, fl, base); return; }
    line(m, a, 0, NS, 0, fl, base); develop(m, l, 24, 32, fl); if (chance(35)) develop(m, l, 24, 32, fl); develop(m, l, 56, 64, fl); develop(m, l, 52, 64, fl);
}
static void roll(mel_t *m) { int i; for (i = 0; i < NS; i++) if (m->e[i][0].vel && !m->e[i][0].th) m->e[i][0].vel = (u8)(((i & 3) == 2 ? 116 : (i & 3) == 3 ? 92 : (i & 3) == 1 ? 78 : 100) + ri(7)); }      /* a rolling bass leans on the off-beat */
static void gen_lead(mel_t *m) { unfold(m, LEADS[ri(N(LEADS))], L_LEAD, 0, 84); feel(m); }
static void breath(mel_t *m) { if (chance(30)) put(m, 62, X_REV, 46, 1, F_FX, 0); }      /* noise is a rare thing: at most one short, soft breath into the top of a 4 bar loop. Length 1 marks the short one */
static void gen_candy(mel_t *m)
{
    int a = ri(N(CHOPS)), i, x; memset(m, 0, sizeof *m);
    line(m, CHOPS[a], 0, 16, 0, F_SNAP, 74);
    for (i = 16; i < 64; i++) if ((i & 31) < 16 && chance(80)) memcpy(m->e[i], m->e[i & 15], sizeof m->e[i]);
    { static const u8 X[] = {X_ZAP, X_BLIP, X_RIMECHO, X_CHIRP}; static const u8 AT[] = {13, 15, 7, 11, 27, 29}; x = X[ri(4)]; i = AT[ri(6)]; put(m, i, x, 80, 4, F_FX, 0); if (i + 32 < 64) put(m, i + 32, X[ri(4)], 80, 4, F_FX, 0); }
    breath(m);
}
/* A line played the 303 way. The same steps of every bar are hit hard, which opens the filter and shortens it; the rest stay well
 * under them. Between neighbouring notes some slide: the second is not struck again, the pitch and the filter just run on. */
static void acid(mel_t *m, int l)
{
    static const u16 AC[] = {0x4924, 0x2492, 0x8948, 0x9248, 0x4844, 0x2224, 0x8488, 0x5290}; int i, j, a = AC[ri(N(AC))], s = (int)(rnd() >> 8) & (int)(rnd() >> 8 | rnd() >> 9), any = 0;
    for (i = 0; i < 16; i++) any += m->e[i][0].vel && a >> i & 1; if (!any) for (i = 15, j = 0; i >= 0 && !j; i--) if (m->e[i][0].vel) { a |= 1 << i; j = 1; }
    for (i = 0; i < NS; i++) for (j = 0; j < NP; j++) { ev_t *e = &m->e[i][j]; if (!e->vel || e->fl & F_FX) continue; e->vel = (u8)(a >> (i & 15) & 1 ? 124 : 74 + ri(12));
        if (l != L_CHORD && s >> (i & 15) & 1 && (i & 15) < 15 && e->len <= 5 && m->e[i + 1][0].vel && m->e[i + 1][0].deg != e->deg && !(m->e[i + 1][0].fl & F_FX)) { e->fl |= F_SLIDE; e->len = 5; } }
}
static void gen_mel_as(int layer, mel_t *m, u8 *prog, int f)
{
    const style_t *y = &STYLE[f]; int i; if (y->half && !mood) mood = 1 + ri(2);
    if (layer == L_BASS) { unfold(m, pick(&y->bass, y->half), L_BASS, 0, 92); if (f == C_HUMPHREY || f == C_SSSVEN || f == C_TOCO) roll(m); if (f == C_SQUELCH) acid(m, layer); else for (i = 0; i < NS; i++) if (!m->e[i][0].vel && (i & 3) && chance(30)) put(m, i, 0, 62, 2, 0, 58 + ri(60)); }
    else if (layer == L_CHORD) { const i8 *q = (f == C_SSSVEN && mood == 2 ? PRD : PRX[f])[ri(8)]; unfold(m, pick(&y->chord, y->half), L_CHORD, F_CHORD, 88); if (f == C_SQUELCH) acid(m, layer); for (i = 0; i < 4; i++) prog[i] = (u8)q[i]; }
    else if (layer == L_LEAD) { unfold(m, pick(&y->lead, y->half), L_LEAD, LEAD_FL(f), 84); feel(m); if (f == C_SQUELCH) acid(m, layer); }
    else { static const u8 X[] = {X_ZAP, X_BLIP, X_RIMECHO, X_CHIRP}, AT[] = {13, 15, 7, 11, 27, 29}; int nx_ = f == C_HUMPHREY || f == C_TOCO || f == C_SSSVEN ? 3 : 4; memset(m, 0, sizeof *m);     /* the effects are Tusk's names for them; whoever plays the layer uses their own */
        line(m, pick(&y->chop, y->half), 0, 16, 0, F_SNAP, 74); for (i = 16; i < 64; i++) if ((i & 31) < 16 && chance(80)) memcpy(m->e[i], m->e[i & 15], sizeof m->e[i]);
        if (f == C_SQUELCH) { acid(m, layer); if (chance(35)) put(m, AT[ri(4)] + 32, X_ZAP, 84, 4, F_FX, 0); return; }      /* all of it is a 303, and now and then a filter opening wide */
        i = AT[ri(6)]; if ((f != C_HUMPHREY && f != C_TOCO && f != C_SSSVEN) || chance(50)) put(m, i, X[ri(nx_)], 84, 4, F_FX, 0); if (i + 32 < 64) put(m, i + 32, X[ri(nx_)], 84, 4, F_FX, 0); if (f != C_SSSVEN) breath(m); }      /* in techno a burst of noise can read as a snare */
}
/* The two basslines everyone knows: one note between the kicks, and the same note under the kick too, pumped hard. */
static const char *const PUMPS[2] = {"..0-..0-..0-..0-", "0-0-0-0-0-0-0-0-"};
static const u8 PUMP_SND[NC][2] = {{1, 0}, {1, 0}, {2, 22}, {2, 0}, {2, 34}, {2, 34}, {1, 20}};       /* which of the animal's basses, and how much longer it rings: ROUND SUB, FUZZ BASS, GROWLER, REESE, SQUARE 303, SYNTH FUNK, HIP SHAKER */
static void pump_line(mel_t *m, int kind) { memset(m, 0, sizeof *m); line(m, PUMPS[kind - 1], 0, NS, 0, 0, 104); }
static void pump_sound(loop_t *l) { int f = who_of(l, 1); if (l->hand & 2) return; l->was = l->patch[1] & 3; memcpy(l->wsnd, l->snd[0], 8); memcpy(l->wenv, l->env[0], 5); memset(l->env[0], 0, 5); l->patch[1] = (u8)((l->patch[1] & 0xFC) | PUMP_SND[f][0]); memset(l->snd[0], 0, 8); l->snd[0][5] = (i8)PUMP_SND[f][1]; }      /* unless the sound was picked by hand */
static void pump_set(loop_t *l, int kind) { int had = l->pump; l->pump = (u8)kind; if (kind && !had) pump_sound(l); else if (had && !kind && !(l->hand & 2)) { l->patch[1] = (u8)((l->patch[1] & 0xFC) | (l->was & 3)); memcpy(l->snd[0], l->wsnd, 8); memcpy(l->env[0], l->wenv, 5); } }
/* ENERGY is for the drums only. Riffs are written with some optional notes; this settles, once, which of them are in, */
#define RIFF_EN 40                               /* and how busy a new riff is */
static void settle(mel_t *m, int en)
{
    int i, j; for (i = 0; i < NS; i++) for (j = 0; j < NP; j++) { ev_t *e = &m->e[i][j]; if (e->th && !(e->fl & (F_ADD | F_CUT))) { if (e->th > en) memset(e, 0, sizeof *e); else e->th = 0; } }
}
static void settle_all(loop_t *l) { int i; for (i = 0; i < 4; i++) settle(&l->m[i], l->knob[0]); }
/* Not too many notes. How many a second an ear can follow does not change with the speed, so the faster the loop, the fewer in a bar.
 * Over the bass: at most 1350 / BPM in a bar (eleven at 125), of them 900 / BPM chords, 700 lead, 400 candy; with the bass 2300 / BPM. A 303 plays one note at a time and may run on: a third more. */
static float starts(const mel_t *m, int len) { int i, j, n = 0; for (i = 0; i < len; i++) for (j = 0; j < NP; j++) if (m->e[i][j].vel && !(m->e[i][j].fl & F_HID)) { if (!i || !m->e[i - 1][0].vel || !(m->e[i - 1][0].fl & F_SLIDE)) n++; break; }      /* a note another slides into is not struck */
    return (float)n * 16.f / (float)(len < 1 ? 1 : len); }
static int thin_one(mel_t *m, const mel_t *o)        /* one place in the bar less, in every bar, so it stays a riff: a weak one, close after another, or where the other part plays too */
{
    int i, j, b = -1, best = 1 << 30, v, n; for (i = 0; i < 16; i++) { for (v = n = j = 0; j < NS; j += 16) { const ev_t *e = &m->e[i + j][0]; if (!e->vel || e->fl & F_FX) continue; n++; v += e->vel + e->len * 2 - (m->e[(i + j + NS - 1) % NS][0].vel ? 40 : 0) - (o && o->e[i + j][0].vel ? 25 : 0) + ((i & 3) == 2 ? 15 : !i ? 25 : 0); }
        if (n && v / n + n * 6 < best) { best = v / n + n * 6; b = i; } }
    if (b < 0) return 0; for (j = 0; j < NS; j += 16) if (!(m->e[b + j][0].fl & F_FX)) { memset(m->e[b + j], 0, sizeof m->e[0]); if (b) m->e[b + j - 1][0].fl &= (u8)~F_SLIDE; } return 1;
}
static void thin(mel_t *const *m, const u8 *len, const u8 *has, int bpm, int only)      /* only: just that part may lose notes, the others were there first */
{
    static const float C[NL] = {0, 0, 900.f, 700.f, 400.f}; int k, l; float q = 1.f / (float)bpm;
    for (k = 0; k < 24; k++) { float n[NL] = {0}, top = 0, w = 0, over; int at = 0; for (l = 1; l < NL; l++) { if (has[l]) n[l] = starts(m[l - 1], len[l]); if (l > 1) top += n[l]; }
        over = top > 1350.f * q + .3f || top + n[1] > 2300.f * q + .3f;
        for (l = L_CHORD; l <= L_LEAD; l++) { float x = n[l] / (C[l] * q); if ((only && l != only) || n[l] < 3.f || (!over && n[l] <= C[l] * q + .3f)) continue; if (x > w) { w = x; at = l; } }
        if (!at || !thin_one(m[at - 1], has[5 - at] ? m[4 - at] : 0)) return; }
}
static void ease(kit_t *k, int en, int bpm, int f)      /* the same for the drums: at most 2200 / BPM hits of percussion in a bar, shakers and rides count half. A kind too many waits for more ENERGY */
{
    static const u8 P[8] = {D_RIDE, D_SHAKE, D_TAMB, D_RIM, D_CONGA, D_CONGLO, D_BELL, D_SNAP}; int c[8], i, t, all, b, w, on; float cap = 2200.f / (float)bpm + .5f;
    for (w = 0; w < 6; w++) { for (all = on = i = 0; i < 8; i++) { for (c[i] = t = 0; t < NS; t++) c[i] += k->v[P[i]][t] && k->th[P[i]][t] <= en; if (i < 2) c[i] /= 2; all += c[i]; on += c[i] > 7; }
        if ((float)all * .25f <= cap || on < 2) return;
        for (b = -1, i = 0; i < 8; i++) { if (c[i] < 8 || (f == C_TOCO && P[i] == D_CONGA)) continue; if (b < 0) { b = i; continue; } { int x = (float)(all - c[i]) * .25f <= cap, y = (float)(all - c[b]) * .25f <= cap; if (x != y ? x : x ? c[i] < c[b] : c[i] > c[b]) b = i; } }
        if (b < 0) return; for (t = 0; t < NS; t++) if (k->v[P[b]][t] && k->th[P[b]][t] <= en) k->th[P[b]][t] = (u8)(en + 14 > 120 ? 120 : en + 14); }
}
static void vary_mel(int layer, mel_t *m, int f)
{
    int i, j, n = 0, l_ = layer; mel_t t; const style_t *y = &STYLE[f];
    if (f && layer == L_CHORD) { const char *a = pick(&y->chord, y->half); int q = 8 + 16 * ri(2); line(m, a, q, q + 8, 0, F_CHORD, 88); line(m, a, q + 32, q + 40, 0, F_CHORD, 88); if (f == C_SQUELCH) acid(m, layer); return; }
    if (f && layer == L_CANDY) { gen_mel_as(layer, &t, 0, f); for (i = 0; i < NS; i++) if ((i & 15) >= 8) memcpy(m->e[i], t.e[i], sizeof t.e[i]); return; }
    if (layer == L_CHORD) { int a = ri(N(CHORDS)); if (chance(50)) { line(m, CHORDS[a], 8, 16, 0, F_CHORD, 88); line(m, CHORDS[a], 40, 48, 0, F_CHORD, 88); } else { line(m, CHORDS[a], 24, 32, 0, F_CHORD, 88); line(m, CHORDS[a], 56, 64, 0, F_CHORD, 88); } return; }
    if (layer == L_CANDY) { gen_candy(&t); for (i = 0; i < NS; i++) if ((i & 15) >= 8) memcpy(m->e[i], t.e[i], sizeof t.e[i]); return; }
    for (i = 0; i < 16 && n < 2; i++) { int s = ri(16); ev_t *e = &m->e[s][0]; if (!e->vel || e->th) continue; n++;
        if (layer == L_BASS) { int d = s ? near_note(l_, e->deg) : 0; for (j = s; j < NS; j += 16) if (m->e[j][0].vel) m->e[j][0].deg = (i8)d; }
        else { int d = near_note(l_, e->deg); for (j = s; j < NS; j += 16) if (m->e[j][0].vel) m->e[j][0].deg = (i8)d; } }
    if (layer == L_LEAD) { develop(m, layer, 24, 32, LEAD_FL(f)); develop(m, layer, 56, 64, LEAD_FL(f)); if (chance(50)) { j = ri(16); for (i = j; i < NS; i += 16) { int q = (i & ~15) | ((j + 3) & 15); if (m->e[i][0].vel && !m->e[q][0].vel) { m->e[q][0] = m->e[i][0]; m->e[q][0].len = 3; } } } return; }
    if (y->bass.n && chance(50)) { const char *a = pick(layer == L_BASS ? &y->bass : &y->lead, y->half); int o = 8 * ri(2) + 4, k; for (k = 0; k < 4; k++) line(m, a, k * 16 + o, k * 16 + o + 4, 0, layer == L_LEAD ? F_SNAP : 0, 88); if (f == C_SQUELCH) acid(m, layer); return; }
    if (chance(50)) { int a = ri(12), f = 8 * ri(2) + 4, k; for (k = 0; k < 4; k++) line(m, (layer == L_BASS ? BASS : LEADS)[a], k * 16 + f, k * 16 + f + 4, 0, layer == L_LEAD ? F_SNAP : 0, 88); }
}

/* ================================================================ playing */
static float st_len; static u32 st_at; static u8 st_mode; static float tape_v, tape_p;      /* stutter, tape stop and half speed */
static u8 mine[NM], sig_face;                       /* effects the player has switched on: they stay until switched off, over clips too */
static void do_move(int m, int on);
/* What an effect key can be set to. Timing: 0 is the usual, each step up is twice as fast or half as long, each step down the other way.
 * Strength: 10 to 100 %. set_*: what the player chose, which stays for the next time; cur_*: what plays, which can be a clip's */
#define ROLL_S 75                                   /* ROLL starts out fairly loud, not at its loudest */
static i8 set_t[NM], cur_t[NM]; static u8 set_s[NM] = {100, ROLL_S, 100, 100, 100, 100, 100, 100, 100, 100, 100}, cur_s[NM] = {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100};
static u8 roll_kept; static float roll_mid = -1.f;      /* roll_kept: the ROLL that is on comes from a clip made when it still repeated the whole mix, faster and faster; it plays as it was kept. roll_mid: the 32nd between two steps */
#define ROLL_NEW (1 << NM)                          /* in a bar's moves: its ROLL is the snare roll */
static u8 by_clip, fx_used; static u32 fx_down, fx_arm;      /* fx_down: the effect keys that are down; fx_arm: those of them whose effect was off: it starts when the finger lifts, and is only set up until then */
static u8 fx_at[NM] = {0, 3, 0, 1, 1, 1, 1, 0, 2, 0, 1};      /* when an effect starts, once the finger has lifted: 0 at once, 1 as the longest loop that is playing comes round, 2 in the bar before that, for that bar only, 3 with the next bar */
static i8 fx_held = -1; static u32 on_n[NM], on_c, fx_t;      /* fx_held: the effect key that is down; on_n: the order the player switched them on in, 0: a clip did */
static float halves(int v) { static const float H[9] = {8.f, 4.f, 2.f, 1.f, .5f, .25f, .125f, .0625f, .03125f}; return H[(v < -3 ? -3 : v > 5 ? 5 : v) + 3]; }
static float fxs(int m) { return (float)cur_s[m] * .01f; }
static u8 playing, page, held[NB], move_on[NM], move_want[NM], used_hold[NB], play_used, everplayed;
static double ph; static u32 stepn; static float sr_now; static i32 disp[143];
static u32 now_ms_f; static u32 btn_t[NB], key_t[16]; static double clockf;
static i32 msg, msg_a, msg_b; static u32 msg_t;
static float duck, buildp, lpc = 18000.f; static u8 building, drop_wait, sig_on;
static u8 drop_down, drop_reset, drop_out, drop_lv, drop_cl, drop_btn;      /* the parts, a bit each, that stay out: drop_out: what the player picks for the next one; drop_lv: the one that lands next; drop_cl: held out of the clip that plays; drop_btn: the instruments' buttons that are down for it */
static u32 drop_t;      /* DROP: a tap leaves the knobs; holding it a little longer, or picking parts, puts TONE, REVERB and the mixer back as it lands. drop_down: 1 held, 2 parts were picked, 0 not, or its strength was changed; drop_reset: 1 put them back, 2 not, the strength was changed */
#define HOLD_MS 350
static i32 clip_play = -1, clip_next = -1, clip_bar; static u16 clip_ev; static u8 clip_moves;
static i32 face_next = -1, bpm_to, glide_n; static u8 shelf_face, hush, kit_now = 255; static u32 solo_to, low_to; static float sigv, hushg = 1.f;
static bar_t live[4]; static u8 live_n;                                /* the last four whole bars */
static bar_t rec; static u8 rec_on; static bar_t kept[4]; static u8 kept_n, keep_pick; static u32 keep_t;
static clip_t store_wait; static u8 store_waiting;
/* the phrase being played, for ADD IT */
typedef struct { u32 at; i8 deg; u8 vel; u8 len; } pn_t;
#define NPN 128
static pn_t pn[NPN]; static int npn, plast_layer = -1; static u32 plast_end; static u8 offer; static u32 offer_t;
typedef struct { u8 down, queued, sound, hold; u32 step; int pi, ri; } kst_t; static kst_t ks[16];
#define CUR (S.cur)
static float bph; static void lk_set(int l, int s, int what, int v); static void taste(int l); static void kit_sync(void);
static void say(int m, int a, int b) { msg = m; msg_a = a; msg_b = b; msg_t = now_ms_f; }
static float swing(void) { return CUR.knob[2] * (1.f / 127.f) * .34f * STYLE[who_of(&CUR, 0)].swing; }
static float ev_at(u32 s) { return (float)s + (s & 1 ? swing() : 0.f); }
static const u8 SC[6][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 3, 5, 7, 8, 11}};     /* minor, major, dorian, phrygian, mixolydian, harmonic minor */
static u8 K_, J_;                                /* the key and scale in force: the song's, or a layer's own */
static void use_key(int l) { if (l && CUR.lkey[l]) { K_ = (u8)((CUR.lkey[l] - 1) % 12); J_ = (u8)((CUR.lkey[l] - 1) / 12); } else { K_ = CUR.key; J_ = CUR.maj; } }
static int semi(int deg) { int o = 0; while (deg < 0) { deg += 7; o--; } while (deg >= 7) { deg -= 7; o++; } return SC[J_][deg] + 12 * o; }
static int prog_bars(void) { int b = CUR.has[L_CHORD] ? CUR.len[L_CHORD] / 16 : 2; return b < 1 ? 1 : b; }
static int chord_at(u32 st) { return CUR.prog[(st / 16) % (u32)prog_bars()]; }
static int chord_for(int l, u32 st) { return chord_at(CUR.own >> l & 1 ? st % CUR.len[l] : st); }      /* a line cut to one bar stays on that bar's chord, so it truly repeats. Loops whose lengths nobody touched move with the chords, as they always did */
static int basekey(int layer)                       /* the lowest key note of a layer's range */
{
    static const u8 LO[NL] = {0, 33, 53, 60, 60}; int b = LO[layer]; use_key(layer); while (b % 12 != K_) b++; return b;
}
static int in_chord(int deg, int root) { int d = ((deg - root) % 7 + 7) % 7; return d == 0 || d == 2 || d == 4 || d == 6; }
static int snap(int deg, int root) { if (in_chord(deg, root)) return deg; return in_chord(deg - 1, root) ? deg - 1 : deg + 1; }
static int good(const loop_t *l) { int i, ok = l->bpm >= 60 && l->bpm <= 180 && l->key < 12 && l->maj < 6 && l->face < NC && l->pump < 3 && l->was < 4 && l->ech <= 128 && l->rsz <= 10 && l->ed < 32 && l->bank < 128 && l->neat < 32; for (i = 0; i < 4; i++) ok = ok && l->oct[i] >= -2 && l->oct[i] <= 2; for (i = 0; i < NL; i++) { int n = l->len[i]; ok = ok && (n == 4 || n == 8 || n == 16 || n == 32 || n == 64) && who_of(l, i) < NC && l->lkey[i] <= 24; } for (i = 0; i < 48; i++) if (l->lk[i].v && (l->lk[i].l >= NL || l->lk[i].s >= NS)) ok = 0; for (i = 0; i < ND; i++) if (l->ksw[i] > NC * 2) ok = 0; return ok; }
static int patch_of(int l) { return CUR.patch[l] & 3; }
static patch_t ep[4];
static float up(float v, float oct) { return v ? ex2(v * oct * (1.f / 64.f)) : 1.f; }
#define ACB(l) (8 << (l))                         /* in sty: this instrument has Squelch's third set, the one that is all 303 */
static int acidic(int l) { return l && CUR.sty & ACB(l) && who_of(&CUR, l) == C_SQUELCH; }
#define SHP(l) (CUR.sty >> ((l) - 2) & 1)            /* only for the chords and the lead */
static int newer(int l) { return (l == L_CHORD || l == L_LEAD) && CUR.sty >> l & 1 && who_of(&CUR, l) == C_SSSVEN && !patch_of(l); }
static const patch_t *second(int l) { int i = CUR.bank >> (l - 1) & 1 ? NEW2[who_of(&CUR, l)][l - 1][patch_of(l)] : 0; return i ? &PATCH2[i - 1] : 0; }
static int softc(int l) { return l == L_CANDY && CUR.hand & SOFT(L_CANDY) && who_of(&CUR, l) == C_SSSVEN; }
static int set_of(int l) { return softc(l) ? 96 : acidic(l) ? 32 : second(l) ? 128 : 64 * newer(l); }      /* which set of sounds, for your own patches */
static const patch_t *fac(int l) { const patch_t *q = second(l); return softc(l) ? &PATCH4[patch_of(l)] : acidic(l) ? &PATCH3[l - 1][patch_of(l)] : q ? q : newer(l) ? l == L_CHORD ? &DEEP_DUB : &HYPNO_PING : &PATCH[who_of(&CUR, l)][l - 1][patch_of(l)]; }
/* the envelope, turned by hand. env: hold (from 0), decay, sustain, release, and 1 once any of it was turned; the attack is snd[4], and
 * snd[5], LENGTH, moves decay, sustain and release together. Loops from before this have it at 0 and sound as they did */
static float hold_s(const i8 *e) { return e[0] > 0 ? .005f * ex2((float)e[0] * .125f) : 0; }
static void env_in(patch_t *p, const i8 *e, int at)
{
    p->hold = hold_s(e); p->d = clampf(p->d * up(e[1], 5.f), .01f, 5.f); p->fdec = clampf(p->fdec * up(e[1], 2.5f), .015f, 2.f);
    p->s = clampf(p->s + (float)e[2] * (1.f / 62.f), 0, 1.f); p->r = clampf(p->r * up(e[3], 5.f), .008f, 4.f); p->full = at > 0 || e[0] > 0 ? 1.f : .5f;
}
static const patch_t *fx_pt(int l)                  /* the noises have no key to let go of: decay, release and length all stretch or shorten them */
{
    static patch_t fp[4]; patch_t *p = &fp[l - 1]; const i8 *v = CUR.snd[l - 1], *e = CUR.env[l - 1]; if (l < 1 || !e[4]) return &FXP;
    *p = FXP; p->a = clampf(p->a * up(v[4], 9.f), .001f, 1.2f); p->hold = hold_s(e); p->slow = clampf(up(v[5], 1.6f) * up(e[1], 2.f) * up(e[3], 2.f), .15f, 3.f);
    if (e[2] < 0) { p->d = .25f * p->slow; p->s = clampf(1.f + (float)e[2] * (1.f / 62.f), 0, 1.f); } return p;
}
static const patch_t *pt(int l)                     /* the sound a layer plays: the factory one, or that with its eight knobs turned */
{
    const patch_t *b = fac(l); patch_t *p = &ep[l - 1]; const i8 *v = CUR.snd[l - 1], *e = CUR.env[l - 1]; int i, any = e[4]; float x;
    for (i = 0; i < 8; i++) any |= v[i]; if (!any) return b;
    *p = *b; p->trim = trim_of(b);
    p->cut *= up(v[0], 3.2f); p->q = clampf(p->q * up(v[1], 2.6f), .55f, 14.f); if (v[1] > 0) p->level *= up(v[1], -.4f); p->fenv = clampf(p->fenv + (float)v[2] * .055f, -1.f, 5.f);
    if (v[3] > 0) { p->wob = (float)v[3] * .032f; p->vib += (float)v[3] * .25f; } else if (v[3]) p->vib *= (float)(64 + v[3]) * (1.f / 64.f);
    p->a = clampf(p->a * up(v[4], e[4] ? 9.f : 7.f), .001f, 1.2f); p->d = clampf(p->d * up(v[5], 2.6f), .02f, 4.f); p->r = clampf(p->r * up(v[5], 2.2f), .015f, 2.f); p->s = clampf(p->s + (float)v[5] * .008f, 0, 1.f); p->fdec = clampf(p->fdec * up(v[5], 1.6f), .02f, 2.f);
    if (e[4]) env_in(p, e, v[4]);
    x = (float)v[6] * (1.f / 64.f); if (v[6]) switch (p->type) {
        case T_HARM: for (i = 1; i < 6; i++) p->h[i] = p->h[i] * up(v[6], .5f * (float)i) + (x > 0 ? x * .12f : 0); break;
        case T_FM: p->h[1] *= up(v[6], 2.2f); p->h[4] *= up(v[6], 1.5f); break;
        case T_SAW: p->h[3] = clampf(p->h[3] + x, 0, 1.f); p->h[1] *= up(v[6], 1.2f); break;
        case T_VOX: p->h[0] *= up(v[6], .7f); p->h[1] *= up(v[6], .9f); break;
        case T_ACID: case T_303: p->h[0] = clampf(p->h[0] + x, 0, 1.f); break;
        case T_WT: p->h[1] = clampf(p->h[1] + x * .7f, 0, 1.f); break;
        case T_PULSE: p->h[0] = clampf(p->h[0] + x * .35f, .04f, .5f); break; default: break; }
    if (v[7]) { p->drive *= up(v[7], 3.f); p->level *= up(v[7], v[7] > 0 ? -1.3f : -2.4f); }
    return p;
}
/* settings of single steps: how often it plays (what 0), how bright (1), a drum's pitch (2); for drums, what also says which */
static int lk_get(int l, int s, int what) { int i; for (i = 0; i < 48; i++) if (CUR.lk[i].v && CUR.lk[i].s == s && CUR.lk[i].l == l && CUR.lk[i].what == what) return CUR.lk[i].v; return 0; }
static void lk_set(int l, int s, int what, int v)
{
    int i, e = -1; for (i = 0; i < 48; i++) { if (CUR.lk[i].v && CUR.lk[i].s == s && CUR.lk[i].l == l && CUR.lk[i].what == what) { CUR.lk[i].v = (i8)v; if (!v) memset(&CUR.lk[i], 0, sizeof CUR.lk[i]); return; } if (!CUR.lk[i].v && e < 0) e = i; }
    if (!v) return; if (e < 0) { say(MSG_FULLSTEPS, 0, 0); return; } CUR.lk[e].l = (u8)l; CUR.lk[e].s = (u8)s; CUR.lk[e].what = (u8)what; CUR.lk[e].v = (i8)v;
}
/* a layer's own volume, 0..63, sits in the spare bits of its patch byte, so loops saved before it existed read as LV0 */
#define LV0 40
static int level_of(int l) { return ((CUR.patch[l] >> 2) + LV0) & 63; }
static void set_level_of(loop_t *q, int l, int v) { q->patch[l] = (u8)((q->patch[l] & 3) | (((v - LV0) & 63) << 2)); }
static void set_level(int l, int v) { set_level_of(&CUR, l, v); }
static float gain_of(int l) { float g = (float)level_of(l) * (1.f / LV0); return g * g; }
/* An instrument's own delay: how much of it goes into the echo, 0 to 100 %, in place of what its sound sends; and the echo's time in 16ths, one for all of them.
 * They are kept as settings of a step that no version ever asks for (what 15), so that they stay with the loop and its clips, and older versions pass over them */
#define DLY 15
static float step_samples(void);
static int dly_own(int l) { return lk_get(l, 0, DLY); }      /* + 1; 0: nobody set it */
#define REV 14                                   /* the same for the reverb */
static int rev_own(int l) { return lk_get(l, 0, REV); }
#define RIF 13                                   /* and how many octaves its whole riff is moved, for the notes as they are written: -2 to 2 */
static int riff_oct(int l) { return l ? lk_get(l, 0, RIF) : 0; }
static int note_up;                              /* semitones for the riff's note that is about to sound */
static int dly_time(void) { int t = lk_get(0, 1, DLY); if (t < 1 || t > 4) t = 3; return t == 4 && step_samples() * 4.f > (float)(DLN - 4) ? 3 : t; }      /* (a whole beat has room from 80 BPM up) */
/* The mixer: HIGH, MID and LOW of everything, 64 as it is, 0 gone. The player's, so they stay over new songs and clips; a kept performance has its own, which plays where the player left a band alone */
static u8 mix_on, eq[3] = {64, 64, 64}, eq_clip[3] = {64, 64, 64}, eq_mine;      /* mix_on: KNOB2 to KNOB4 are the mixer's */
static int eq_now(int b) { return eq_mine >> b & 1 ? eq[b] : eq_clip[b]; }
static void eq_keep(int stay) { int b; for (b = 0; b < 3; b++) { if (stay) eq[b] = (u8)eq_now(b); if (eq[b] != 64) eq_mine |= (u8)(1 << b); else eq_mine &= (u8)~(1 << b); eq_clip[b] = 64; } }      /* a clip ends; stay: what it had is the player's now */
static void eq_back(void) { memset(eq, 64, 3); eq_mine = 7; }      /* a DROP! whose key was held has landed: like TONE and REVERB, HIGH, MID and LOW are in the middle again, in some milliseconds, and over a clip they stay there. A clip's own DROP! does not do it, so clips sound as they did */
static int rev_size(void) { return CUR.rsz ? CUR.rsz * 10 : 50; }
static void keep_live(loop_t *l) { l->rsz = CUR.rsz; memcpy(l->oct, CUR.oct, 4); }      /* what belongs to the player and not to a loop */
static void knobs_from(loop_t *l, const u8 *k) { int i; for (i = 0; i < 4; i++) l->k0[i] = (u8)(k[i] + 1); }      /* where the knobs stood when the preset or clip was picked, plus one; 0 not known */
static void has_echo(loop_t *l) { if (!l->ech) l->ech = (u8)(l->knob[3] + 1); }      /* saved when one knob did echo and reverb together */
static float LEVEL[NL] = {1.f, 1.f, 1.4f, 1.2f, 1.2f};
static void play_chord(int layer, int root, float vel, int gate, int tag)
{
    const style_t *y = &STYLE[who_of(&CUR, layer)]; int i, up = (root < -21 ? -24 : root < 0 ? -12 : root >= 42 ? 24 : root >= 21 ? 12 : 0) + note_up, b = 53, tusk = who_of(&CUR, layer) == C_TUSK; const patch_t *p = pt(layer); use_key(layer);
    if (layer == L_CHORD && !tusk && SHP(layer)) { const shape_t *h = who_of(&CUR, layer) == C_HUMPHREY && CUR.bank & 2 ? &LOW_STAB : &SHAPE[who_of(&CUR, layer)]; const u8 *q = newer(layer) && !second(layer) ? DUBBY : h->v; int m0 = K_ + semi(root) + 24; b = h->base; while (m0 < b) m0 += 12; while (m0 >= b + 12) m0 -= 12;
        for (i = 0; i < h->nv; i++) { int m = m0 + semi(root + q[i]) - semi(root); if (!h->stack) { while (m >= b + 13) m -= 12; } note_on(layer, p, (float)(m + up), vel, gate, tag, 0); } return; }
    for (i = 0; i < y->nv; i++) { int m = K_ + semi(root + y->voic[i]) + 24; while (m < b) m += 12; while (m >= b + 14 + (i == 4 ? 4 : 0)) m -= 12; if (i == 4 && m < b + 6) m += 12;
        note_on(layer, p, (float)(m + up), vel * (i == 4 ? .7f : 1.f), gate, tag, 0); }
    if (layer == L_CHORD && tusk && patch_of(layer) == 0) { int m = K_ + semi(root) + 24; while (m < 41) m += 12; while (m >= 53) m -= 12; note_on(layer, p, (float)(m + up), vel * .8f, gate, tag, 0); }
}
static int note_for(int layer, int deg)
{
    int b = basekey(layer), m = b + semi(deg);
    if (layer == L_BASS) { while (m > 57) m -= 12; }
    if (layer == L_LEAD && who_of(&CUR, layer) == C_SSSVEN && SHP(layer)) m -= 12;      /* dark */
    if (softc(layer)) m -= 12;      /* up there it pierced */
    return m;
}
/* Not too long either. A note may ring until the next one of its part, and after it is let go for a step or two, fewer when the loop is
 * full; a buzzing sound is not held for more than a beat. In steps, so it follows the speed, and the sounds themselves stay as they are.
 * A sound whose envelope was turned by hand is left alone. Answers the release in seconds, 0: as the sound has it */
static float tops;                                 /* notes over the bass, against how many there should be */
static void count_tops(void) { int l; float n = 0; for (l = 2; l < NL; l++) if (CUR.has[l] && !CUR.mute[l]) n += starts(&CUR.m[l - 1], CUR.len[l]); tops = clampf(n * (float)CUR.bpm * (1.f / 1350.f), .4f, 1.2f); }
static float neat_r(int l, const ev_t *e, u32 st, int *gate)
{
    static const float T[NL] = {0, 0, 1.8f, 2.4f, 3.f}; int n, j, len = CUR.len[l], t = (int)(st % (u32)len); const patch_t *p; float ss, g, g0, a, r, m, x;
    if (l < L_CHORD || !(CUR.neat >> l & 1) || e->fl & (F_FX | F_SLIDE) || CUR.env[l - 1][4] || CUR.snd[l - 1][4] || CUR.snd[l - 1][5]) return 0;
    for (n = 1; n < len; n++) { const ev_t *q = CUR.m[l - 1].e[(t + n) % len]; for (j = 0; j < NP && (!q[j].vel || q[j].fl & F_HID); j++) {} if (j < NP) break; }
    p = pt(l); ss = 15.f / (float)CUR.bpm; g = g0 = e->len * .25f; x = (float)n; a = p->a / ss;
    m = p->s > .2f && p->a < .03f ? 4.f : 12.f; if (g > m) g = m; if (g < a) g = a; if (g > x - .3f) g = x - .3f; if (g != g0) *gate = (int)(g * ss * SR);
    m = T[l] / tops; if (m > x + .4f - g) m = x + .4f - g; if (m < .4f) m = .4f; r = m * ss * (1.f / 2.3f); return p->r < r ? p->r : r;      /* 2.3 times the release is 20 dB down */
}
static voice_t *slide_v[NL];                       /* the note that is about to slide */
static int fx_as(int f, int x)
{
    if (acidic(L_CANDY)) return X_BURST;
    if ((f == C_HUMPHREY || f == C_TOCO) && CUR.bank & 8) { if (x == X_ZAP || x == X_BLIP || x == X_RIMECHO) return X_RIMECHO; if (x == X_CHIRP) return X_HISS; }      /* tech house without the toys */
    if (f == C_SSSVEN && CUR.bank & 8) { if (x == X_ZAP) return CUR.hand & SOFT(L_CANDY) ? X_LOTOM : X_METAL; if (x == X_BLIP || x == X_RIMECHO) return X_RIMECHO; if (x == X_CHIRP) return X_HISS; }
    static const u8 X[] = {X_ZAP, X_BLIP, X_RIMECHO, X_CHIRP}; int i; if (!f) return x; if (x == X_RISER) return STYLE[f].long_fx; if (x == X_REV) return STYLE[f].hit_fx;
    for (i = 0; i < 4; i++) if (X[i] == x) return STYLE[f].fx[i] == X_METAL && CUR.hand & SOFT(L_CANDY) ? X_LOTOM : STYLE[f].fx[i]; return x;
}
static int hop(int layer, u32 st)                   /* the moves that shift a line by octaves */
{
    static const u8 H[8] = {0, 12, 0, 24, 12, 0, 12, 24}; if (layer != L_BASS && layer != L_LEAD) return 0;
    if (CUR.face == C_SQUELCH) { if (move_on[M_SIG]) { static const u8 AT[8] = {0, 50, 0, 30, 90, 0, 70, 5}; return cur_s[M_SIG] > AT[st & 7] ? H[st & 7] : 0; } if (st < low_to) return -12; } return 0;
}
static void fire_note_(int layer, const ev_t *e, u32 st, float vmul)
{
    int gate = (int)(e->len * .25f * SR * 15.f / (float)CUR.bpm), root = chord_for(layer, st), dg;
    float v = e->vel * (1.f / 127.f) * vmul; note_r = neat_r(layer, e, st, &gate);
    if (e->fl & F_FX) { if (e->deg == X_CRASH) { drum_hit(D_CRASH, .7f); return; } { voice_t *o = note_on(layer, fx_pt(layer), acidic(layer) ? (float)(K_ + 36) : 84.f, v, 0, -1, fx_as(who_of(&CUR, layer), e->deg)); if (e->deg == X_REV && e->len == 1) o->t = .24f; } return; }      /* the short one starts half way up */
    if (e->fl & F_CHORD) { if (e->fl & F_ABS) root = e->deg; else if (layer == L_CHORD && (st & 15) >= 14) root = chord_for(layer, st + 2); play_chord(layer, root, v, gate, -1); return; }
    dg = e->deg;
    if (!(e->fl & F_ABS)) { if (layer == L_BASS) { int r = root; if (r > 3) r -= 7; dg += r; } else if (e->fl & F_SNAP) dg = snap(dg, root); }
    { const patch_t *p = pt(layer); float mi = (float)(note_for(layer, dg) + hop(layer, st)); voice_t *q = slide_v[layer]; int i; slide_v[layer] = 0; if (mi < 28.f) mi += 12.f; mi += (float)note_up;
      if (IS303(p->type) && q && q->on && !q->rel && q->layer == layer && q->p == p) { q->tf = hz(mi); q->gate = gate; if (v > q->vel) q->vel = v; if (e->fl & F_SLIDE) slide_v[layer] = q; return; }
      if (layer == L_BASS || IS303(p->type)) for (i = 0; i < NV; i++) if (vo[i].on && vo[i].layer == layer && (layer == L_BASS || vo[i].p == p)) { vo[i].rel = 1; vo[i].min = 0; }
      q = note_on(layer, p, mi, v, gate, -1, 0); if (e->fl & F_SLIDE) slide_v[layer] = q; }
}
static void fire_riff(int layer, const ev_t *e, u32 st, float vmul) { note_up = 12 * riff_oct(layer); fire_note_(layer, e, st, vmul); note_r = 0; note_up = 0; }      /* a note of the riff; the ones that are played have their own octave */
static void fire_note(int layer, const ev_t *e, u32 st, float vmul) { fire_note_(layer, e, st, vmul); note_r = 0; }
static void live_event(int type, int a, int b, int c)
{
    if (!playing || !rec_on || rec.ne >= NEV) return;
    { evt_t *e = &rec.e[rec.ne]; e->at = (float)(ph - (double)(stepn / 16u * 16u)); if (e->at < 0) e->at = 0; if (e->at > 15.99f) e->at = 15.99f; e->type = (u8)type; e->a = (u8)a; e->b = (u8)b; e->c = (u8)c; rec.ne++; }
}
static void kick(float v) { drum_hit(D_KICK, v); duck = hitg; }
static int note_kt;                                 /* semitones for the drum about to be hit */
static float kbase[ND], kkf; static u16 kbent;
static void hit(int d, float v) { if (d == D_KICK) kick(v); else drum_hit(d, v); }

static void drum_step(int d, float v) { if (note_kt) { KT[d] = kbase[d] * ex2((float)note_kt * (1.f / 12.f)); if (d == D_KICK) KP[0] = kkf * ex2((float)note_kt * (1.f / 12.f)); kbent |= (u16)(1 << d); } else if (kbent >> d & 1) { KT[d] = kbase[d]; if (d == D_KICK) KP[0] = kkf; kbent &= (u16)~(1 << d); } note_kt = 0; hit(d, v); }
static void set_ed(loop_t *l, int i, int ed, int full) { l->ed = (u8)((l->ed & ~(1 << i)) | (ed ? 1 << i : 0)); l->full[i] = (u8)full; }
static void push_hist(int l)
{
    const loop_t *q = pend[l] ? &nx : &CUR; int ed = q->ed >> l & 1, fu = q->full[l], st = q->sty;
    if (l == L_DRUM) { hk_t *h = &hd[hw[l] % NH]; h->k = q->k; h->ed = (u8)ed; h->full = (u8)fu; h->bank = q->bank & DRB; h->soft = q->hand; }
    else { hm_t *h = &hm[l - 1][hw[l] % NH]; h->m = pend[l] ? nx.m[l - 1] : CUR.m[l - 1]; memcpy(h->prog, pprog ? nx.prog : CUR.prog, 4); h->pump = pend[l] ? nx.pump : CUR.pump; h->ed = (u8)ed; h->full = (u8)fu; h->sty = (u8)st; h->bank = q->bank; h->len = CUR.len[l]; h->neat = q->neat; h->soft = q->hand; }
    if (hn[l] == NH && hist_s[l][hw[l]] > hlost) hlost = hist_s[l][hw[l]];      /* part of an old change is forgotten: then it does not come back in pieces */
    if (!hjoin) hseq++; hist_s[l][hw[l]] = hseq; hist_none[l][hw[l]] = !(CUR.has[l] || pend[l]);
    hw[l] = (u8)((hw[l] + 1) % NH); if (hn[l] < NH) hn[l]++;
}
static u8 nlen;                                     /* how long the next bass is to be, 0 to leave it */
#define BYHAND 32                                /* in own: the bass's length was set by the player */
static void bass_len(int n) { if (!(CUR.own & BYHAND)) nlen = (u8)n; }
static void bring_in(void)                          /* what waits, now */
{
    int l; for (l = 0; l < NL; l++) if (pend[l]) {
        if (l == L_DRUM) CUR.k = nx.k; else CUR.m[l - 1] = nx.m[l - 1]; set_ed(&CUR, l, nx.ed >> l & 1, nx.full[l] > CUR.len[l] ? nx.full[l] : 0);
        if (l == L_CHORD || l == L_LEAD) { int b = 1 << (l - 2); CUR.sty = (u8)((CUR.sty & ~b) | (nx.sty & b)); if (nx.sty & b && !(CUR.hand >> l & 1)) CUR.sty |= (u8)(1 << l); }
        if (l == L_BASS && nx.pump != CUR.pump) pump_set(&CUR, nx.pump);
        if (l && !(CUR.hand >> l & 1)) CUR.bank = (u8)((CUR.bank & ~(1 << (l - 1))) | (nx.bank & 1 << (l - 1))); if (l && !(CUR.hand >> l & 1)) CUR.sty = (u8)((CUR.sty & ~ACB(l)) | (nx.sty & ACB(l)));
        if (l) CUR.neat = (u8)((CUR.neat & ~(1 << l)) | (nx.neat & 1 << l)); if (!l) CUR.bank = (u8)((CUR.bank & ~DRB) | (nx.bank & DRB));
        if (!l || !(CUR.hand >> l & 1)) soft_to(&CUR.hand, l, nx.hand);
        if (l == L_BASS && nlen) { CUR.len[1] = nlen; CUR.own |= 2; nlen = 0; }
        if (!CUR.has[l]) { CUR.mute[l] = 0; } CUR.has[l] = 1; pend[l] = 0; if (l) layer_off(l); }
    if (pprog) { memcpy(CUR.prog, nx.prog, 4); pprog = 0; } pend_any = 0;
}
static void moves_off(void) { memset(move_on, 0, sizeof move_on); memset(move_want, 0, sizeof move_want); memset(mine, 0, sizeof mine); st_mode = 0; drop_out = drop_lv = drop_cl = 0; }
static int players(int m) { return mine[m] || (m == M_BUILD && building && on_n[m]); }
static void unclip(void) { int i; if (clip_play >= 0) eq_keep(1); clip_play = clip_next = -1; drop_cl = 0; for (i = 0; i < NM; i++) if (move_on[i] && !players(i)) { if (i == M_DROP) move_on[i] = 0; else do_move(i, 0); } }
static void touch(int kind); static void un_clear(void); static i32 ukind;
static int side(void) { return CUR.face == C_SSSVEN && S.groove ? 1 + (S.groove > 4) : CUR.has[L_DRUM] ? 1 + backbeat(&CUR.k) : 1; }      /* which techno: 1 minimal, 2 driving. From BLANK there is no snare until the player adds one */
static void new_loop(int l, int kind)               /* 0 a small variation, 1 a fresh idea, -1 the one before */
{
    if (clip_play >= 0) unclip();
    if (kind >= 0) touch(1000 + (int)now_ms_f); else ukind = -1;
    if (kind < 0) {
        if (!hn[l]) { say(MSG_UNDO, 2, 0); return; }
        hn[l]--; hw[l] = (u8)((hw[l] + NH - 1) % NH);
        if (hist_none[l][hw[l]]) { touch(1003); ukind = -1; CUR.has[l] = pend[l] = 0; set_ed(&CUR, l, 0, 0); if (l) layer_off(l); if (l == L_CHORD) pprog = 0; if (l == L_BASS) nlen = 0; for (pend_any = 0, l = 0; l < NL; l++) pend_any |= pend[l]; return; }      /* it was not there: it goes again */
        if (l == L_DRUM) { set_ed(&nx, 0, hd[hw[0]].ed, hd[hw[0]].full); nx.bank = (u8)((nx.bank & ~DRB) | hd[hw[0]].bank); soft_to(&nx.hand, 0, hd[hw[0]].soft); } else { soft_to(&nx.hand, l, hm[l - 1][hw[l]].soft); set_ed(&nx, l, hm[l - 1][hw[l]].ed, hm[l - 1][hw[l]].full); nx.sty = hm[l - 1][hw[l]].sty; nx.neat = hm[l - 1][hw[l]].neat; nx.bank = (u8)((nx.bank & ~(1 << (l - 1))) | (hm[l - 1][hw[l]].bank & 1 << (l - 1))); if (l == L_BASS) bass_len(hm[0][hw[l]].len); }
        if (l == L_DRUM) nx.k = hd[hw[l]].k; else { nx.m[l - 1] = hm[l - 1][hw[l]].m; if (l == L_BASS) nx.pump = hm[0][hw[l]].pump; if (l == L_CHORD) { memcpy(nx.prog, hm[l - 1][hw[l]].prog, 4); pprog = 1; } }
        say(MSG_BACK, l, 0);
    } else {
        int fresh = kind == 1 || !(CUR.has[l] || pend[l]);
        if (!hjoin) push_hist(l);
        int f = who_of(&CUR, l); mood = S.groove ? 1 + (S.groove > 4) : 0; if (fresh && chance(35)) mood = 0; if (f == C_SSSVEN) mood = side();
        if (!l) nx.bank = (u8)(fresh ? nx.bank | DRB : pend[0] ? nx.bank : (nx.bank & ~DRB) | (CUR.bank & DRB)); else nx.bank = (u8)(fresh ? nx.bank | 1 << (l - 1) : pend[l] ? nx.bank : (nx.bank & ~(1 << (l - 1))) | (CUR.bank & 1 << (l - 1)));
        if (fresh) soft_to(&nx.hand, l, SOFTS); else if (!pend[l]) soft_to(&nx.hand, l, CUR.hand);
        if (fresh) { set_ed(&nx, l, 0, 0); if (l == L_CHORD || l == L_LEAD) nx.sty |= (u8)(1 << (l - 2)); } else if (!pend[l]) { set_ed(&nx, l, CUR.ed >> l & 1, CUR.full[l]); if (l == L_CHORD || l == L_LEAD) nx.sty = (u8)((nx.sty & ~(1 << (l - 2))) | (CUR.sty & 1 << (l - 2))); }
        if (l) { if (fresh) nx.neat |= (u8)(1 << l); else if (!pend[l]) nx.neat = (u8)((nx.neat & ~(1 << l)) | (CUR.neat & 1 << l)); if (fresh) nx.sty |= (u8)ACB(l); else if (!pend[l]) nx.sty = (u8)((nx.sty & ~ACB(l)) | (CUR.sty & ACB(l))); }
        if (l == L_DRUM) { if (!pend[l]) nx.k = CUR.k; if (fresh) { if (f) { gen_drums_as(&nx.k, f); ease(&nx.k, CUR.knob[0], CUR.bpm, f); } else gen_drums(&nx.k); } else if (f) vary_drums_as(&nx.k, f); else vary_drums(&nx.k); }
        else { mel_t *m = &nx.m[l - 1]; if (!pend[l]) { *m = CUR.m[l - 1]; if (l == L_BASS) nx.pump = CUR.pump; } if (fresh && l == L_BASS) nx.pump = 0;
            if (!fresh) { vary_mel(l, m, f); if (l == L_CHORD && chance(35)) { if (!pprog) memcpy(nx.prog, CUR.prog, 4); nx.prog[1 + ri(3)] = (u8)ri(7); pprog = 1; } }
            else if (f) { gen_mel_as(l, m, nx.prog, f); if (l == L_CHORD) pprog = 1; }
            else if (l == L_BASS) unfold(m, BASS[ri(N(BASS))], L_BASS, 0, 92); else if (l == L_CHORD) { gen_chords(m); { const i8 *z = PRN[ri(8)]; for (int k = 0; k < 4; k++) nx.prog[k] = (u8)z[k]; } pprog = 1; } else if (l == L_LEAD) gen_lead(m); else gen_candy(m);
            settle(m, RIFF_EN); if (l != L_BASS && nx.neat >> l & 1 && !(l == L_LEAD && f == C_LEROY)) { mel_t *q[4]; u8 h[NL]; int k; for (k = 0; k < NL; k++) { h[k] = CUR.has[k] | pend[k]; if (k) q[k - 1] = pend[k] || k == l ? &nx.m[k - 1] : &CUR.m[k - 1]; } h[l] = 1; thin(q, CUR.len, h, f == C_SQUELCH ? CUR.bpm * 3 / 4 : CUR.bpm, l); }
            if (fresh && l == L_BASS) { bass_len(chance(25) ? 8 : 16); if (chance(25)) { nx.pump = (u8)(1 + ri(2)); pump_line(m, nx.pump); bass_len(4); } } }
        if (CUR.has[l]) say(fresh ? MSG_NEW : MSG_VARY, l, 0);
    }
    pend[l] = 1; pend_any = 1; if (!playing) bring_in();
}
#define GR GRV[CUR.face]
/* the riffs of whoever plays a layer, one to a white key: hold the layer's button and tap. On the bass the first two are always the same */
static const char *riff_at(int l, int i, int *n)
{
    int f = who_of(&CUR, l), extra = l == L_BASS ? 2 : 0; const style_t *y = &STYLE[f]; const pl_t *p = l == L_BASS ? &y->bass : l == L_CHORD ? &y->chord : l == L_LEAD ? &y->lead : &y->chop;
    const char *const *t = f ? p->s : l == L_BASS ? BASS : l == L_CHORD ? CHORDS : l == L_LEAD ? LEADS : CHOPS; int c = f ? p->n : l == L_BASS ? N(BASS) : l == L_CHORD ? N(CHORDS) : l == L_LEAD ? N(LEADS) : N(CHOPS);
    if (f == C_SSSVEN) { c /= 2; if (side() == 2) t += c; } *n = c + extra; if (*n > 16) *n = 16; if (i < 0 || i >= *n) return 0; return i < extra ? PUMPS[i] : t[i - extra];
}
static void riff_pick(int l, int i)
{
    int n; const char *p = riff_at(l, i, &n); if (!p) return; touch(110 + l); if (clip_play >= 0) unclip(); if (!pend[l]) push_hist(l); set_ed(&nx, l, 0, 0); if (l == L_CHORD || l == L_LEAD) nx.sty |= (u8)(1 << (l - 2));
    if (l == L_BASS && i < 2) pump_line(&nx.m[0], i + 1); else { memset(&nx.m[l - 1], 0, sizeof(mel_t)); if (l == L_LEAD && reply_bar(p)) hook(&nx.m[2], p, reply_bar(p), 0, 84); else line(&nx.m[l - 1], p, 0, NS, 0, l == L_CHORD ? F_CHORD : l == L_BASS ? 0 : l == L_LEAD ? LEAD_FL(who_of(&CUR, l)) : F_SNAP, l == L_BASS ? 92 : l == L_CHORD ? 88 : 84); if (l == L_LEAD) feel(&nx.m[2]); if (l == L_BASS && i > 1) { int w = who_of(&CUR, l); if (w == C_HUMPHREY || w == C_SSSVEN || w == C_TOCO) roll(&nx.m[0]); } if (who_of(&CUR, l) == C_SQUELCH) acid(&nx.m[l - 1], l); }
    if (l) { nx.bank |= (u8)(1 << (l - 1)); nx.sty |= (u8)ACB(l); nx.neat |= (u8)(1 << l); soft_to(&nx.hand, l, SOFTS); }
    if (l == L_BASS) { bass_len(i < 2 ? 4 : 16); nx.pump = (u8)(i < 2 ? i + 1 : 0); }
    S.sel = (u8)l; pend[l] = 1; pend_any = 1; say(MSG_RIFF, l, i); if (!playing) { bring_in(); taste(l); }
}
#define SNARES (1 << D_CLAP | 1 << D_SNARE)
static void snare_key(void)                          /* hold DRUMS and tap the first white key: the snare (or clap) on or off */
{
    int f = who_of(&CUR, 0), any = snare_in(&CUR.k); if (!CUR.has[0]) return; touch(115); if (clip_play >= 0) unclip();
    if (any && !(CUR.dmute & SNARES)) { CUR.dmute |= SNARES; say(MSG_SNARE, 0, 0); return; }
    if (!any) lane(&CUR.k, f == C_SSSVEN ? D_SNARE : D_CLAP, "....9.......9...", 0, NS); CUR.dmute &= (u16)~SNARES; say(MSG_SNARE, 1, 0);
}
/* What a song starts with, over drums and bass: 1 chords, 2 lead, 4 candy. The other parts are written and switched off, a tap away. Techno is drums and bass only, but for Tunnel's stabs; only Sunday Organ and Bad Dog have more than one of them */
static const u8 START[NC][8] = {{0, 1, 5, 4, 0, 1, 0, 1}, {2, 0, 4, 1, 0, 1, 1, 1}, {4, 2, 0, 0, 0, 2, 7, 0}, {0, 0, 0, 0, 0, 1}, {0, 2, 2, 0, 1, 0, 2, 2}, {1, 2, 2, 2, 1, 2, 2, 2}, {1, 0, 4, 0, 0, 4, 4, 4}};
static u8 all_parts;                                /* for the tests: every part on */
static loop_t gl; static u8 gl_wait; static void load_groove(int g);
static void load_groove(int g)
{
    int f = face_next >= 0 ? face_next : CUR.face; const groove_t *q = &GRV[f][g]; u32 keep = rs; int i;
    if (clip_play >= 0 || clip_next >= 0) unclip();
    touch(80);
    memset(&gl, 0, sizeof gl); rs = q->seed * 2654435761u + 77u; for (i = 0; i < 6; i++) rnd();
    memcpy(gl.patch, q->patch, 5); memcpy(gl.len, q->len, 5); memcpy(gl.knob, q->knob, 4); knobs_from(&gl, q->knob); gl.sty = 255; gl.bank = 127; gl.neat = 31; gl.hand |= SOFTS; gl.own = f == C_LEROY && (g == 1 || g == 3) ? 0 : 2; gl.len[1] = BLEN[f][g]; if (g && (f == C_SSSVEN || f == C_HUMPHREY)) { set_level_of(&gl, L_CHORD, 36); set_level_of(&gl, L_LEAD, 34); } has_echo(&gl); keep_live(&gl);
    face_next = -1; glide_n = 0; gl.face = (u8)f; for (i = 0; i < NL; i++) who_set(&gl, i, f); mood = g ? 1 + (g > 4) : 0;
    gl.bpm = S.bpmset ? CUR.bpm : q->bpm; gl.key = S.keyset ? CUR.key : q->key; gl.maj = S.keyset ? CUR.maj : q->maj;
    gen_prog(gl.prog); if (f) { const i8 *p = (f == C_SSSVEN && mood == 2 ? PRD : PRX[f])[ri(8)]; for (i = 0; i < 4; i++) gl.prog[i] = (u8)p[i]; }
    if (g && f) { gen_drums_as(&gl.k, f); for (i = 1; i < NL; i++) gen_mel_as(i, &gl.m[i - 1], gl.prog, f); settle_all(&gl); memset(gl.has, 1, NL); { static const u8 PG[NC][2] = {{0, 0}, {8, 2}, {1, 2}, {1, 1}, {3, 1}, {4, 2}, {4, 2}}; if (g == PG[f][0] || (f == C_SSSVEN && g == 8)) { gl.pump = g == 8 ? 2 : PG[f][1]; gl.len[1] = 4; pump_line(&gl.m[0], gl.pump); pump_sound(&gl); } } }      /* one preset each has it: Encore, Pool Rules, Concrete, Slip Road, Gold Lame, Hot Pavement; and Power Cut */
    else if (g) { gen_drums(&gl.k); gen_bass(&gl.m[0]); gen_chords(&gl.m[1]); gen_lead(&gl.m[2]); gen_candy(&gl.m[3]);
        if (g == 5) { mel_t *m = &gl.m[3]; memset(m, 0, sizeof *m); for (i = 0; i < NS; i += 32) { put(m, i + 6, 4, 52, 3, F_SNAP, 0); put(m, i + 11, 2, 46, 3, F_SNAP, 0); put(m, i + 27, 4, 41, 3, F_SNAP, 0); } }      /* Porch Light: a soft voice between the beats, its bell and zaps did not please */
        settle_all(&gl); memset(gl.has, 1, NL); }
    if (g && f) { mel_t *q[4]; for (i = 0; i < 4; i++) q[i] = &gl.m[i]; ease(&gl.k, gl.knob[0], GRV[f][g].bpm, f); 
        if (f == C_SSSVEN && g == 6) { static const u8 V[16] = {104, 86, 90, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 86, 90, 96}; mel_t *m = &gl.m[1]; memset(m, 0, sizeof *m); for (i = 0; i < NS; i++) if (V[i & 15]) put(m, i, 0, V[i & 15], 3, F_CHORD, 0); who_set(&gl, L_CHORD, C_SQUELCH); gl.patch[L_CHORD] = 0; gl.len[L_CHORD] = 16; gl.snd[1][0] = -20; gl.snd[1][1] = -24; gl.snd[1][2] = -16; }      /* (its filter turned down, so that it does not cut) Tunnel: these steps on the home chord, every bar, with Squelch's STAB 303; the lead makes room, never the stabs */
        if (f == C_LEROY) { static const u8 B[8] = {0, 3, 1, 0, 5, 6, 7, 8}, H[8] = {3, 0, 1, 4, 6, 5, 8, 7}; if (!gl.pump) unfold(&gl.m[0], STYLE[f].bass.s[B[g - 1]], L_BASS, 0, 92); unfold(&gl.m[2], STYLE[f].lead.s[H[g - 1]], L_LEAD, 0, 84); feel(&gl.m[2]); set_level_of(&gl, L_LEAD, 56); if (g == 6) unfold(&gl.m[1], "...x...x...x..x.", L_CHORD, F_CHORD, 88); }      /* each song its own bassline and hook */
        if (f == C_TOCO) { hands(&gl.k, g - 1); no_double(&gl.k); extras(&gl.k); if (!gl.pump) { unfold(&gl.m[0], STYLE[f].bass.s[g - 1], L_BASS, 0, 92); roll(&gl.m[0]); if (g == 2 || g == 5 || g == 8) { who_set(&gl, L_BASS, C_HUMPHREY); gl.patch[L_BASS] = g == 5 ? 1 : 0; } } { static const u8 V[8] = {52, 50, 50, 46, 50, 48, 46, 52}; set_level_of(&gl, L_BASS, V[g - 1]); } }      /* percussion and bass carry it, everything else is a few short stabs */
        if (f == C_SQUELCH && g == 2) { mel_t *c = &gl.m[1], *m = &gl.m[2]; memset(c, 0, sizeof *c); memset(m, 0, sizeof *m); gl.patch[L_LEAD] = 3; for (i = 0; i < NS; i += 32) { put(m, i + 3, 0, 124, 1, 0, 0); put(m, i + 6, 7, 84, 1, 0, 0); put(m, i + 11, 0, 80, 1, 0, 0); put(m, i + 19, 0, 124, 1, 0, 0); put(m, i + 22, 7, 84, 1, 0, 0); put(m, i + 30, 4, 84, 1, 0, 0); }
            for (i = 0; i < NS; i += 16) { put(c, i + 5, 0, 82, 1, F_CHORD, 0); put(c, i + 13, 0, 124, 1, F_CHORD, 0); } }      /* Lime Cordial: three short stabs a bar in the gaps the bass leaves, on BUBBLE 303, and two chords */
        thin(q, gl.len, gl.has, f == C_SQUELCH ? GRV[f][g].bpm * 3 / 4 : GRV[f][g].bpm, f == C_SSSVEN && g == 6 ? L_LEAD : f == C_LEROY ? L_CHORD : 0); }      /* Tusk's were never too full, and stay as they were approved */
    if (g && !all_parts) for (i = L_CHORD; i < NL; i++) gl.mute[i] = !(START[f][g - 1] >> (i - 2) & 1);
    rs = keep ^ rnd(); if (!rs) rs = 1; S.groove = (u8)g; memset(pend, 0, sizeof pend); pend_any = pprog = 0; memset(hn, 0, sizeof hn);
    if (playing) gl_wait = 1; else { keep_live(&gl); CUR = gl; }
    say(MSG_GROOVE, g, 0);
}
/* Another animal takes over. The notes, chords, key, lengths and mutes stay; the sounds, the drums and the speed become
 * theirs. What each one had is put by, so turning back gives exactly the loop there was. */
typedef struct { kit_t k; u8 there, groove, patch[NL], hand, ed, full, bank, sty; u16 who, bpm; } stash_t;
static stash_t stash[NC];
static void own_hits(kit_t *to, const kit_t *from) { int d, i; for (d = 0; d < ND; d++) for (i = 0; i < NS; i++) if (from->v[d][i] & 128) { to->v[d][i] = from->v[d][i]; to->th[d][i] = 0; } }      /* drums somebody played (128) go along */
static kit_t kt;
static int has_hits(const kit_t *k) { int d, i; for (d = 0; d < ND; d++) for (i = 0; i < NS; i++) if (k->v[d][i] & 128) return 1; return 0; }
/* Chords and leads change with the animal that plays them: its rhythm, its shapes and how long it holds; the key, the chords'
 * order and the outline of the tune stay. The riff everything came from is put by, so turning back gives exactly that again. */
typedef struct { mel_t m; u32 made; u8 who, sty, bank; } home_t;
static home_t home[2];
static int by_hand(int l);
static u32 mark(const mel_t *m) { const u8 *p = (const u8 *)m; u32 h = 2166136261u, i; for (i = 0; i < sizeof *m; i++) h = (h ^ p[i]) * 16777619u; return h; }
static int tune_at(const mel_t *m, int s) { int k, b = s & 32; for (k = s; k >= b; k--) if (m->e[k][0].vel && !(m->e[k][0].fl & F_FX)) return m->e[k][0].deg; for (k = s; k < b + 32; k++) if (m->e[k][0].vel && !(m->e[k][0].fl & F_FX)) return m->e[k][0].deg; return -99; }
static void restyle(int l, int was, int bank0)      /* bank0: the sets of sounds before the switch */
{
    home_t *h = &home[l - 2]; mel_t *m = &CUR.m[l - 1]; int f = who_of(&CUR, l), bits = 5 << (l - 2) | ACB(l), i, d; u32 keep = rs; if (f == was || !CUR.has[l]) return;
    if (h->made != mark(m)) { h->m = *m; h->who = (u8)was; h->sty = CUR.sty; h->bank = bank0; }
    CUR.sty |= (u8)bits; if (by_hand(l)) { h->made = 0; return; }      /* what somebody wrote stays as written */
    if (f == h->who) { *m = h->m; CUR.sty = (u8)((CUR.sty & ~bits) | (h->sty & bits)); CUR.bank = (u8)((CUR.bank & ~(1 << (l - 1))) | (h->bank & 1 << (l - 1))); }
    else { rs = (mark(&h->m) ^ (u32)(f + 1) * 2654435761u) | 1; for (i = 0; i < 4; i++) rnd(); mood = f == C_SSSVEN ? side() : 0;
        if (l == L_CHORD) { if (f) { const style_t *y = &STYLE[f]; if (y->half && !mood) mood = 1 + ri(2); unfold(m, pick(&y->chord, y->half), L_CHORD, F_CHORD, 88); } else gen_chords(m); }
        else { if (f) gen_mel_as(l, m, 0, f); else gen_lead(m);
            for (i = 0; i < NS; i++) if (m->e[i][0].vel) { d = f == C_SSSVEN ? tune_at(&h->m, (i & 32) + (m->e[i][0].deg ? 8 : 0)) : tune_at(&h->m, i); if (d > -99) m->e[i][0].deg = (i8)d; } }
        settle(m, RIFF_EN); rs = keep;
        if (CUR.neat >> l & 1) { mel_t *q[4]; u8 has[NL]; for (i = 0; i < 4; i++) q[i] = &CUR.m[i]; memcpy(has, CUR.has, NL); if (l == L_CHORD) has[L_LEAD] = 0; thin(q, CUR.len, has, f == C_SQUELCH ? CUR.bpm * 3 / 4 : CUR.bpm, l); } }      /* the lead comes after the chords and makes room for them */
    h->made = mark(m);
}
static void go_face(int f)
{
    int l, any = 0, bk = CUR.bank, was = CUR.face, wc = who_of(&CUR, L_CHORD), wl = who_of(&CUR, L_LEAD); stash_t *o = &stash[was], *q = &stash[f]; const style_t *y = &STYLE[f]; face_next = -1; if (f == was) return;
    for (l = 0; l < NL; l++) any |= CUR.has[l]; 
    if (!any) { CUR.face = (u8)f; load_groove(0); if (gl_wait) { keep_live(&gl); CUR = gl; gl_wait = 0; } return; }
    if (clip_play >= 0) unclip();
    touch(81); ukind = -1; o->k = CUR.k; o->ed = CUR.ed & 1; o->full = CUR.full[0]; o->bank = CUR.bank; o->sty = CUR.sty; o->there = 1; o->groove = S.groove; memcpy(o->patch, CUR.patch, NL); o->hand = CUR.hand; o->who = CUR.who; o->bpm = CUR.bpm;
    for (l = 0; l < NL; l++) if (!(CUR.hand >> l & 1)) { soft_to(&CUR.hand, l, q->there ? q->hand : SOFTS); who_set(&CUR, l, q->there ? q->who >> (l * 3) & 7 : f); CUR.patch[l] = (u8)((CUR.patch[l] & 0xFC) | (q->there ? q->patch[l] & 3 : 0)); if (!l) CUR.bank = (u8)((CUR.bank & ~DRB) | (q->there ? q->bank & DRB : DRB)); if (l) CUR.bank = (u8)((CUR.bank & ~(1 << (l - 1))) | (q->there ? q->bank & 1 << (l - 1) : 1 << (l - 1))); if (l && (l == L_BASS || l == L_CANDY || !CUR.has[l])) CUR.sty = (u8)((CUR.sty & ~ACB(l)) | (q->there ? q->sty & ACB(l) : ACB(l))); if (l) layer_off(l); }
    if (CUR.has[L_DRUM]) { if (q->there) kt = q->k; else { mood = 0; if (f) gen_drums_as(&kt, f); else gen_drums(&kt); } own_hits(&kt, &CUR.k); CUR.k = kt; set_ed(&CUR, 0, (q->there && q->ed) || has_hits(&kt), q->there ? q->full : 0); }
    if (CUR.pump && !(CUR.hand & 2)) pump_sound(&CUR);
    CUR.face = (u8)f; S.groove = q->there ? q->groove : 0; hn[L_DRUM] = 0; restyle(L_CHORD, wc, bk); restyle(L_LEAD, wl, bk);
    if (!S.bpmset) { int b = q->there ? q->bpm : CUR.bpm < y->lo ? y->lo : CUR.bpm > y->hi ? y->hi : CUR.bpm; if (playing) { bpm_to = b; glide_n = b == CUR.bpm ? 0 : 16; } else CUR.bpm = (u16)b; }
}
static void who_plays(int l, int n)                 /* one layer to another animal: a mash-up */
{
    int was = who_of(&CUR, l), f = (was + (n > 0 ? 1 : NC - 1)) % NC; if (!CUR.has[l] && !pend[l]) return; touch(30 + l); if (l) { memset(CUR.snd[l - 1], 0, 8); memset(CUR.env[l - 1], 0, 5); }
    who_set(&CUR, l, f); CUR.patch[l] &= 0xFC; CUR.hand |= (u8)(1 << l | SOFT(l)); { int bk = CUR.bank; if (l) CUR.bank |= (u8)(1 << (l - 1)); else CUR.bank |= DRB; if (l == L_CHORD || l == L_LEAD) restyle(l, was, bk); else if (l) CUR.sty |= (u8)ACB(l); } if (l) layer_off(l);
    else { mood = 0; if (!pend[0]) nx.k = CUR.k; soft_to(&nx.hand, 0, SOFTS); kt = nx.k; if (f) gen_drums_as(&nx.k, f); else gen_drums(&nx.k); own_hits(&nx.k, &kt); set_ed(&nx, 0, has_hits(&nx.k), 0); pend[0] = pend_any = 1; if (!playing) bring_in(); }
    say(MSG_WHO, l, f);
}
static void start(void)
{
    int l, any = 0; for (l = 0; l < NL; l++) any |= CUR.has[l] | pend[l];
    if (!any) { new_loop(L_DRUM, 1); S.sel = L_DRUM; }
    solo_to = low_to = 0; hush = 0;
    ph = 0; stepn = 0; playing = 1; everplayed = 1; rec_on = 0; live_n = 0; building = 0; buildp = 0; drop_wait = 0; moves_off();
    npn = 0; offer = 0; if (pend_any) bring_in();
}
static void stop(void) { playing = 0; hush = 0; if (glide_n) { CUR.bpm = (u16)bpm_to; glide_n = 0; } if (face_next >= 0 && !gl_wait) go_face(face_next); all_off(); rec_on = 0; building = 0; buildp = 0; moves_off(); offer = 0; npn = 0; if (page == P_KEEP) page = P_MAIN; if (gl_wait) { keep_live(&gl); CUR = gl; gl_wait = 0; } if (pend_any) bring_in(); if (clip_next >= 0) { keep_live(&clips[clip_next].b[0].l); CUR = clips[clip_next].b[0].l; knobs_from(&CUR, clips[clip_next].b[0].l.knob); clip_next = -1; } clip_play = -1; }

static void knobs_back(int which)                   /* bit per knob: ENERGY, TONE, BOUNCE, REVERB */
{
    int i, v; for (i = 0; i < 4; i++) if (which >> i & 1) { v = CUR.k0[i] ? CUR.k0[i] - 1 : GRV[CUR.face][S.groove].knob[i]; if (v != CUR.knob[i]) { CUR.knob[i] = (u8)v; live_event(V_KNOB, i, v, 0); } }
}
static void land(void)                              /* the first beat after a build: everyone has their own */
{
    int f = CUR.face; use_key(0); drum_hit(D_CRASH, f == C_SSSVEN ? .45f : 1.f); hush = 0;
    if (f == C_LEROY) { int i; for (i = 0; i < 4; i++) note_on(L_CHORD, &PATCH[C_LEROY][1][0], (float)(CUR.key + 48 + (CUR.key < 5 ? 12 : 0) + semi(chord_at(stepn) + i * 2 + (i == 3))), 1.f, (int)(SR * .5f), -1, 0); note_on(L_CANDY, &FXP, 60, .8f, 0, -1, X_DROP); }
    else if (f == C_STRETCH) solo_to = stepn + 4;
    else if (f == C_TOCO) { int i; for (i = 0; i < 4; i++) note_on(L_CHORD, &PATCH[C_TOCO][1][1], (float)(CUR.key + 48 + (CUR.key < 5 ? 12 : 0) + semi(chord_at(stepn) + i * 2 + (i == 3))), 1.f, (int)(SR * .3f), -1, 0); drum_hit(D_TOM, 1.f); note_on(L_CANDY, &FXP, 60, .9f, 0, -1, X_DROP); }
    else if (f == C_SSSVEN) { layer_off(L_CANDY); lpc = 18000.f; }
    else if (f == C_SQUELCH) { low_to = stepn + 16; note_on(L_CANDY, &FXP, 60, .9f, 0, -1, X_BURST); note_on(L_CANDY, &FXP, 60, .8f, 0, -1, X_DROP); }
    else note_on(L_CANDY, &FXP, 60, 1.f, 0, -1, X_DROP);
}
static int steel(const loop_t *l) { return l->bank & 16 && who_of(l, 0) == C_SSSVEN && l->patch[0] & 2; }      /* one of techno's two extra kits */
static void kit_sync(void)                          /* work the drum kit out again when anything about it changed */
{
    static u32 sum = 1; const u8 *p = (const u8 *)CUR.ktw; u32 h = 2166136261u; int i, k = steel(&CUR) ? NC * 2 + (CUR.patch[0] & 1) : who_of(&CUR, 0) * 2 + (CUR.patch[0] & 1), st = (CUR.bank >> 4 & 3) | (CUR.hand & SOFT(0) ? 4 : 0);
    for (i = 0; i < ND * 4 + ND; i++) h = (h ^ p[i]) * 16777619u; h = (h ^ (u32)st) * 16777619u; if (k == kit_now && h == sum) return;
    kit_now = (u8)k; sum = h; kit_set(k, CUR.ksw, CUR.ktw, st); memcpy(kbase, KT, sizeof kbase); kkf = KP[0]; kbent = 0;
}
static void snapshot(bar_t *b)
{
    int i; b->l = CUR; b->ne = 0; b->moves = move_on[M_ROLL] && !roll_kept ? ROLL_NEW : 0;
    for (i = 0; i < NM; i++) if (move_on[i]) { b->moves |= (u16)(1 << i); if (cur_t[i] || cur_s[i] != 100) { evt_t *e = &b->e[b->ne++]; e->at = 0; e->type = V_FX; e->a = (u8)i; e->b = (u8)(cur_t[i] + 8); e->c = cur_s[i]; } }
    for (i = 0; i < 3; i++) if (eq_now(i) != 64) { evt_t *e = &b->e[b->ne++]; e->at = 0; e->type = V_MIX; e->a = (u8)i; e->b = (u8)eq_now(i); e->c = 0; }
}
static void take_bar(bar_t *b)
{
    int i; keep_live(&b->l); CUR = b->l; for (i = 0; i < NL; i++) if (drop_cl >> i & 1) CUR.mute[i] = 1; by_clip = 1;
    for (i = 0; i < NM; i++) if (i != M_DROP && !players(i)) { cur_t[i] = 0; cur_s[i] = 100; if (i == M_ROLL && b->moves >> i & 1) { int old = !(b->moves & ROLL_NEW); if (move_on[i] && old != roll_kept) do_move(i, 0); roll_kept = (u8)old; } if ((b->moves >> i & 1) != move_on[i]) do_move(i, b->moves >> i & 1); }
    by_clip = 0; clip_ev = 0; memset(eq_clip, 64, 3);
}
static void bar_line(void)
{
    int i;
    if (rec_on) { if (live_n == 4) { for (i = 0; i < 3; i++) live[i] = live[i + 1]; live_n = 3; } live[live_n++] = rec; }
    if (clip_next >= 0) { clip_play = clip_next; clip_next = -1; clip_bar = 0; drop_cl = 0; eq_keep(0); layer_off(L_BASS); layer_off(L_CHORD); }
    else if (clip_play >= 0) clip_bar = (clip_bar + 1) % clips[clip_play].bars;
    if (clip_play >= 0) { clip_t *c = &clips[clip_play]; take_bar(&c->b[clip_bar]); knobs_from(&CUR, c->b[0].l.knob); if (!c->perf) { clip_play = -1; } }
    if (gl_wait) { keep_live(&gl); CUR = gl; gl_wait = 0; layer_off(L_BASS); layer_off(L_CHORD); layer_off(L_LEAD); }
    if (pend_any) bring_in();
    if (face_next >= 0) go_face(face_next);
    if (drop_wait) { int by_me = drop_wait == 2; if (drop_wait == 2 && drop_reset == 1) { knobs_back(10); eq_back(); drop_reset = 0; } drop_wait = 0; for (i = 1; i < NL; i++) if (drop_lv >> i & 1) layer_off(i); if (by_me) { drop_cl = clip_play >= 0 ? drop_lv : 0; drop_out = 0; } hitg = fxs(M_DROP); if (building) land(); else drum_hit(D_CRASH, .6f); hitg = 1.f; building = 0; buildp = 0; move_on[M_BUILD] = 0; move_on[M_DROP] = 0; for (i = 0; i < NM; i++) if (mine[i]) { mine[i] = move_want[i] = 0; do_move(i, 0); } for (i = 0; i < NL; i++) if (CUR.has[i]) CUR.mute[i] = (drop_lv | drop_cl) >> i & 1; drop_lv = 0; }
    snapshot(&rec); rec_on = 1;
}
static void merge(void)                              /* ADD IT */
{
    int l = plast_layer, i, j; u32 b0 = pn[0].at / 16u * 16u, end = pn[npn - 1].at + 1; int bars = (int)((end - b0 + 15u) / 16u), nl;
    if (l < 0 || !npn) return;
    bars = bars > 2 ? 4 : bars < 1 ? 1 : bars; nl = bars * 16;
    if (clip_play >= 0) unclip();
    touch(90); ukind = -1; push_hist(l); if (pend[l]) { if (l) CUR.m[l - 1] = nx.m[l - 1]; else CUR.k = nx.k; pend[l] = 0; CUR.has[l] = 1; }
    if (!CUR.has[l]) { if (l) memset(&CUR.m[l - 1], 0, sizeof(mel_t)); else memset(&CUR.k, 0, sizeof(kit_t)); CUR.has[l] = 1; CUR.mute[l] = 0; CUR.len[l] = (u8)nl; }
    { int o = CUR.len[l], h = CUR.full[l] > nl ? CUR.full[l] : nl; if (nl > o) CUR.len[l] = (u8)nl; set_ed(&CUR, l, 1, h > o ? h : o); for (i = o; i < nl; i++) { if (l) memcpy(CUR.m[l - 1].e[i], CUR.m[l - 1].e[i % o], sizeof(ev_t) * NP); else for (j = 0; j < ND; j++) { CUR.k.v[j][i] = CUR.k.v[j][i % o]; CUR.k.th[j][i] = CUR.k.th[j][i % o]; } } o = CUR.len[l];
      for (i = 0; i < npn; i++) { int s = (int)(pn[i].at % (u32)o);
        if (!l) { CUR.k.v[(int)pn[i].deg][s] = (u8)(pn[i].vel | 128); CUR.k.th[(int)pn[i].deg][s] = 0; CUR.dmute &= (u16)~(1 << pn[i].deg); }
        else { mel_t *m = &CUR.m[l - 1]; int fl = F_ABS | (l == L_CHORD ? F_CHORD : 0), q = pn[i].len ? pn[i].len : 3;
            if (l == L_BASS || l == L_LEAD) { for (j = 0; j < q; j += 4) memset(m->e[(s + j / 4) % o], 0, sizeof m->e[0]); for (j = 1; j < 12 && j <= s; j++) { ev_t *p = &m->e[s - j][0]; if (p->vel && p->len > j * 4) p->len = (u8)(j * 4 - 1); } }
            else for (j = 0; j < NP; j++) if (m->e[s][j].vel && m->e[s][j].deg == pn[i].deg - (l == L_CHORD ? 21 : 7) * riff_oct(l) && m->e[s][j].fl == fl) m->e[s][j].vel = 0;
            put(m, s, pn[i].deg - (l == L_CHORD ? 21 : 7) * riff_oct(l), pn[i].vel, q, fl, 0); } }
      }
    offer = 0; npn = 0; say(MSG_ADDED, l, 0);
}

static u8 io[sizeof(clip_t) + 1024]; static u32 iop, ion;
static u8 zs, zlit; static u32 zat;                 /* the run being written: how many nothings, or how many bytes since zat */
static void z_end(void) { if (zs) { io[iop++] = (u8)(zs - 1); zs = 0; } zlit = 0; }
static void z_put(u8 v)
{
    if (!v) { zlit = 0; if (++zs == 128) z_end(); return; }
    if (zs) z_end(); if (!zlit) { zat = iop++; } io[iop++] = v; zlit++; io[zat] = (u8)(127 + zlit); if (zlit == 128) zlit = 0;
}
static u8 rz, rl;                                   /* and the run being read */
static u8 z_get(void) { u8 c; if (!rz && !rl) { if (iop >= ion) return 0; c = io[iop++]; if (c < 128) rz = (u8)(c + 1); else rl = (u8)(c - 127); } if (rz) { rz--; return 0; } rl--; return iop < ion ? io[iop++] : 0; }
/* the white keys */
static int shifted(int l, int i) { return l ? i + (l == L_CHORD ? 21 : 7) * CUR.oct[l - 1] : i; }      /* chords fold into one octave whatever their root, so theirs moves by 21, see play_chord */
static void sound_key(int i, float vel)
{
    int l = S.sel, tag = 100 + i;
    if (l == L_DRUM) hit(i, vel); else if (l == L_CHORD) play_chord(l, shifted(l, i), vel, 0, tag);
    else { if (l == L_BASS || l == L_LEAD) { int k; for (k = 0; k < 16; k++) if (k != i) note_off(100 + k); if (l == L_BASS) layer_off(l); }
        note_on(l, pt(l), (float)(l == L_BASS ? basekey(l) + semi(shifted(l, i)) : note_for(l, shifted(l, i))), vel, 0, tag, 0); }
    ks[i].sound = 1;
}
static void phrase(int i, u32 st, float vel)
{
    int l = S.sel; if (!playing) return;
    if (offer || l != plast_layer || npn >= NPN) { npn = 0; offer = 0; }
    plast_layer = l; while (npn && st / 16u - pn[0].at / 16u >= 4u) { int k; for (k = 1; k < npn; k++) pn[k - 1] = pn[k]; npn--; for (k = 0; k < 16; k++) ks[k].pi--; }
    pn[npn].at = st; pn[npn].deg = (i8)shifted(l, i); pn[npn].vel = (u8)(vel * 127.f); pn[npn].len = 3; ks[i].pi = npn++; plast_end = st;
    live_event(V_NOTE, l, shifted(l, i), 4); ks[i].ri = rec.ne - 1;
}
static int ks_down(void) { int i; for (i = 0; i < 16; i++) if (ks[i].down) return i; return -1; }
static int memcmp4(const u8 *a, const u8 *b) { int i; for (i = 0; i < 4; i++) if (a[i] != b[i]) return 1; return 0; }
#include "edit.h"
static int shelf_at(int f, int pos) { int i; for (i = 0; i < NCLIP; i++) if (clips[i].used && clips[i].face == f && clips[i].pos == pos) return i; return -1; }      /* which clip is at a place on a shelf */
static int shelf_room(int f) { int p; for (p = 0; p < 16; p++) if (shelf_at(f, p) < 0) return p; return -1; }
EX(hp_key) void hp_key(int i, int down)
{
    kst_t *k; if (i < 0 || i > 15) return; k = &ks[i]; edit_fit();
    if (down) {
        if (page != P_KEEP && page != P_SHELF) { int l; if (held[0]) { used_hold[0] = 1; if (!i) snare_key(); return; } for (l = 1; l < NL; l++) if (held[l]) { used_hold[l] = 1; riff_pick(l, i); return; } }
        if (page == P_KEEP) { if (i < kept_n) keep_pick = (u8)(i + 1); keep_t = now_ms_f; return; }
        if (page == P_SHELF) {
            int q = shelf_at(shelf_face, i);
            if (store_waiting) { int p = i; if (q < 0) return; if (shelf_face != store_wait.face) { if ((p = shelf_room(store_wait.face)) < 0) return; }
                clips[q] = store_wait; clips[q].pos = (u8)p; store_waiting = 0; S.stored = 1; disp[40]++; disp[41] = q; page = P_MAIN; say(MSG_REPLACED, i, 0); return; }
            if ((i = q) >= 0) { face_next = -1; memset(pend, 0, sizeof pend); pend_any = 0; gl_wait = 0; { int l; hseq++; hjoin = 1; for (l = 0; l < NL; l++) if (CUR.has[l]) push_hist(l); hjoin = 0; } if (playing) clip_next = i; else { clip_next = i; start(); } }
            return; }
        k->down = 1; k->hold = 0; k->pi = -1; k->ri = -1; key_t[i] = now_ms_f;
        if (page == P_EDIT && (epage == EP_STEPS || epage == EP_CHORDS)) { k->queued = 0; k->sound = 0; edit_key(i, 1); return; }
        if (page == P_EDIT && epage == EP_KIT) { edrum = (u8)i; memset(eacc, 0, sizeof eacc); }
        if (!playing) { sound_key(i, .82f); return; }
        { u32 s = stepn ? stepn - 1 : 0; float a = ev_at(s), b = ev_at(s + 1), f = ((float)ph - a) / (b - a);
          if (f < .334f) { k->step = s; k->queued = 0; sound_key(i, .82f); phrase(i, s, .82f); } else { k->queued = 1; k->step = s + 1; } }
    } else { if (!k->down) return; k->down = 0; if (page == P_EDIT && epage == EP_STEPS) { k->queued = 0; edit_key(i, 0); return; } if (!k->queued) { if (k->sound) note_off(100 + i); k->sound = 0;
            if (k->pi >= 0 && k->pi < npn && playing) { int q = (int)((ph - (double)pn[k->pi].at) * 4. + .9); q = q < 3 ? 3 : q > 64 ? 64 : q; pn[k->pi].len = (u8)q; plast_end = stepn; if (k->ri >= 0 && k->ri < rec.ne && rec.e[k->ri].type == V_NOTE) rec.e[k->ri].c = (u8)q; } } }
}
static void run_queued(u32 s)
{
    int i; for (i = 0; i < 16; i++) if (ks[i].queued && ks[i].step <= s) { ks[i].queued = 0; sound_key(i, .82f); phrase(i, s, .82f); if (!ks[i].down) { int k; for (k = 0; k < NV; k++) if (vo[k].on && vo[k].tag == 100 + i && !vo[k].gate) vo[k].gate = (int)(SR * 12.f / (float)CUR.bpm); } }
}

/* moves */
#define RL 262144
static float RG[2][RL]; static u32 rw; static float lag, mixz, st_jl, st_jr; static i8 st_t; static u8 st_set;      /* st_t: the timing STUTTER or ROLL plays at now; st_set: it has been changed */
static float step_samples(void) { return SR * 15.f / (float)CUR.bpm; }
/* The timings there are. STUTTER: a beat down to a 16th of one (0: half a beat). ROLL: a hit on every quarter note down to every 32nd (0: every eighth). TAPE STOP
 * takes a bar down to half a beat (0: half a bar), BUILD UP eight bars to one (0: four), a sweep the same (0: two), and ECHO comes back
 * after 1, 3/4, 1/2 or 1/4 beat (0: 3/4). */
static int fx_fit(int m, int t)
{
    static const i8 LO[NM] = {-1, -1, -1, -1, 0, -2, -2, -1}, HI[NM] = {3, 2, 2, 2, 0, 1, 1, 2}; int lo = LO[m], hi = HI[m];
    if ((m == M_STUT || (m == M_ROLL && roll_kept)) && step_samples() * 4.f > (float)RL) lo = 0; if (m == M_ECHO && step_samples() * 2.f > (float)(DLN - 4)) lo = 0; return t < lo ? lo : t > hi ? hi : t;
}
static int fx_timed(int m) { return m >= 0 && m < M_FILL && m != M_DROP; }
static int fx_is_on(int m) { return move_want[m] ? move_want[m] == 1 : move_on[m]; }
static int loop_len(void), loop_left(u32 s), drop_after(void);
static int fx_waiting(void)                         /* the effects that wait for their turn; and the one let go last, + 1, with how many steps it still has to wait */
{
    int m, b = -1, w = 0, n; u32 s = stepn ? stepn - 1 : 0; if (!playing) return 0;
    for (m = 0; m < NM; m++) if (move_want[m] == 1 || (m == M_DROP && drop_wait == 2)) { w |= 1 << m; if (b < 0 || on_n[m] > on_n[b]) b = m; }
    if (b < 0) return 0; n = !fx_at[b] ? 0 : fx_at[b] == 3 ? 16 - (int)(s & 15) : loop_left(s) - (fx_at[b] == 2 ? 16 : 0) + (b == M_DROP && move_want[b] == 1 && drop_after() == 2 ? loop_len() : 0); return w | (b + 1) << 12 | (n < 0 ? 0 : n) << 16;
}
static int fx_target(void)                          /* the effect the octave buttons set: the one whose key is held, or else the last one the player switched on */
{
    int m, b = -1; if (fx_held >= 0) return fx_timed(fx_held) ? fx_held : -1;
    for (m = 0; m < NM; m++) if (fx_timed(m) && on_n[m] && fx_is_on(m) && (b < 0 || on_n[m] > on_n[b])) b = m;
    return b;
}
static int arming(int m) { return fx_arm >> m & 1; }
/* DROP! brings every part back, unless the player picks: while its key is held (also again, while it waits) the instruments' buttons take parts out and put them back */
static int drop_pick(void) { return playing && !LITTLE && fx_held == M_DROP && (arming(M_DROP) || move_want[M_DROP] == 1 || drop_wait == 2); }
static void fx_put(int m)                           /* what the player set, into what plays */
{
    int t = fx_fit(m, set_t[m]); if (arming(m) || !move_on[m] || move_want[m] == 1 || (cur_t[m] == t && cur_s[m] == set_s[m])) return;
    cur_t[m] = (i8)t; cur_s[m] = set_s[m]; if (m != M_BUILD && m != M_DROP) mine[m] = 1; live_event(V_FX, m, t + 8, set_s[m]);
}
static void fx_take(int m) { if (!arming(m) && fx_is_on(m) && !on_n[m] && move_want[m] != 1) { set_t[m] = cur_t[m]; set_s[m] = cur_s[m]; if (m == M_SIG) sig_face = CUR.face; on_n[m] = ++on_c; } }      /* a clip's: the player's from here on, starting from how it is */
static void fx_time(int m, int dir)
{
    int was, v; fx_take(m); was = fx_fit(m, set_t[m]); v = fx_fit(m, was + dir); set_t[m] = (i8)v; fx_put(m); if (fx_held == m) { fx_used = 1; drop_down = 0; }
    say(MSG_FXT, m, (v + 8) | (v != was ? 0 : dir > 0 ? 16 : 32));
}
static void fx_strength(int m, int n) { int v; fx_take(m); v = set_s[m] + n * 5; set_s[m] = (u8)(v < 10 ? 10 : v > 100 ? 100 : v); fx_put(m); fx_used = 1; if (m == M_DROP) { drop_down = 0; drop_reset = 2; } say(MSG_FXS, m, set_s[m]); }
static void fx_back(void) { int m; for (m = 0; m < NM; m++) { set_t[m] = 0; set_s[m] = m == M_ROLL ? ROLL_S : 100; if (on_n[m]) fx_put(m); } }
static void fx_start(int m) { if (by_clip) { cur_t[m] = 0; cur_s[m] = 100; on_n[m] = 0; } else { cur_t[m] = (i8)fx_fit(m, set_t[m]); cur_s[m] = set_s[m]; if (cur_t[m] || cur_s[m] != 100) live_event(V_FX, m, cur_t[m] + 8, cur_s[m]); } }
/* How many steps there are from step s to where the longest loop that is playing comes round, never 0; a clip counts as one loop, and nothing is shorter than a bar */
static int loop_len(void) { int l, n = 16; if (clip_play >= 0) return clips[clip_play].bars * 16; for (l = 0; l < NL; l++) if (CUR.has[l] && !CUR.mute[l] && CUR.len[l] > n) n = CUR.len[l]; return n; }
static int loop_left(u32 s) { int n = loop_len(); return n - (clip_play >= 0 ? clip_bar * 16 + (int)(s & 15) : (int)(s % (u32)n)); }
static void do_move(int m, int on)
{
    if (on == move_on[m] && m != M_DROP) return;
    if (m == M_DROP) { if (on && !(by_clip && drop_wait == 2)) { drop_wait = 1; move_on[m] = 1; if (!by_clip) drop_lv = drop_out; live_event(V_MOVE, m, 1, drop_lv); fx_start(m); } return; }
    if (m == M_BUILD) { if (!on) { building = 0; buildp = 0; move_on[m] = 0; return; } building = 1; buildp = 0; move_on[m] = 1; live_event(V_MOVE, m, 1, 0); fx_start(m); return; }
    if (m == M_ROLL && on && !by_clip) roll_kept = 0;
    move_on[m] = (u8)on; live_event(V_MOVE, m, on, m == M_ROLL && !roll_kept); if (on) { fx_start(m); if (m == M_STUT || m == M_TAPE || m == M_SIG || (m == M_ROLL && roll_kept)) mixz = -1.f; }
    if (m == M_STUT || (m == M_ROLL && roll_kept)) { if (on) { st_len = step_samples() * 2.f; st_at = rw; st_mode = 1; st_t = cur_t[m]; st_set = st_t != 0; st_jl = st_jr = 0; } else st_mode = 0; }
    if (m == M_SIG && (CUR.face == C_STRETCH || !on)) { if (on) { tape_v = 1.f; tape_p = (float)(rw & (RL - 1)); lag = 0; st_mode = 3; } else if (st_mode == 3) st_mode = 0; }
    if (m == M_TAPE) { if (on) { tape_v = 1.f; tape_p = (float)(rw & (RL - 1)); st_mode = 2; } else st_mode = 0; }
}
/* DROP! lands on the bar after it is let go: so it is let go in the bar before the one it is meant for, which is also how a clip keeps it. What was asked for before it has its turn first: BUILD UP and DROP! in one breath are a loop of the one, and then the other. (A ROLL starts within the bar, so the drop still lands as the loop comes round, unless that is the very bar the ROLL waits for) */
static int drop_after(void) { int m; for (m = 0; m < NM; m++) if (m != M_DROP && move_want[m] == 1 && on_n[m] < on_n[M_DROP]) return fx_at[m] == 1 || (fx_at[m] == 3 && loop_left(stepn ? stepn - 1 : 0) <= 16) ? 2 : 1; return 0; }
static void drop_due(void) { if (move_want[M_DROP] == 1 && !drop_after() && (!fx_at[M_DROP] || loop_left(stepn ? stepn - 1 : 0) <= 16)) { move_want[M_DROP] = 0; do_move(M_DROP, 1); drop_wait = 2; } }
/* Little hands mode: the black keys play notes in key instead of effects, so a grabbing hand can't break the groove. Each is an octave away
 * from the white key on its left, so it is never the same note as its neighbours. Holding ARP for two seconds switches it on and off; it is saved with the loop on the go */
#define LITTLE_MS 2000
static u8 lnote[NM];                                /* the key each one holds down, + 1 */
static void little_key(int m, int down)
{
    static const u8 K[NM] = {7, 8, 9, 11, 12, 14, 1, 2, 4, 5, 0}; int l; if (lnote[m]) { hp_key(lnote[m] - 1, 0); lnote[m] = 0; } if (!down || (page != P_MAIN && page != P_SETUP)) return;
    for (l = 0; l < NL; l++) if (held[l]) return; lnote[m] = (u8)(K[m] + 1); hp_key(K[m], 1);
}
static void little_set(int on) { int i; if (on) { for (i = 0; i < NM; i++) if (i != M_DROP && move_on[i]) do_move(i, 0); moves_off(); building = 0; buildp = 0; fx_held = -1; fx_down = fx_arm = 0; drop_down = 0; } S.little = on ? 1 : 2; say(MSG_LITTLE, on, 0); }
static void drop_part(int l)
{
    fx_used = 1; if (!CUR.has[l]) return; if (drop_down) drop_down = 2; if (!arming(M_DROP) && !drop_reset) drop_reset = 1; drop_out ^= (u8)(1 << l); say(MSG_COMES, l, !(drop_out >> l & 1));
    if (drop_wait == 2) { do_move(M_DROP, 1); drop_wait = 2; }      /* it has been let go already: a clip keeps the last word */
}
EX(hp_move) void hp_move(int m, int down)
{
    if (m < 0 || m >= NM) return; if (LITTLE ? down || lnote[m] : lnote[m]) { little_key(m, down); return; }
    if (down && fx_arm & ~(1u << m)) {              /* any other effect's key calls off the one that is held, and does nothing itself */
        int i; fx_down &= ~fx_arm; fx_arm = 0; fx_held = -1; drop_down = 0; for (i = 0; i < NM; i++) if (fx_down >> i & 1) { fx_held = (i8)i; fx_used = 1; } say(MSG_CANCEL, m, 0); return; }
    if (down) {                                     /* nothing starts or stops before the finger lifts: until then the octave buttons and the knobs set it up */
        fx_held = (i8)m; fx_used = 0; fx_t = now_ms_f; fx_down |= 1u << m; if (fx_is_on(m)) fx_arm &= ~(1u << m); else { fx_arm |= 1u << m; msg = 0; }
        if (m == M_DROP) { drop_down = 1; drop_t = now_ms_f; if (arming(m)) drop_out = 0; } return; }
    if (!(fx_down >> m & 1)) return;
    { int arm = arming(m), set = fx_held == m && fx_used, tap = fx_held == m && !fx_used && now_ms_f - fx_t <= 400, i;
        fx_down &= ~(1u << m); fx_arm &= ~(1u << m); if (fx_held == m) { fx_held = -1; for (i = 0; i < NM; i++) if (fx_down >> i & 1) { fx_held = (i8)i; fx_used = 1; } }
        if (!playing) { drop_down = 0; if (!set && (m == M_FILL || m == M_ROLL)) drum_hit(D_SNARE, .7f); return; }
        if (m == M_DROP) {
            if (arm) { on_n[m] = ++on_c; move_want[m] = 1; drop_reset = !drop_down ? 2 : drop_down == 2 || now_ms_f - drop_t >= HOLD_MS; drop_due(); } else if (tap && move_want[m]) { move_want[m] = 0; }
            drop_down = 0; return; }
        if (m == M_BUILD) { if (!on_n[m] || !building) on_n[m] = ++on_c; if (!building) move_want[m] = 1; else if (arm) fx_put(m); return; }      /* only DROP ends it */
        if (arm) { on_n[m] = ++on_c; if (move_on[m] && move_want[m] != 2) { mine[m] = 1; if (m == M_SIG) sig_face = CUR.face; fx_put(m); } else move_want[m] = 1; }      /* (a clip may have switched it on meanwhile: it is the player's now) */
        else if (tap && fx_is_on(m)) { move_want[m] = 2; } }      /* a tap on, a tap off, also while it waits; held to see or set its strength, it stays on */
}
/* Two that would fight over the same sound swap: the ones that take over the tape, and the two sweeps, which together would leave nothing. */
static int same_kind(int m) { return m == M_STUT || (m == M_ROLL && move_on[m] && roll_kept) || m == M_TAPE || (m == M_SIG && CUR.face == C_STRETCH) ? 1 : m == M_LOW || m == M_HIGH ? 2 : 0; }
static void moves_step(u32 s)
{
    int m, o, k, go = loop_left(s) == loop_len(); drop_due();
    for (m = 0; m < NM; m++) if (fx_at[m] == 2 && mine[m] && go) { mine[m] = 0; do_move(m, 0); }
    if (mine[M_SIG] && CUR.face != sig_face) { mine[M_SIG] = 0; do_move(M_SIG, 0); }      /* it was the other animal's */
    for (m = 0; m < NM; m++) if (move_want[m] && m != M_DROP) { int on = move_want[m] == 1; if (on && fx_at[m] && !(fx_at[m] == 1 ? go : fx_at[m] == 3 ? !(s & 15) : loop_left(s) <= 16)) continue; move_want[m] = 0;
        if (m != M_BUILD) { if (on && (k = same_kind(m)) != 0) for (o = 0; o < NM; o++) if (o != m && move_on[o] && same_kind(o) == k) { mine[o] = 0; do_move(o, 0); }
            mine[m] = (u8)on; if (m == M_SIG) sig_face = CUR.face; }
        do_move(m, on); }
}

/* buttons */
static void store_clip(clip_t *c)
{
    int i, p; c->face = c->b[0].l.face; p = shelf_room(c->face);
    if (p >= 0) for (i = 0; i < NCLIP; i++) if (!clips[i].used) { clips[i] = *c; clips[i].pos = (u8)p; S.stored = 1; disp[40]++; disp[41] = i; say(MSG_SAVED, p, c->perf); return; }
    shelf_face = c->face;
    store_wait = *c; store_waiting = 1; page = P_SHELF; say(MSG_FULL, 0, 0);
}
static clip_t tmpc;
static void store_loop(int only)
{
    int i, m = 8, any = 0; memset(&tmpc, 0, sizeof tmpc); tmpc.used = 1; tmpc.perf = 0; tmpc.b[0].l = CUR;
    for (i = 0; i < NL; i++) if (pend[i]) { if (i) { tmpc.b[0].l.m[i - 1] = nx.m[i - 1]; if (i == L_BASS && nx.pump != CUR.pump) pump_set(&tmpc.b[0].l, nx.pump); } else tmpc.b[0].l.k = nx.k; tmpc.b[0].l.has[i] = 1; }
    if (only >= 0) for (i = 0; i < NL; i++) if (i != only) tmpc.b[0].l.has[i] = 0;
    for (i = 0; i < NL; i++) if (tmpc.b[0].l.has[i]) { any = 1; if (CUR.len[i] > m) m = CUR.len[i]; }
    if (!any) return;
    tmpc.rsv = (u8)m; tmpc.bars = 1; store_clip(&tmpc);
}
static void finish_keep(void)
{
    int i; if (page != P_KEEP) return; page = P_MAIN; memset(&tmpc, 0, sizeof tmpc); tmpc.used = 1; tmpc.perf = 1; tmpc.bars = keep_pick; tmpc.rsv = (u8)(keep_pick * 16);
    for (i = 0; i < keep_pick; i++) tmpc.b[i] = kept[kept_n - keep_pick + i];
    store_clip(&tmpc);
}
static void layer_button(int l)
{
    if (page == P_SETUP && skey) { if (l) { skey = (u8)l; S.sel = (u8)l; } return; }
    if (offer && l == plast_layer) { merge(); return; }
    if (page == P_EDIT) { edit_layer(l); return; }
    if (!CUR.has[l] && !pend[l]) { S.sel = (u8)l; new_loop(l, 1); return; }
    if (S.sel != l && !(CUR.has[l] && CUR.mute[l])) { S.sel = (u8)l; say(MSG_PICK, l, 0); return; }
    if (S.sel != l) { S.sel = (u8)l; say(MSG_PICK, l, 0); }      /* one that is switched off comes in with the first tap */
    if (CUR.has[l]) { CUR.mute[l] ^= 1; drop_cl &= (u8)~(1 << l); if (l && CUR.mute[l]) layer_off(l); { int i, mk = 0; for (i = 0; i < NL; i++) mk |= CUR.mute[i] << i; live_event(V_MUTE, mk, 0, 0); } }
}
/* ---- a longer loop. Bars that were there come back. If nobody touched the riff the new ones carry it on, with an answer at the
 * end of every second bar; if somebody did, they are left empty to fill. */
static int by_hand(int l) { int i, j; if (CUR.ed >> l & 1) return 1; if (!l) return has_hits(&CUR.k); for (i = 0; i < NS; i++) for (j = 0; j < NP; j++) if (CUR.m[l - 1].e[i][j].vel && CUR.m[l - 1].e[i][j].fl & F_ABS) return 1; return 0; }
static int steps_differ(int l, int a, int b)        /* how many of a bar's steps are not as in another */
{
    int i, d, n = 0; for (i = 0; i < 16; i++) { if (l) { const ev_t *p = &CUR.m[l - 1].e[a + i][0], *q = &CUR.m[l - 1].e[b + i][0]; n += !p->vel != !q->vel || (p->vel && (p->deg != q->deg || (p->fl & F_FX) != (q->fl & F_FX))); }
        else for (d = 0; d < ND; d++) if (d != D_HAT) n += (CUR.k.v[d][a + i] && CUR.k.th[d][a + i] <= CUR.knob[0]) != (CUR.k.v[d][b + i] && CUR.k.th[d][b + i] <= CUR.knob[0]); } return n;
}
static void answer(int l, int b)                    /* the second half of bar b: something else than two bars, or one bar, before */
{
    int f = who_of(&CUR, l), at = b * 16 + 8, i, t, n, best = -1; const style_t *y = &STYLE[f]; static mel_t w; mel_t *m;
    if (!l) { static const u8 D[NC][2] = {{D_CONGA, D_RIM}, {D_TOM, D_BELL}, {D_CONGA, D_CONGLO}, {D_CONGLO, D_CONGA}, {D_RIM, D_BELL}, {D_TAMB, D_CONGA}, {D_SNAP, D_CONGLO}}; static const char *const P[4] = {"......6...75", "...6..5.6..7", "..5..6..7.7.", ".6..6..6.5.7"}; const char *p = P[ri(2) + (b & 2)];
        for (i = 0; i < 8; i++) if (p[i + 4] != '.' || p[i] != '.') { int d = D[f][i & 1], c = p[i + 4] != '.' ? p[i + 4] : p[i]; CUR.k.v[d][at + i] = (u8)(20 + (c - '0') * 11); CUR.k.th[d][at + i] = 0; } return; }
    m = &CUR.m[l - 1]; w = *m; { int fl = l == L_CHORD ? F_CHORD : l == L_BASS ? 0 : l == L_LEAD ? LEAD_FL(f) : F_SNAP, one = b == 3 ? 16 : 0;      /* the riff, turned a little: tries until it can be told from the bars before */
        for (t = 0; t < 12 && best < 2; t++) { *m = w; for (i = 0; i < 1 + (t > 1) + (t > 6); i++) develop(m, l, at - (b == 3 ? 4 : 0), at + 8, fl); n = steps_differ(l, b * 16, 0); if (one) { i = steps_differ(l, 48, one); if (i < n) n = i; } if (n > best) best = n; } }
    for (i = 0; i < 4 && (steps_differ(l, b * 16, 0) < 2 || (b == 3 && steps_differ(l, 48, 16) < 2)); i++) { static const u8 AT[2][4] = {{3, 6, 1, 5}, {2, 5, 7, 4}}; int s = at + AT[b >> 1][i]; if (!m->e[s][0].vel) put(m, s, l == L_CHORD || l == L_BASS ? 0 : i & 1 ? 6 : 7, 80, 3, l == L_CHORD ? F_CHORD : l == L_BASS ? 0 : F_SNAP, 0); }      /* a riff with next to nothing in it */
    if (f == C_SQUELCH) for (i = 0; i < 8; i++) if (m->e[at + i][0].vel && chance(35)) m->e[at + i][0].vel = 122;
}
static void longer(int l, int o, int n)
{
    int h = CUR.full[l] > o ? CUR.full[l] : o, i, d, b; if (!CUR.has[l]) return; if (n > h) {
        if (by_hand(l)) { for (i = h; i < NS; i++) if (l) memset(CUR.m[l - 1].e[i], 0, sizeof CUR.m[0].e[0]); else for (d = 0; d < ND; d++) CUR.k.v[d][i] = CUR.k.th[d][i] = 0; }
        else if (!(l == L_BASS && CUR.pump)) { mood = S.groove ? 1 + (S.groove > 4) : 0; if (who_of(&CUR, l) == C_SSSVEN) mood = side();
            for (b = h / 16; b < n / 16; b++) if (b & 1) { int e = 0; for (i = 0; l && i < 16; i++) e += CUR.m[l - 1].e[b * 16 + i][0].vel && !(CUR.m[l - 1].e[b * 16 + i][0].fl & F_FX); if ((l && !e) || steps_differ(l, b * 16, b * 16 - 16) < 2 || (b == 3 && (steps_differ(l, 48, 16) < 2 || steps_differ(l, 48, 0) < 2))) answer(l, b); } }
        h = n; }
    CUR.full[l] = (u8)h;
}
static void taste_key(int l) { all_off(); if (l == L_CHORD) play_chord(l, shifted(l, 0), .7f, (int)(SR * .3f), -1); else note_on(l, pt(l), (float)(l == L_BASS ? basekey(l) + semi(shifted(l, 0)) : note_for(l, shifted(l, 0))), .7f, (int)(SR * .3f), -1, 0); }      /* where the first key is now */
static void riff_shift(int l, int n)                /* the whole riff, an octave up or down */
{
    static const i8 LO[4] = {-1, -1, -2, -1}; int v, i; if (!l) return;
    v = riff_oct(l) + n; v = v < LO[l - 1] ? LO[l - 1] : v > 2 ? 2 : v; if (v != riff_oct(l)) { touch(930 + l); lk_set(l, 0, RIF, v); if (riff_oct(l) != v) return; layer_off(l); }
    say(MSG_ROCT, v, l); if (!playing) for (i = 0; i < CUR.len[l]; i++) if (step_on(l, i)) { hear(l, i); break; }
}
static int oct_len(void) { int i; for (i = 0; i < NL; i++) if (held[i]) return 1; return 0; }      /* the octave buttons are an instrument's loop length while it is held */
EX(hp_button) void hp_button(int b, int down)
{
    int i; if (b < 0 || b >= NB) return;
    if (b < NL && (down ? drop_pick() && !held[b] : drop_btn >> b & 1)) { if (down) { drop_btn |= (u8)(1 << b); drop_part(b); } else drop_btn &= (u8)~(1 << b); return; }
    if (down) {
        held[b] = 1; used_hold[b] = 0; btn_t[b] = now_ms_f;
        if (page == P_KEEP && b != B_KEEP) { if (b == B_HOME) { page = P_MAIN; used_hold[b] = 1; return; } }
        if (b == B_CLIPS) for (i = 0; i < NL; i++) if (held[i]) { store_loop(i); used_hold[i] = used_hold[b] = 1; return; }
        if (b == B_SETUP) for (i = 1; i < NL; i++) if (held[i]) { page = P_SETUP; skey = (u8)i; S.sel = (u8)i; used_hold[i] = used_hold[b] = 1; return; }
        if ((b == B_SHORT || b == B_LONG) && held[B_HOME]) { used_hold[B_HOME] = 1; undo(b == B_SHORT ? -1 : 1); return; }
        if (b == B_HOME && held[B_PLAY]) { S.bpmset = 0; CUR.bpm = GR[S.groove].bpm; used_hold[B_PLAY] = used_hold[b] = 1; say(MSG_SPEED, CUR.bpm, 0); return; }
        if (b == B_KEEP) { if (page == P_KEEP) finish_keep(); else if (live_n) { for (i = 0; i < live_n; i++) kept[i] = live[i]; kept_n = keep_pick = live_n; page = P_KEEP; keep_t = now_ms_f; } }
        else if ((b == B_SHORT || b == B_LONG) && held[B_SETUP]) { int v = rev_size() / 10 + (b == B_SHORT ? -1 : 1); v = v < 1 ? 1 : v > 10 ? 10 : v; used_hold[B_SETUP] = 1; CUR.rsz = (u8)v; say(MSG_REVERB, v * 10, 0); }
        else if ((b == B_SHORT || b == B_LONG) && !oct_len() && page == P_EDIT && fx_held < 0) riff_shift(S.sel, b == B_SHORT ? -1 : 1);      /* on the edit pages: the whole riff */
        else if ((b == B_SHORT || b == B_LONG) && !oct_len() && fx_target() >= 0) fx_time(fx_target(), (b == B_LONG) == (fx_target() == M_ROLL) ? 1 : -1);      /* an effect is on: OCT+ makes it longer, only a ROLL faster */
        else if ((b == B_SHORT || b == B_LONG) && !oct_len()) { static const i8 LO[4] = {-1, -1, -2, -1}, HI[4] = {2, 2, 2, 2}; int l = S.sel - 1, v; if (l < 0) return;      /* the keys, up or down an octave, as far as the instrument still sounds good */
            v = CUR.oct[l] + (b == B_SHORT ? -1 : 1); v = v < LO[l] ? LO[l] : v > HI[l] ? HI[l] : v; if (v != CUR.oct[l]) for (i = 0; i < 16; i++) { note_off(100 + i); ks[i].sound = 0; } CUR.oct[l] = (i8)v; say(MSG_OCT, v, l + 1); if (!playing) taste_key(l + 1); }
        else if (b == B_SHORT || b == B_LONG) { int l = S.sel, n; for (i = 0; i < NL; i++) if (held[i]) { l = i; used_hold[i] = 1; S.sel = (u8)i; } n = CUR.len[l]; if (b == B_SHORT ? n > 4 : n < 64) n = b == B_SHORT ? n / 2 : n * 2; if (n != CUR.len[l]) { touch(60 + b); if (n > CUR.len[l]) longer(l, CUR.len[l], n); else if (CUR.full[l] < CUR.len[l]) CUR.full[l] = CUR.len[l]; } CUR.len[l] = (u8)n; CUR.own |= (u8)(1 << l | (l == L_BASS ? BYHAND : 0)); if (ebar >= nbars()) { ebar = 0; esel = -1; } if (l) layer_off(l); say(MSG_LEN, l, n); }
        if (b != B_TRACK && held[B_TRACK]) used_hold[B_TRACK] = 1;      /* a whole hand on the buttons is not somebody holding ARP */
        return;
    }
    if (!held[b]) return; held[b] = 0; if (used_hold[b]) return;
    if (b < NL) layer_button(b);
    else if (b == B_TRACK) { if (now_ms_f - btn_t[b] < LITTLE_MS / 3) { mix_on ^= 1; say(MSG_MIX, mix_on, 0); } }
    else if (b == B_PLAY) { if (playing) stop(); else start(); }
    else if (b == B_SETUP) { page = page == P_SETUP ? P_MAIN : P_SETUP; skey = 0; }
    else if (b == B_STEPS) { if (page != P_EDIT) say(MSG_LATER, b, 0); else if (epage != EP_STEPS) { epage = EP_STEPS; esel = -1; say(MSG_EDIT, epage, 0); } else { ebar = (u8)((ebar + 1) % nbars()); esel = -1; } }
    else if (b == B_CLIPS && page == P_EDIT && snd_page()) own_keep(S.sel);
    else if (b == B_CLIPS) { store_waiting = 0; page = page == P_SHELF ? P_MAIN : P_SHELF; shelf_face = CUR.face; }
    else if (b == B_HOME) { static u32 last; if (page == P_MAIN && now_ms_f - last < 500) { knobs_back(15); fx_back(); mix_on = 0; memset(eq, 64, 3); eq_mine = 7; } last = now_ms_f; page = P_MAIN; store_waiting = 0; skey = 0; }
}
/* Busier and simpler: the same riff with notes filled in or thinned out, a few at a time. Nothing is lost: notes are put
 * aside, not deleted, so turning back gives exactly the riff there was. Answers 0 when it can go no further. */
static int sweep(mel_t *m, int fl, int hid, int rank, int set)   /* the notes of one turn: count them, and show (0) or hide (1) them */
{
    int i, j, n = 0; for (i = 0; i < NS; i++) for (j = 0; j < NP; j++) { ev_t *e = &m->e[i][j]; if (e->vel && (e->fl & fl) && !!(e->fl & F_HID) == hid && e->th == rank) { n++; if (set == 0) e->fl &= (u8)~F_HID; else if (set == 1) e->fl |= F_HID; } }
    return n;
}
static int top(mel_t *m, int fl, int hid) { int r; for (r = 9; r > 0; r--) if (sweep(m, fl, hid, r, -1)) return r; return 0; }
static int busy_mel(int l, mel_t *m, int dir)
{
    int i, j, p, r, n = 0, len = CUR.len[l], w = len < 16 ? len : 16; u8 on[16];
    memset(on, 0, sizeof on); for (i = 0; i < len; i++) for (j = 0; j < NP; j++) if (m->e[i][j].vel && !(m->e[i][j].fl & F_HID)) on[i & 15] = 1;
    for (p = 0; p < w; p++) n += on[p];
    if (dir > 0) {
        if ((r = top(m, F_CUT, 1))) { sweep(m, F_CUT, 1, r, 0); return 1; }
        r = top(m, F_ADD, 0) + 1; if (sweep(m, F_ADD, 1, r, 0)) return 1;
        if (r > 4 || !n || n >= w - 1) return 0;
        { int k, add = l == L_BASS || l == L_LEAD ? 2 : 1, any = 0;
          for (k = 0; k < add; k++) {
            int best = -1, bs = -1, jump = l == L_BASS ? (chance(35) ? 7 : 0) : l == L_CHORD ? 0 : (chance(50) ? 1 : -1) * (1 + ri(2));
            for (p = 1; p < w; p++) if (!on[p]) { int sc = ri(8) + 5 * on[(p + w - 1) % w] + 3 * on[(p + 1) % w] + ((p & 3) == 2 ? 3 : (p & 1) ? 1 : 0); if (sc > bs) { bs = sc; best = p; } }
            if (best < 0) break; on[best] = 1;
            for (i = best; i < NS; i += 16) { const ev_t *q = 0; int b, d;
                for (j = 0; j < NP; j++) if (m->e[i][j].vel) break; if (j < NP) continue;
                for (b = 1; b < 32 && !q; b++) for (j = 0; j < NP; j++) { const ev_t *e = &m->e[(i - b) & 63][j]; if (e->vel && !(e->fl & (F_HID | F_FX))) { q = e; break; } }
                if (!q) continue;
                d = q->deg + jump; if (l != L_BASS && l != L_CHORD) { if (d < 0) d += 2; if (d > 14) d -= 2; } else if (l == L_BASS && d > 9) d -= 7;
                put(m, i, d, l == L_CHORD ? 66 : 74, 2, (q->fl & (F_ABS | F_CHORD | F_SNAP)) | F_ADD, r); any = 1; } }
          return any; }
    }
    if ((r = top(m, F_ADD, 0))) { sweep(m, F_ADD, 0, r, 1); return 1; }
    r = top(m, F_CUT, 1) + 1; if (sweep(m, F_CUT, 0, r, 1)) return 1;
    if (n <= 1 || r > 8) return 0;
    { int k, cut = (n + 2) / 4, first = -1, any = 0; if (cut < 1) cut = 1;
      for (p = 0; p < w; p++) if (on[p]) { first = p; break; }
      for (k = 0; k < cut && n > 1; k++, n--) {            /* the in-between notes go first, the first note stays */
        int best = -1, bs = -1; for (p = 0; p < w; p++) if (on[p] && p != first) { int sc = ri(3) + ((p & 1) ? 12 : (p & 3) ? 6 : 0); if (sc > bs) { bs = sc; best = p; } }
        if (best < 0) break; on[best] = 0;
        for (i = best; i < NS; i += w) for (j = 0; j < NP; j++) { ev_t *e = &m->e[i][j]; if (e->vel && !(e->fl & F_HID)) { e->fl = (u8)((e->fl & ~F_ADD) | F_CUT | F_HID); e->th = (u8)r; any = 1; } } }
      return any; }
}
static int heard(const loop_t *l, int d, int t)    /* does ENERGY let this hit through? Under 30 the kit thins out, and at the bottom only the kick and the steady snare are left */
{
    static const u8 FL[ND] = {0, 3, 0, 0, 10, 5, 15, 18, 24, 20, 22, 22, 28, 28, 3, 26}; int en = l->knob[0], v = l->k.v[d][t] & 127; if (!v || l->k.th[d][t] > en) return 0; if (!(l->bank & 64)) return 1;
    if (en < FL[d]) return 0; if (en > 4 || (d != D_KICK && d != D_CLAP && d != D_SNARE)) return 1;
    return v >= 75 && (l->k.v[d][t] & 128 || ((d == D_KICK || (t & 7) == 4) && l->k.v[d][t & 15] && !l->k.th[d][t & 15]));      /* no fills, no ghost notes */
}
static int drum_hits(const kit_t *k, int en) { int d, i, n = 0; for (d = 0; d < ND; d++) for (i = 0; i < CUR.len[0]; i++) if (k->v[d][i] && k->th[d][i] <= en) n++; return n; }
static int busy_drums(kit_t *k, int dir)             /* up: ENERGY. down: one kind of percussion at a time, never the kick */
{
    static const u8 GO[] = {D_SNAP, D_BELL, D_TAMB, D_RIM, D_RIDE, D_SHAKE, D_CONGA, D_TOM, D_SNARE, D_HAT, D_CLAP}; int d, i, g, r = 0, usual = GR[S.groove].knob[0], v = CUR.knob[0], n;
    for (d = 0; d < ND; d++) for (i = 0; i < NS; i++) if (k->v[d][i] && k->th[d][i] > 128 && k->th[d][i] - 128 > r) r = k->th[d][i] - 128;
    if (dir > 0 && r) { for (d = 0; d < ND; d++) for (i = 0; i < NS; i++) if (k->th[d][i] == 128 + r) k->th[d][i] = 0; return 1; }
    if (dir > 0 || v > usual) {                      /* to the next setting of ENERGY, 18 apart from where the groove has it, that sounds different */
        int was = drum_hits(k, v), at = -1;
        for (n = usual; n <= 127; n += 18) if (dir > 0 ? n > v && at < 0 && drum_hits(k, n) > was : n < v && drum_hits(k, n) < was) at = n;
        if (at < 0 && dir < 0 && drum_hits(k, usual) == was) v = usual; else if (at < 0) return 0;
        if (at >= 0) { CUR.knob[0] = (u8)at; live_event(V_KNOB, 0, at, 0); return 1; } }
    for (g = 0; g < N(GO); g++) { n = 0; for (d = GO[g]; d <= (GO[g] == D_CONGA ? D_CONGLO : GO[g]); d++) for (i = 0; i < NS; i++) if (k->v[d][i] && !k->th[d][i]) { k->th[d][i] = (u8)(129 + r); if (i < CUR.len[0]) n++; } if (n) return 1; }
    return 0;
}
EX(hp_busy) void hp_busy(int l, int dir)            /* a layer's riff, busier (1) or simpler (-1) */
{
    int ok; if (l < 0 || l >= NL) return; used_hold[l] = 1; if (!dir || (!CUR.has[l] && !pend[l])) return;
    if (clip_play >= 0) unclip();
    touch(20 + l); ok = l == L_DRUM ? busy_drums(pend[l] ? &nx.k : &CUR.k, dir) : busy_mel(l, pend[l] ? &nx.m[l - 1] : &CUR.m[l - 1], dir);
    say(MSG_BUSY, l, (dir > 0 ? 1 : 0) | (ok ? 0 : 2));
}
static int dly_pct(int l)                           /* what it is; if nobody set it, about what its sound sends */
{
    int o = dly_own(l), v; if (o) return o - 1; if (!l) return 0; v = (int)(pt(l)->dly * (float)(CUR.ech ? CUR.ech - 1 : CUR.knob[3]) * (100.f / 64.f / 1.2f) + .5f); return v > 100 ? 100 : v;
}
static int rev_pct(int l) { int o = rev_own(l), v; if (o) return o - 1; if (!l) return 0; v = (int)(pt(l)->rev * (float)CUR.knob[3] * (100.f / 64.f / 1.4f) + .5f); return v > 100 ? 100 : v; }
EX(hp_reverb) void hp_reverb(int l, int n) { int v; if (l < 1 || l >= NL || !n) return; used_hold[l] = 1; if (!CUR.has[l]) return; v = rev_pct(l) + n * 2; v = v < 0 ? 0 : v > 100 ? 100 : v; touch(915 + l); lk_set(l, 0, REV, v + 1); if (rev_own(l) == v + 1) say(MSG_REV, l, v); }
EX(hp_delay) void hp_delay(int l, int n) { int v; if (l < 0 || l >= NL || !n) return; used_hold[l] = 1; if (!CUR.has[l]) return; v = dly_pct(l) + n * 2; v = v < 0 ? 0 : v > 100 ? 100 : v; touch(910 + l); lk_set(l, 0, DLY, v + 1); if (dly_own(l) == v + 1) say(MSG_DLY, l, v); }
EX(hp_delay_time) void hp_delay_time(int n) { int t = dly_time() + n; t = t < 1 ? 1 : t > 4 ? 4 : t; if (t != dly_time()) { touch(920); lk_set(0, 1, DLY, t); } say(MSG_DLYT, t, 0); }
EX(hp_level) void hp_level(int l, int n)              /* a layer's volume, by n steps */
{
    int v; if (l < 0 || l >= NL) return; used_hold[l] = 1; if (!CUR.has[l] || !n) return;
    v = level_of(l) + n; v = v < 0 ? 0 : v > 63 ? 63 : v; set_level(l, v); live_event(V_KNOB, 4 + l, v, 0); say(MSG_LEVEL, l, v);
}
static void taste(int l)                            /* a moment of a sound, when nothing is playing */
{
    int g = (int)(SR * .45f); layer_off(l);
    if (!l) { static const u8 D[3] = {D_KICK, D_CLAP, D_OPEN}; static u8 n; kit_sync(); hit(D_KICK, .9f); drum_hit(D[1 + (n++ & 1)], .7f); }
    else if (l == L_CHORD) play_chord(l, CUR.prog[0], .8f, g, -1); else note_on(l, pt(l), (float)note_for(l, 0), .85f, g, -1, 0);
}
static int missing(void) { int l; for (l = 0; l < NL; l++) if (!CUR.has[l] && !pend[l]) return l; return -1; }
static u32 last_change(int l) { return hn[l] ? hist_s[l][(hw[l] + NH - 1) % NH] : 0; }
static void riff_back(int l)
{
    int i, n = 0, one = 0, was; u32 s = 0; if (l >= 0) s = last_change(l); else { for (i = 0; i < NL; i++) if (last_change(i) > s) s = last_change(i); if (s <= hlost) s = 0; }
    if (!s) { say(MSG_UNDO, 2, 0); return; }
    for (i = 0; i < NL; i++) if ((l < 0 || l == i) && last_change(i) == s) { was = CUR.has[i] || pend[i]; new_loop(i, -1); n++; one = i; if (was && !CUR.has[i] && !pend[i]) say(MSG_LAYER, i, 0); else say(MSG_BACK, i, 0); }
    if (n > 1) say(MSG_BACK, NL, 0);
}
static void riffs(int l, int n, int fast)           /* l: the part, or -1 for the whole song */
{
    int i, m = missing(), any = 0; if (n < 0) { riff_back(l); return; }
    for (i = 0; i < NL; i++) any |= CUR.has[i] | pend[i];
    if (l < 0 && m >= 0 && (!fast || !any)) l = m;
    if (l >= 0) { S.sel = (u8)l; if (CUR.has[l] || pend[l]) new_loop(l, fast ? 1 : 0); else { new_loop(l, 1); say(MSG_LAYER, l, 1); } return; }
    hseq++; hjoin = 1; for (i = 0; i < NL; i++) if (CUR.has[i] || pend[i]) push_hist(i);
    for (i = 0; i < NL; i++) if (CUR.has[i] || pend[i]) new_loop(i, fast ? 1 : 0);
    hjoin = 0; say(fast ? MSG_NEW : MSG_VARY, NL, 0);
}
EX(hp_turn) void hp_turn(int e, int n, int fast)     /* a knob: n clicks; fast: spun */
{
    if (!n) { int l; if (fast == 2) for (l = 0; l < NL; l++) if (held[l]) used_hold[l] = 1; return; } edit_fit();      /* (there and back again: still a turn, so letting go of the button is no tap) */
    if (e == E_NEW) { int l; for (l = 0; l < NL; l++) if (held[l]) { used_hold[l] = 1; riffs(l, n, fast); return; }
        if (page == P_EDIT) { hp_busy(S.sel, n > 0 ? 1 : -1); return; }      /* the part on the page: busier or simpler */
        riffs(-1, n, fast); }
    else if (e == E_GROOVE) { int l; for (l = 0; l < NL; l++) if (held[l]) {       /* a layer's sound: the animal's own first, then everyone else's */
            used_hold[l] = 1; S.sel = (u8)l; sound_turn(l, n); if (!playing) taste(l); return; }
        if (page == P_EDIT) { sound_turn(S.sel, n); if (!playing) taste(S.sel); return; }
        l = S.groove + (n > 0 ? 1 : -1); if (l < 0) l = 8; if (l > 8) l = 0; load_groove(l); }
    else if (e == E_CHAR) { int f; if (page == P_SHELF) { shelf_face = (u8)((shelf_face + (n > 0 ? 1 : NC - 1)) % NC); return; } if (page == P_KEEP) return;
        for (f = 0; f < NL; f++) if (held[f]) { used_hold[f] = 1; who_plays(f, n); return; }
        if (page == P_EDIT) { edit_page(n); return; }
        f = ((face_next >= 0 ? face_next : gl_wait ? gl.face : CUR.face) + (n > 0 ? 1 : NC - 1)) % NC; if (gl_wait) { keep_live(&gl); CUR = gl; gl_wait = 0; }
        if (playing) face_next = f == CUR.face ? -1 : f; else go_face(f); say(MSG_CHAR, f, 0); }
    else if (e >= E_K1 && e <= E_K4) { int k = e - E_K1, v;
        if (page == P_EDIT && epage == EP_ENV) { for (v = 1; v < NL; v++) if (held[v]) { used_hold[v] = 1; if (S.sel != v) edit_layer(v); env_turn(v, k == 2 ? E_SUS : ENVK[k], n); return; } }      /* on its own page, holding the instrument turns DECAY into SUSTAIN */
        if (k == 0) for (v = 0; v < NL; v++) if (held[v]) { hp_level(v, n * 2); return; }
        if (k) for (v = 1; v < NL; v++) if (held[v]) { static const u8 W[4] = {0, 0, 0, E_REL}; used_hold[v] = 1; S.sel = (u8)v; if (k == 1) { if (fast == 2) hp_delay_time(n); else hp_delay(v, n); return; } if (k == 2) { hp_reverb(v, n); return; } env_turn(v, W[k], n); say(MSG_ENV, v, W[k]); return; }      /* an instrument held: its delay (fast is 2: a click by itself, the time all parts share), reverb and release */
        if (fx_held >= 0 && !held[B_PLAY] && !held[0]) { fx_strength(fx_held, n); return; }      /* an effect's key held: how strong it is */
        if (held[B_PLAY] && k == 0) { v = CUR.bpm + n; CUR.bpm = (u16)(v < 60 ? 60 : v > 180 ? 180 : v); S.bpmset = 1; glide_n = 0; used_hold[B_PLAY] = 1; say(MSG_SPEED, CUR.bpm, 0); return; }
        if (page == P_EDIT) { edit_knob(k, n); return; }
        if (page == P_SETUP && skey) { u8 *q = &CUR.lkey[skey]; int ky, mj; if (k > 2) return; touch(70 + k); if (k == 2) { *q = *q ? 0 : (u8)(1 + CUR.key + 12 * (CUR.maj == 1 || CUR.maj == 4)); layer_off(skey); say(MSG_LKEY, skey, *q); return; }
            ky = *q ? (*q - 1) % 12 : CUR.key; mj = *q ? (*q - 1) / 12 : CUR.maj == 1 || CUR.maj == 4; if (k == 0) ky = (ky + (n > 0 ? 7 : 5)) % 12; else if (mj != (n > 0)) { mj = n > 0; ky = (ky + (n > 0 ? 3 : 9)) % 12; }
            *q = (u8)(1 + ky + 12 * mj); layer_off(skey); return; }
        if (page == P_SETUP) { if (k == 1 && CUR.maj > 1) { CUR.maj = CUR.maj == 4; } if (k == 0) CUR.key = (u8)((CUR.key + (n > 0 ? 7 : 5)) % 12); else if (k == 1) { if (CUR.maj != (n > 0)) { CUR.maj = n > 0; CUR.key = (u8)((CUR.key + (n > 0 ? 3 : 9)) % 12); } } else if (k == 2) { v = CUR.bpm + n; CUR.bpm = (u16)(v < 60 ? 60 : v > 180 ? 180 : v); S.bpmset = 1; glide_n = 0; } if (k < 2) { S.keyset = 1; all_off(); } return; }
        if (mix_on && k) { int was = eq_now(--k); v = was + n * 3; v = v < 0 || (was > 0 && v < 2) ? 0 : v > 127 ? 127 : v; if ((was < 64) != (v < 64) || (v > 62 && v < 66)) { if (was != 64 || v == 64) v = 64; } eq[k] = (u8)v; eq_mine |= (u8)(1 << k); live_event(V_MIX, k, v, 0); say(MSG_KNOB, 4 + k, v); return; }
        v = CUR.knob[k] + n * 3; CUR.knob[k] = (u8)(v < 0 ? 0 : v > 127 ? 127 : v); if (!k) CUR.bank |= 64; live_event(V_KNOB, k, CUR.knob[k], 0); say(MSG_KNOB, k, CUR.knob[k]); }
}

/* BUILD, a step at a time: buildp goes from 0 to 1 in four bars, or in what the octave buttons made of them */
static int bass_out(u32 s)                          /* where the bass steps aside */
{
    switch (CUR.face) { case C_LEROY: return buildp > .75f; case C_STRETCH: return 0; case C_HUMPHREY: return (s * 7u & 15u) < (u32)(buildp * 17.f); case C_SSSVEN: return buildp > .25f; case C_SQUELCH: return buildp > .5f; case C_TOCO: return buildp > .6f; default: return buildp > .5f; }
}
static float build_inc(void) { return 1.f / 64.f / halves(cur_t[M_BUILD]); }
static void build_step(u32 s)
{
    int f = CUR.face; int dv = buildp < .25f ? 4 : buildp < .5f ? 2 : 1; float b = buildp; u32 on = s % (u32)dv == 0; int root = chord_at(s), g1 = (int)(step_samples() * 1.2f); use_key(0);
    if (f == C_TUSK) { if (on) drum_hit(D_SNARE, .35f + .55f * b); if (CUR.has[L_CHORD] && !CUR.mute[L_CHORD] && s % 2 == 0 && b > .25f) play_chord(L_CHORD, root, .4f + .3f * b, g1, -1); }
    else if (f == C_LEROY) { if (on) drum_hit(D_CLAP, .4f + .5f * b); if (!(s & 1) || b > .5f) { int k = (int)(b * 64.f + .5f) % 16 + (int)(b * 4.f) * 2; note_on(L_LEAD, &PATCH[C_LEROY][2][1], (float)(CUR.key + 48 + semi(k)), .45f + .45f * b, g1, -1, 0); } }
    else if (f == C_STRETCH) { if (on) drum_hit(D_TOM, .4f + .5f * b); if (b > .25f && (s % 3 == 0 || (b > .6f && (s & 1)))) drum_hit(D_BELL, .35f + .5f * b); if (b > .75f) drum_hit(D_SNARE, .3f + .5f * b);
        if (!(s & 1)) note_on(L_CANDY, &PATCH[C_STRETCH][2][0], (float)(CUR.key + 36) + b * 24.f, .3f + .5f * b, (int)(step_samples() * 2.f), -1, 0); }
    else if (f == C_HUMPHREY) { if (on) note_on(L_CANDY, &PATCH[C_HUMPHREY][3][1], (float)(CUR.key + 60 + (b > .75f ? 7 : 0)), .5f + .45f * b, (int)(step_samples() * (dv > 1 ? 1.3f : .7f)), -1, 0); if (s % (u32)(dv * 2) == 0) drum_hit(D_CLAP, .3f + .5f * b); }
    else if (f == C_SSSVEN) { if (b >= .2f && on) { note_on(L_CANDY, &FXP, 36, .55f + .45f * b, 0, -1, X_RUMBLE); duck = .6f * hitg; } }
    else if (f == C_TOCO) { if (on) drum_hit(D_TOM, .4f + .55f * b); if (!(s & 3)) drum_hit(D_BELL, .5f + .4f * b); if (b > .5f && (s & 1)) drum_hit(D_SNAP, .3f + .5f * b);
        if (b > .5f && !(s & 7)) note_on(L_CANDY, &PATCH[C_TOCO][3][1], (float)(CUR.key + 72), .35f + .4f * b, (int)(step_samples() * (b > .75f ? 6.f : 3.f)), -1, 0); }
    else { if (on) drum_hit(D_SNARE, .25f + .45f * b); if (b > .5f && CUR.has[L_BASS] && !CUR.mute[L_BASS] && (b > .75f || !(s & 1))) { static const u8 U[8] = {0, 0, 7, 0, 4, 0, 7, 9}; ev_t e = {0}; e.deg = (i8)U[s & 7]; e.vel = (u8)(s & 2 ? 124 : 96); e.len = 3; fire_riff(L_BASS, &e, s, 1.f); } }
    buildp += build_inc(); if (buildp > 1.f) buildp = 1.f;
}
/* ROLL: a snare over everything else, which plays on. On the grid, so another speed falls into place; the beat a little stronger than what is between */
static void roll_hit(float v, float own)
{
    static const float G[NC * 2 + 2] = {1.3f, 1.3f, .7f, .7f, 1.25f, 1.25f, 1.6f, 1.6f, 1.35f, 1.35f, .9f, .55f, 1.3f, 1.3f, 1.6f, 1.6f};      /* by kit: every snare as loud against its loop as the next */
    float g = fxs(M_ROLL) * (kit_now < NC * 2 + 2 ? G[kit_now] : 1.f); if (v * g <= own) return; hitg = g; drum_hit(D_SNARE, v); hitg = 1.f;
}
static void roll_step(u32 s, float own)             /* own: how hard the loop's own snare hits here; the louder one is heard */
{
    static const u8 EV[4] = {4, 2, 1, 1}; int t = fx_fit(M_ROLL, cur_t[M_ROLL]); if (s % EV[t + 1]) return;
    roll_hit(!(s & 3) ? 1.f : !(s & 1) ? .92f : .84f, own); if (t == 2) roll_mid = (ev_at(s) + ev_at(s + 1)) * .5f;
}
/* the sequencer: everything that falls on step s */
static void step(u32 s)
{
    int d, l, i, en = CUR.knob[0], bar0 = !(s & 15), f, alone; float hum, rest, w, snr = 0;
    roll_mid = -1.f;
    if (bar0) bar_line(); if (!(s & 3)) count_tops();
    en = CUR.knob[0]; moves_step(s); run_queued(s); f = CUR.face; sig_on = move_on[M_SIG]; alone = sig_on && (f == C_TUSK || f == C_LEROY); rest = alone ? 1.f - fxs(M_SIG) : 1.f;      /* rest: a solo that is not at full strength leaves the others in, quieter */
    if (!(s & 3)) bph = 0;
    if (glide_n) { CUR.bpm = (u16)((int)CUR.bpm + (bpm_to - (int)CUR.bpm) / glide_n); glide_n--; }
    hush = drop_wait && f == C_HUMPHREY && (s & 15) >= 12; if (hush) { if (building) buildp += build_inc(); return; }
    if (s < solo_to) { if (!(s & 1)) { static const u8 R[2] = {0, 7}; int r = chord_at(s); if (r > 3) r -= 7; layer_off(L_BASS); note_on(L_BASS, &PATCH[C_STRETCH][0][1], (float)note_for(L_BASS, r + R[s >> 1 & 1]), 1.f, (int)(step_samples() * 1.6f), -1, 0); } return; }
    if (CUR.has[L_DRUM] && !CUR.mute[L_DRUM] && !(alone && cur_s[M_SIG] == 100)) {
        int t = (int)(s % CUR.len[L_DRUM]), anyk = 0; for (i = 0; i < 48; i++) if (CUR.lk[i].v && CUR.lk[i].l == 0 && CUR.lk[i].s == t) anyk = 1;
        for (d = 0; d < ND; d++) { int v = CUR.k.v[d][t] & 127; if (!heard(&CUR, d, t) || (CUR.dmute >> d & 1)) continue;
            w = rest;                               /* what an effect takes out stays in, quieter, as far as it is not at full strength */
            if (d == D_KICK && building && !(f == C_SSSVEN && buildp < .2f) && !(f == C_STRETCH && buildp < .5f)) w *= 1.f - fxs(M_BUILD); if (d == D_KICK && move_on[M_NOKICK]) w *= 1.f - fxs(M_NOKICK);
            if (building && buildp > .5f && (d == D_CLAP)) w *= 1.f - fxs(M_BUILD);
            if (sig_on && f == C_TOCO && (d == D_CONGA || d == D_CONGLO || d == D_SNAP)) w *= 1.f - fxs(M_SIG);
            if (move_on[M_FILL] && (d == D_CLAP || d == D_CONGA || d == D_RIM)) w *= 1.f - fxs(M_FILL);
            if (w <= 0) continue;
            hum = .94f + .06f * (float)ri(100) * .01f; if (anyk) { int o = lk_get(0, t, d << 4); if (o && !chance(o)) continue; note_kt = lk_get(0, t, 2 | d << 4); } if (d == D_SNARE) snr = w * hum * (float)v * (1.f / 127.f); hitg = w; drum_step(d, (float)v * (1.f / 127.f) * hum); hitg = 1.f; }
    }
    if (move_on[M_ROLL] && !roll_kept) roll_step(s, snr);
    if (sig_on && f == C_TOCO) { char c = CSOLO[s & 31]; int q = c == 'c' ? D_CONGA : c == 'l' ? D_CONGLO : c == 'b' ? D_SNAP : c == 't' ? D_TOM : 0; if (q) { hitg = fxs(M_SIG); hit(q, .72f + .28f * (float)ri(100) * .01f); hitg = 1.f; } }
    if (move_on[M_FILL]) { static const u8 F[NC][16] = {{D_SNARE, 0, D_SNARE, D_SNARE, 0, D_SNARE, D_TOM, 0, D_SNARE, D_TOM, 0, D_CONGLO, D_SNARE, D_SNARE, D_SNARE, D_SNARE},
            {D_TOM, 0, D_TOM, D_SNARE, 0, D_TOM, D_BELL, 0, D_SNARE, D_SNARE, D_TOM, 0, D_TOM, D_TOM, D_SNARE, D_SNARE}, {D_CONGA, D_CONGA, 0, D_CONGLO, 0, D_RIM, D_CONGA, 0, D_CONGLO, 0, D_CONGA, D_CONGA, D_SNAP, D_CONGA, D_CONGLO, D_CLAP},
            {D_RIM, 0, 0, D_RIM, 0, 0, D_RIM, 0, D_TOM, 0, D_RIM, D_TOM, 0, D_RIM, D_TOM, D_CLAP}, {D_CLAP, 0, D_CLAP, 0, 0, D_CLAP, 0, D_CLAP, D_SNARE, D_CLAP, 0, D_CLAP, D_SNARE, D_CLAP, D_SNARE, D_CLAP},
            {D_SNARE, D_TOM, 0, D_SNARE, D_TOM, 0, D_CONGA, D_CONGLO, D_SNARE, 0, D_TOM, D_TOM, D_SNARE, D_SNARE, D_TOM, D_CONGLO},
            {D_TOM, 0, D_TOM, D_SNAP, 0, D_TOM, D_CONGA, 0, D_SNAP, D_SNAP, D_CONGA, 0, D_TOM, D_TOM, D_TOM, D_CONGLO}}; int q = F[f][s & 15]; if (q) { hitg = fxs(M_FILL); hit(q, .7f + .02f * (float)(s & 15)); hitg = 1.f; } }
    if (building) { hitg = fxs(M_BUILD); build_step(s); hitg = 1.f; }
    if (sig_on && f == C_LEROY) { char c = SLAP[s >> 4 & 1][s & 15]; if (c != '.') { int r = chord_at(s); if (r > 3) r -= 7; layer_off(L_BASS); note_on(L_BASS, &PATCH[C_LEROY][0][1], (float)note_for(L_BASS, r + (c == 'o' ? 7 : c - '0')), (s & 3) ? .8f : 1.f, (int)(step_samples() * .8f), -1, 0); } }
    for (l = 1; l < NL; l++) if (CUR.has[l] && (!CUR.mute[l] || (alone && f == C_TUSK && mine[M_SIG] && (l == L_CHORD || l == L_LEAD))) && !(alone && ((f == C_LEROY && l == L_BASS) || (cur_s[M_SIG] == 100 && (f == C_LEROY || (l != L_CHORD && l != L_LEAD))))) && !(building && l == L_BASS && cur_s[M_BUILD] == 100 && bass_out(s))) {
        const ev_t *e = CUR.m[l - 1].e[s % CUR.len[l]];
        { int t = (int)(s % CUR.len[l]), o = lk_get(l, t, 0); if (o && !chance(o)) continue; note_tone = (float)lk_get(l, t, 1) * .06f; }
        for (i = 0; i < NP; i++) if (e[i].vel && !(e[i].fl & F_HID)) { int solo = alone && f == C_TUSK && (l == L_CHORD || l == L_LEAD); hitg = solo ? 1.f : building && l == L_BASS && bass_out(s) ? rest * (1.f - fxs(M_BUILD)) : rest; fire_riff(l, &e[i], s, solo ? 1.12f : 1.f); hitg = 1.f; } note_tone = 0; }
    if (npn && !offer && s > plast_end + 16u) { for (i = 0, d = 0; i < 16; i++) d |= ks[i].down; if (!d) { offer = 1; offer_t = s; } }
    if (offer && s > offer_t + 64u) { offer = 0; npn = 0; }
}
static void clip_events(void)
{
    clip_t *c; bar_t *b; float at = (float)(ph - (double)((stepn ? stepn - 1 : 0) / 16u * 16u));
    if (clip_play < 0) return; c = &clips[clip_play]; if (!c->perf) return; b = &c->b[clip_bar];
    while (clip_ev < b->ne && b->e[clip_ev].at <= at + .02f) { evt_t *e = &b->e[clip_ev++];
        if (e->type == V_NOTE) { if (e->a == L_DRUM) hit(e->b & 15, .82f); else { ev_t n = {0}; n.deg = (i8)e->b; n.vel = 104; n.len = e->c; n.fl = (u8)(F_ABS | (e->a == L_CHORD ? F_CHORD : 0)); fire_note(e->a, &n, stepn, 1.f); } }
        else if (e->type == V_KNOB) { if (e->a >= 4) set_level(e->a - 4, e->b); else CUR.knob[e->a & 3] = e->b; } else if (e->type == V_MOVE) { if (e->a < NM && !players(e->a)) { by_clip = 1; if (e->a == M_ROLL && e->b) { if (move_on[M_ROLL] && roll_kept != !e->c) do_move(M_ROLL, 0); roll_kept = !e->c; } if (e->a == M_DROP && drop_wait != 2) drop_lv = e->c & 31; do_move(e->a, e->b); by_clip = 0; } } else if (e->type == V_MIX) { if (e->a < 3 && e->b < 128) eq_clip[e->a] = e->b; } else if (e->type == V_FX) { if (e->a < NM && !players(e->a)) { cur_t[e->a] = (i8)fx_fit(e->a, (e->b & 15) - 8); cur_s[e->a] = (u8)(e->c < 10 ? 10 : e->c > 100 ? 100 : e->c); } } else if (e->type == V_MUTE) { int i; for (i = 0; i < NL; i++) CUR.mute[i] = (e->a | drop_cl) >> i & 1; }
        else if (e->type == V_DMUTE) CUR.dmute = (u16)(e->a | e->b << 8); }
}

/* ================================================================ the mix */
#define BK 128
static float ol[BK], or_[BK], dl_[BK], dr_[BK], ml[BK], mr[BK], sd[BK], srv_[BK], wl[BK], wr[BK], lim = 1.f, vol = .8f, tonez, swl = 1.f, swh = 0.f;
static svf_t fl[2], fh[2], fl2[2], fh2[2];
EX(hp_left) float *hp_left(void) { return ol; }
EX(hp_right) float *hp_right(void) { return or_; }
EX(hp_volume) void hp_volume(float v) { vol = v * v * 1.25f; }
static float bl_[BK], br_[BK], bph = 1.f, bg = 1.f;               /* the bass on its own, and its pump: 0 on the beat, open again by the off-beat */
static float lg[NL] = {1.f, 1.f, 1.f, 1.f, 1.f}, dc[2], hpc = 16.f;
/* STUTTER, and ROLL in clips from before it was a snare roll: the sample to play. Left alone the slices are whole samples long, as in every loop kept so far; once the timing was
 * changed they are exact, and counted from where the effect began, so any speed falls on the beat */
static void slice(u32 rel, int t, int set, float l, float r, float *a, float *b)
{
    u32 bs = (u32)st_len; int h; double p, o; float e = 1.f; if (bs < 64) bs = 64; h = !(move_on[M_ROLL] && roll_kept) ? 0 : rel > bs * 4u ? 2 : rel > bs * 2u ? 1 : 0;
    p = set ? (double)st_len * (double)halves(t + h) : (double)(bs >> h); *a = l; *b = r; if ((double)rel < (set ? p : (double)bs)) return;
    o = (double)rel - (set ? 0. : (double)bs); o -= p * (double)(u32)(o / p); if (o < 0) o = 0; if (o < 60.) e = (float)o / 60.f; else if (p - o < 60.) e = (float)(p - o) / 60.f; *a = RG[0][(u32)o & (RL - 1)] * e; *b = RG[1][(u32)o & (RL - 1)] * e;
}
/* Three bands, split at 250 Hz and 2.5 kHz, 24 dB an octave, so that a band turned all the way down is gone. With all three in the middle the sound does not go through here at all */
static float eq_g[3] = {1.f, 1.f, 1.f}, eq_w; static svf_t eqf[2][7]; static u8 eq_run;
static float eq_gain(int v) { float g = (float)v * (1.f / 64.f); return v > 64 ? g : g * g; }      /* up to twice as loud */
static int eq_set(void) { int b, on = 0; for (b = 0; b < 3; b++) on |= eq_now(b) != 64 || eq_g[b] != 1.f; if (!on && eq_w <= 0) { eq_run = 0; return 0; } if (!eq_run) { memset(eqf, 0, sizeof eqf); eq_run = 1; } return on ? 2 : 1; }
static float eq_one(svf_t *f, const svc_t *c, const svc_t *d, float x)
{
    float lo, hi, md, bp, h; svr(&f[0], c, x, &lo, &bp, &hi); svr(&f[1], c, lo, &lo, &bp, &h); svr(&f[2], c, hi, &h, &bp, &hi);
    svr(&f[3], d, lo, &lo, &bp, &h); lo += h - bp;      /* the lows, turned in phase like the rest */
    svr(&f[4], d, hi, &md, &bp, &h); svr(&f[5], d, md, &md, &bp, &x); svr(&f[6], d, h, &x, &bp, &h); return h * eq_g[0] + md * eq_g[1] + lo * eq_g[2];
}
static float dly_a[NL] = {-1.f, -1.f, -1.f, -1.f, -1.f}, rev_a[NL] = {-1.f, -1.f, -1.f, -1.f, -1.f};      /* below 0: as the sound has it */
static void seg(u32 n, u32 at)
{
    u32 i; int k, f = CUR.face, sg = playing && move_on[M_SIG]; float kn = CUR.knob[3] * (1.f / 64.f), up2 = kn > 1.f ? kn - 1.f : 0, all = up2 * up2 * .55f, dry = 1.f - .5f * up2 * up2, sp = (CUR.ech ? CUR.ech - 1 : CUR.knob[3]) * (1.f / 64.f), sgs = fxs(M_SIG), big = sig_on && f == C_TUSK ? 1.f + .7f * sgs : 1.f, wet = kn * big, depth = (.22f + CUR.knob[2] * (1.f / 127.f) * .5f) * STYLE[who_of(&CUR, 0)].pump, kd = decay(.085f), *L = ol + at, *R = or_ + at;
    int pumped = playing && CUR.pump && CUR.has[L_BASS]; float bst = 1.f / (step_samples() * 2.f); if (pumped) { memset(bl_, 0, n * 4); memset(br_, 0, n * 4); }
    float tape_d = 1.f / (step_samples() * 9.f * halves(cur_t[M_TAPE])), mixg = fxs(st_mode == 2 ? M_TAPE : st_mode == 3 ? M_SIG : move_on[M_ROLL] && roll_kept ? M_ROLL : M_STUT), ech = fxs(M_ECHO), ech_s = (float)dly_time(); static u32 ech_n;
    memset(dl_, 0, n * 4); memset(dr_, 0, n * 4); memset(ml, 0, n * 4); memset(mr, 0, n * 4); memset(sd, 0, n * 4); memset(srv_, 0, n * 4); memset(wl, 0, n * 4); memset(wr, 0, n * 4);
    svc_t e1, e2; float eqt[3]; int eqs = eq_set(), dt_ = 0; if (eqs) { svc(&e1, 250.f, .70711f); svc(&e2, 2500.f, .70711f); for (k = 0; k < 3; k++) eqt[k] = eq_gain(eq_now(k)); }
    for (k = 0; k < NL; k++) { int o = dly_own(k), q; dly_a[k] = o ? (float)(o - 1) * .01f : -1.f; q = o - 1; if (q > dt_) dt_ = q; o = k ? rev_own(k) : 0; rev_a[k] = o ? (float)(o - 1) * .01f : -1.f; }
    kit_sync(); wob_hz = (float)CUR.bpm * (1.f / 30.f);
    { float ac = 0, am = 1.f, oth = 1.f, cu = 0; u32 st = stepn ? stepn - 1 : 0;           /* what the moves do to the sounds themselves */
      if (f == C_SQUELCH) { if (building) ac = buildp * 2.7f * fxs(M_BUILD); else if (playing && st < low_to) ac = -.5f; if (sg) ac = .8f * sgs; }
      if (sg && f == C_HUMPHREY) { static const u8 H[16] = {1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 0, 1}; cu = 1.5f * sn(wrap((float)(st & 63) * (1.f / 3.f))) + .4f; am = H[st & 15] ? 1.25f : .12f; oth = .5f; if (sgs < 1.f) { cu *= sgs; am = 1.f + (am - 1.f) * sgs; oth = 1.f - .5f * sgs; } }
      acid_open += (ac - acid_open) * (ac < acid_open - 1.f ? 1.f : .15f); lay_cut[L_BASS] += (cu - lay_cut[L_BASS]) * .2f; lay_amp[L_BASS] += (am - lay_amp[L_BASS]) * .5f; for (k = 2; k < NL; k++) lay_amp[k] += (oth - lay_amp[k]) * .2f;
      { float t = playing ? (float)(st & 127) * (1.f / 128.f) : 0; for (k = 1; k < NL; k++) { static const u8 AT[5] = {0, 0, 45, 90, 20}; wander[k] += ((playing ? sn(wrap(t + (float)AT[k] * .01f)) : 0) - wander[k]) * .02f; } }      /* eight bars round, each layer somewhere else on the way */
      sigv += ((sg && f == C_SSSVEN ? sgs : 0.f) - sigv) * (sg ? .0008f : .05f) * (float)n * (1.f / 64.f); }
    for (k = 0; k < NL; k++) lg[k] += (gain_of(k) - lg[k]) * .12f;
    drum_render(dl_, dr_, srv_, n, .5f * kn, all); for (i = 0; i < n; i++) { dl_[i] *= lg[0]; dr_[i] *= lg[0]; srv_[i] *= lg[0]; }
    for (k = 0; k < NV; k++) if (vo[k].on) voice_render(&vo[k], pumped && vo[k].layer == L_BASS ? bl_ : ml, pumped && vo[k].layer == L_BASS ? br_ : mr, sd, srv_, n, LEVEL[vo[k].layer] * lg[vo[k].layer], dly_a[vo[k].layer] < 0 ? sp * big : -1.2f * dly_a[vo[k].layer], rev_a[vo[k].layer] < 0 ? wet : -1.4f * rev_a[vo[k].layer], all);
    if (dly_a[0] > 0) for (i = 0; i < n; i++) sd[i] += (dl_[i] + dr_[i]) * (.3f * dly_a[0]);
    if (move_on[M_ECHO]) for (i = 0; i < n; i++) sd[i] += (dl_[i] + dr_[i] + ml[i] + mr[i]) * (.38f * ech);
    { static const u8 ES[4] = {4, 3, 2, 1}; if (move_on[M_ECHO]) ech_n = (u32)(i32)(step_samples() * 32.f); else ech_n = ech_n > n ? ech_n - n : 0; if (ech_n) ech_s = (float)ES[fx_fit(M_ECHO, cur_t[M_ECHO]) + 1]; }      /* what still rings when it goes off rings out as it was */
    { float fb = .3f + .16f * sp, q = .3f + .35f * (float)dt_ * .01f; if (dt_ && q > fb) fb = q; echo(sd, wl, wr, n, step_samples() * ech_s, move_on[M_ECHO] ? .72f - (.72f - fb) * (1.f - ech) : fb); }
    room(srv_, wl, wr, n, rev_size());
    { float t = CUR.knob[1] * (1.f / 127.f), a = t < .47f ? 170.f * ex2(t * (1.f / .47f) * 6.7f) : 18000.f, b = t > .53f ? 24.f * ex2((t - .53f) * (1.f / .47f) * 6.6f) : 16.f; svc_t c, h; float x, bp, hp, lo, bs = 1.f / (step_samples() * 32.f), bl = bs / halves(cur_t[M_LOW]), bh = bs / halves(cur_t[M_HIGH]);
      swl += move_on[M_LOW] ? -(float)n * bl : (float)n * bs * 24.f; swl = clampf(swl, 0, 1); swh += move_on[M_HIGH] ? (float)n * bh : -(float)n * bs * 24.f; swh = clampf(swh, 0, 1);
      { float s = 200.f * ex2((swl + (1.f - swl) * (1.f - fxs(M_LOW))) * 6.5f), g = 20.f * ex2(swh * 6.9f * fxs(M_HIGH)), u = building ? 20.f * ex2(buildp * 4.9f * STYLE[f].climb * fxs(M_BUILD)) : 16.f; if (building && f == C_SSSVEN) { float z = 16000.f * ex2(-buildp * 5.6f * fxs(M_BUILD)); if (z < a) a = z; } if (sigv > .01f) { float z = 18000.f * ex2(-sigv * 2.3f); if (z < a) a = z; z = 30.f * ex2(sigv * 6.4f); if (z > b) b = z; } if (swl < 1 && s < a) a = s; if (g > b && swh > 0) b = g; if (u > b) b = u; }
      lpc += (a - lpc) * .08f; hpc += (b - hpc) * .08f; svc(&c, lpc, .95f); svc(&h, hpc, .95f);
      for (i = 0; i < n; i++) { float g = 1.f - depth * duck, l, r, p, dl, dr; duck *= kd;
        l = dl_[i] * .62f + (ml[i] * dry + wl[i] * .8f) * g; r = dr_[i] * .62f + (mr[i] * dry + wr[i] * .8f) * g; if (pumped) { float t = bph * bph * (3.f - 2.f * bph); bph += bst; if (bph > 1.f) bph = 1.f; bg += (t * t - bg) * .012f; l += bl_[i] * bg; r += br_[i] * bg; } dc[0] += (l - dc[0]) * .0012f; l -= dc[0]; dc[1] += (r - dc[1]) * .0012f; r -= dc[1]; if (move_on[M_ECHO]) { l *= 1.f - .25f * ech; r *= 1.f - .25f * ech; }
        if (sigv > .003f) { static float C[2][64]; static u32 cp; float h1 = noise() * sigv * .16f; l += h1; r += h1; h1 = l + C[0][cp & 63] * .86f * sigv; C[0][cp & 63] = h1; l = h1 * (1.f - .5f * sigv); h1 = r + C[1][(cp + 9) & 63] * .86f * sigv; C[1][cp & 63] = h1; r = h1 * (1.f - .5f * sigv); cp++; }
        hushg += ((hush ? 0.f : 1.f) - hushg) * .02f; l *= hushg; r *= hushg;
        if (lpc < 17000.f) { svr(&fl[0], &c, l, &l, &bp, &hp); svr(&fl[1], &c, r, &r, &bp, &hp); }
        if (hpc > 18.f) { svr(&fh[0], &h, l, &lo, &bp, &x); l = x; svr(&fh[1], &h, r, &lo, &bp, &x); r = x; }
        dl = l; dr = r;
        if (st_mode == 1) {             /* catch the next slice as it goes by, then repeat it; ROLL halves it as it goes */
            u32 rel = rw - st_at; int t = cur_t[move_on[M_ROLL] && roll_kept ? M_ROLL : M_STUT]; float a, b, c, d; if (rel < RL && (float)rel < st_len * 2.f + 64.f) { RG[0][rel] = l; RG[1][rel] = r; }      /* a whole beat, so that it can get slower later */
            if (t != st_t) { slice(rel, st_t, st_set, l, r, &a, &b); slice(rel, t, 1, l, r, &c, &d); st_jl += a - c; st_jr += b - d; st_t = (i8)t; st_set = 1; }      /* another speed: from where it would be by now, and without a click */
            slice(rel, t, st_set, dl, dr, &l, &r); if (st_set) { l += st_jl; r += st_jr; st_jl *= .97f; st_jr *= .97f; if (st_jl * st_jl + st_jr * st_jr < 1e-12f) st_jl = st_jr = 0; } }
        else if (st_mode == 3) { u32 q = (u32)tape_p; float fr = tape_p - (float)q; RG[0][rw & (RL - 1)] = l; RG[1][rw & (RL - 1)] = r;       /* half speed, a stretched tape; it skips a whole bar when it falls too far behind */
            l = RG[0][q & (RL - 1)] * (1 - fr) + RG[0][(q + 1) & (RL - 1)] * fr; r = RG[1][q & (RL - 1)] * (1 - fr) + RG[1][(q + 1) & (RL - 1)] * fr;
            tape_p += tape_v; lag += 1.f - tape_v; if (tape_v > .5f) { tape_v -= 1.f / (step_samples() * 4.f); if (tape_v < .5f) tape_v = .5f; } { float bar = step_samples() * 16.f; if (lag > bar && lag > (float)RL * .4f) { lag -= bar; tape_p += bar; } } if (tape_p >= RL) tape_p -= RL; }
        else if (st_mode == 2) { u32 q = (u32)tape_p; float fr = tape_p - (float)q; RG[0][rw & (RL - 1)] = l; RG[1][rw & (RL - 1)] = r; l = RG[0][q & (RL - 1)] * (1 - fr) + RG[0][(q + 1) & (RL - 1)] * fr; r = RG[1][q & (RL - 1)] * (1 - fr) + RG[1][(q + 1) & (RL - 1)] * fr; tape_p += tape_v; if (tape_p >= RL) tape_p -= RL; tape_v -= tape_d; if (tape_v < 0) { tape_v = 0; } l *= clampf(tape_v * 5.f, 0, 1); r *= clampf(tape_v * 5.f, 0, 1); }
        else { RG[0][rw & (RL - 1)] = l; RG[1][rw & (RL - 1)] = r; }
        if (st_mode) { if (mixz < 0) mixz = mixg; else if (mixz != mixg) { mixz += (mixg - mixz) * .002f; if (mixz - mixg < .002f && mixg - mixz < .002f) mixz = mixg; } if (mixz < 1.f) { l = dl + (l - dl) * mixz; r = dr + (r - dr) * mixz; } }      /* its strength: how much of the music stays */
        rw++; if (eqs) { float a = l, b = r; for (k = 0; k < 3; k++) { eq_g[k] += (eqt[k] - eq_g[k]) * .002f; if (eq_g[k] - eqt[k] < .0005f && eqt[k] - eq_g[k] < .0005f) eq_g[k] = eqt[k]; } eq_w += eqs == 2 ? .003f : -.003f; eq_w = clampf(eq_w, 0, 1); a = eq_one(eqf[0], &e1, &e2, l); b = eq_one(eqf[1], &e1, &e2, r); l += (a - l) * eq_w; r += (b - r) * eq_w; }
        l *= .92f; r *= .92f; p = l < 0 ? -l : l; { float q = r < 0 ? -r : r; if (q > p) p = q; } p = p > .82f ? .82f / p : 1.f; lim += p < lim ? (p - lim) * .06f : (p - lim) * .00012f; l = sat(l * lim * 1.06f); r = sat(r * lim * 1.06f);
        L[i] = l * vol; R[i] = r * vol; } }
    kick_env *= ex2(-(float)n * ISR * 9.f);
}
static int beat_col(void);
EX(hp_render) void hp_render(int n)
{
    u32 at = 0, N_ = (u32)n; int i;
    clockf += (double)n * 1000. / (double)SR; now_ms_f = (u32)clockf;
    if (held[B_CLIPS] && !used_hold[B_CLIPS] && now_ms_f - btn_t[B_CLIPS] > 550) { used_hold[B_CLIPS] = 1; if (page == P_EDIT && snd_page()) own_drop(S.sel); else store_loop(-1); }
    if (held[B_STEPS] && !used_hold[B_STEPS] && now_ms_f - btn_t[B_STEPS] > 500 && page != P_EDIT) { used_hold[B_STEPS] = 1; store_waiting = 0; edit_open(); }
    if (held[B_TRACK] && !used_hold[B_TRACK]) { u32 t = now_ms_f - btn_t[B_TRACK]; if (t >= LITTLE_MS) { used_hold[B_TRACK] = 1; little_set(!LITTLE); } else if (t > LITTLE_MS / 3) say(MSG_LITTLE, 2, (int)(t * 100 / LITTLE_MS)); }
    if (page == P_KEEP && now_ms_f - keep_t > 5000) finish_keep();
    for (i = 0; i < 16; i++) if (ks[i].down && !ks[i].hold && !LITTLE && S.sel == L_DRUM && page != P_SHELF && page != P_EDIT && now_ms_f - key_t[i] > 500) { ks[i].hold = 1; CUR.dmute ^= (u16)(1 << i); live_event(V_DMUTE, CUR.dmute & 255, CUR.dmute >> 8, 0); if (ks[i].pi >= 0 && ks[i].pi == npn - 1) npn--; ks[i].pi = -1; }
    while (at < N_) {
        u32 m = N_ - at; if (m > BK) m = BK;
        if (playing) { double inc = (double)CUR.bpm / 15. / (double)SR, nxt = (double)ev_at(stepn);
            if (ph >= nxt) { step(stepn++); clip_events(); continue; }
            if (roll_mid >= 0) { if (ph >= (double)roll_mid) { roll_mid = -1.f; if (move_on[M_ROLL] && !roll_kept) roll_hit(.78f, 0); } else if ((double)roll_mid < nxt) nxt = (double)roll_mid; }
            { double sm = (nxt - ph) / inc; u32 q = (u32)sm + 1; if (q < m) m = q; } clip_events(); seg(m, at); ph += (double)CUR.bpm / 15. / (double)SR * (double)m; }
        else seg(m, at);
        at += m;
    }
}

/* ================================================================ lights, and what the page draws */
static int own_keys(const loop_t *l) { int i; for (i = 1; i < NL; i++) if (l->lkey[i] && l->has[i] && !l->mute[i] && l->lkey[i] != 1 + l->key + 12 * (l->maj == 1 || l->maj == 4)) return 1; return 0; }
static int keys_differ(const bar_t *b, int n) { int i; if (own_keys(&b[0].l)) return 1; for (i = 1; i < n; i++) if (own_keys(&b[i].l) || b[i].l.key != b[0].l.key || b[i].l.maj != b[0].l.maj) return 1; return 0; }
static int mixed_keys(void)                          /* more than one key in what is playing or about to be kept */
{
    if (page == P_KEEP) return keys_differ(kept + kept_n - keep_pick, keep_pick);
    return own_keys(&CUR) || (clip_play >= 0 && keys_differ(clips[clip_play].b, clips[clip_play].bars));
}
EX(hp_disp) i32 *hp_disp(void)
{
    i32 *d = disp; int i, next = -1, any = 0; u32 lit = 0, glow = 0, kl = 0, kg = 0; u32 blink = now_ms_f / 220 & 1; u32 cs = stepn ? stepn - 1 : 0;
    edit_fit();
    for (i = 0; i < NL; i++) { int h = CUR.has[i] || pend[i]; any |= h; if (!h && next < 0) next = i; if (CUR.has[i] && !CUR.mute[i]) lit |= 1u << i; else if (pend[i] && blink) lit |= 1u << i; else if (CUR.has[i] && CUR.mute[i] && now_ms_f / 220 % 9 == 0) lit |= 1u << i; }      /* one that is off winks now and then: it is there */
    if (drop_pick()) { lit &= ~31u; for (i = 0; i < NL; i++) if (CUR.has[i] && !(drop_out >> i & 1)) lit |= 1u << i; }
    if (!playing) glow |= 1u << B_PLAY; else { lit |= 1u << B_PLAY; if (next >= 0 && !pend_any) glow |= 1u << next; else if (next < 0 && !S.stored && !pend_any && page == P_MAIN) glow |= 1u << B_CLIPS; }
    if (offer) { if (blink) { lit |= 1u << plast_layer; glow |= 1u << plast_layer; } else lit &= ~(1u << plast_layer); }
    if (page == P_EDIT) { glow = 0; if (S.sel && snd_page() && own_at(S.sel) < 0 && edited(S.sel)) glow = 1u << B_CLIPS; }      /* a changed sound can be kept */
    if (page == P_SETUP) lit |= 1u << B_SETUP; if (page == P_SHELF) lit |= 1u << B_CLIPS; if (page == P_KEEP) { lit |= 1u << B_KEEP; if (blink) glow |= 1u << B_KEEP; }
    for (i = 1, d[121] = 0; i < NL; i++) if (held[i] && page != P_SHELF && page != P_KEEP) { riff_at(i, 0, &d[121]); break; }
    if (held[0] && CUR.has[0] && page != P_SHELF && page != P_KEEP) { d[121] = 1; kl = (u32)(snare_in(&CUR.k) && !(CUR.dmute & SNARES)); }
    if (d[121]) kg = (1u << d[121]) - 1; else
    if (page == P_SHELF) { for (i = 0; i < NCLIP; i++) if (clips[i].used && clips[i].face == shelf_face) { if (clip_play == i || (clip_next == i && blink)) kl |= 1u << clips[i].pos; else kg |= 1u << clips[i].pos; } }
    else if (page == P_KEEP) { for (i = 0; i < kept_n; i++) if (i < keep_pick) kl |= 1u << i; else kg |= 1u << i; }
    else if (page == P_EDIT) { edit_lights(&kl, &kg, cs); lit |= 1u << B_STEPS; }
    else if (S.sel == L_DRUM) { for (i = 0; i < ND; i++) { int s, on = 0; if (CUR.dmute >> i & 1) continue; if (CUR.has[L_DRUM]) for (s = 0; s < CUR.len[0]; s++) if (heard(&CUR, i, s)) on = 1; if (dr[i].on && dr[i].t < .09f) kl |= 1u << i; else if (on) kg |= 1u << i; } }
    else { int r = chord_at(cs); for (i = 0; i < 16; i++) if (in_chord(i, r)) kg |= 1u << i; }
    for (i = 0; i < 16; i++) if (ks[i].down || ks[i].queued) kl |= 1u << i;
    d[0] = playing; d[1] = (i32)(cs & 63); d[2] = S.sel; d[3] = page; d[4] = (i32)lit; d[5] = (i32)glow; d[6] = (i32)kl; d[7] = (i32)kg;
    for (i = 0; i < NL; i++) { d[8 + i] = CUR.len[i]; d[13 + i] = CUR.has[i] | CUR.mute[i] << 1 | (pend[i] ? 4 : 0); d[18 + i] = who_of(&CUR, i) * 4 + patch_of(i); d[53 + i] = level_of(i); }
    for (i = 0; i < 4; i++) d[23 + i] = CUR.knob[i];
    d[122] = rev_size(); d[123] = held[B_HOME] ? 3 : held[B_SETUP] ? 2 : oct_len(); d[125] = CUR.sty; d[126] = CUR.bank | (CUR.hand & SOFTS) << 3; { int l = S.sel; const patch_t *p; for (i = 1; i < NL; i++) if (held[i]) l = i; if (l) { p = pt(l); d[128] = (i32)(p->a * 1000.f + .5f); d[129] = (i32)(p->hold * 1000.f + .5f); d[130] = (i32)(p->d * 1000.f + .5f); d[131] = (i32)(p->s * 100.f + .5f); d[132] = (i32)(p->r * 1000.f + .5f); d[133] = CUR.snd[l - 1][5]; } }      /* the envelope, in ms and % */
    { int m = fx_target(); d[134] = m < 0 ? 0 : (m + 1) | (fx_fit(m, on_n[m] || arming(m) ? set_t[m] : fx_is_on(m) ? cur_t[m] : set_t[m]) + 8) << 8; m = fx_held; d[135] = m < 0 ? 0 : (m + 1) | (fx_is_on(m) && !on_n[m] && !arming(m) ? cur_s[m] : set_s[m]) << 8 | (arming(m) || now_ms_f - fx_t > 400 ? 1 << 16 : 0) | arming(m) << 17; }      /* the effect the octave buttons set, with its timing + 8; the one whose key is held, with its strength */
    d[124] = S.sel ? CUR.oct[S.sel - 1] : 0; d[27] = CUR.bpm; d[28] = CUR.key; d[29] = CUR.maj == 1 || CUR.maj == 4; d[110] = CUR.maj; d[30] = S.groove; d[31] = msg; d[32] = msg_a; d[33] = msg_b; d[34] = (i32)(now_ms_f - msg_t);
    d[35] = offer ? plast_layer + 1 : 0; d[36] = keep_pick | kept_n << 8; d[37] = (i32)(kick_env * 1000.f); d[38] = (i32)(buildp * 1000.f) | (building ? 1 << 16 : 0) | (drop_wait ? 1 << 17 : 0); d[39] = clip_play < 0 || clips[clip_play].face != shelf_face ? 255 : clips[clip_play].pos;
    { u32 mv = 0; for (i = 0; i < NM; i++) if (move_on[i] && move_want[i] != 2) mv |= 1u << i; d[42] = (i32)mv; } d[43] = (i32)((ph - (double)(i32)ph) * 1000.); d[44] = CUR.dmute; d[45] = GR[S.groove].bpm; d[46] = any; d[47] = store_waiting; d[48] = live_n; d[49] = S.stored; d[50] = (i32)hn[S.sel]; d[58] = mixed_keys();
    { u32 u = 0, pf = 0; int n = 0, sh = 0; for (i = 0; i < NCLIP; i++) if (clips[i].used) { n++; sh |= 1 << clips[i].face; if (clips[i].face == shelf_face) { u |= 1u << clips[i].pos; if (clips[i].perf) pf |= 1u << clips[i].pos; d[64 + clips[i].pos] = clips[i].b[0].l.who; } } d[51] = (i32)u; d[52] = (i32)pf; d[62] = n; d[63] = sh; }
    d[59] = CUR.face; d[60] = face_next >= 0 ? face_next + 1 : 0; d[61] = shelf_face; d[136] = LITTLE; d[137] = fx_waiting(); d[142] = riff_oct(S.sel); d[139] = mix_on | eq_now(0) << 8 | eq_now(1) << 16 | eq_now(2) << 24; { int l = S.sel; for (i = 0; i < NL; i++) if (held[i]) l = i; d[140] = dly_pct(l) | (dly_own(l) != 0) << 7 | l << 8 | rev_pct(l) << 16 | (rev_own(l) != 0) << 23; d[141] = dly_time(); } if (mix_on) d[4] |= 1 << B_TRACK; d[138] = drop_pick() ? 32 | (i32)(lit & 31) : 0; if (d[138]) d[5] &= ~31; edit_disp(d);
    return d;
}
/* Saving. The loop as it stands (-1) each clip (0-47) and your own patches (-2) are packed into one buffer, which the page or the FM-1 keeps.
 * Runs of nothing take one byte; each bar of a clip holds only what differs from the bar before. */
static void put16(u32 v) { io[iop++] = (u8)v; io[iop++] = (u8)(v >> 8); }
static u32 get16(void) { u32 v = io[iop] | (u32)io[iop + 1] << 8; iop += 2; return v; }
EX(hp_state) void *hp_state(void) { return &S; }
EX(hp_state_size) int hp_state_size(void) { return sizeof S; }
EX(hp_root) int hp_root(int l, int st) { return chord_for(l, (u32)st); }      /* for the tests: the chord a layer sits on */
EX(hp_clip) void *hp_clip(int i) { return &clips[i % NCLIP]; }
EX(hp_io) void *hp_io(void) { return io; }
EX(hp_pack) int hp_pack(int i)                      /* answers how many bytes, 0 for an empty place */
{
    u32 a, n = sizeof(loop_t); int b; iop = 0; zs = zlit = 0; if (i == -2) { io[0] = 'H'; io[1] = 'P'; io[2] = 3; io[3] = 2; memcpy(io + 4, own, sizeof own); return 4 + (int)sizeof own; } io[0] = 'H'; io[1] = 'P'; io[2] = 2; io[3] = i < 0 ? 0 : 1; iop = 4; put16(n);
    if (i < 0) { const u8 *p = (const u8 *)&CUR; io[iop++] = S.groove; io[iop++] = S.sel; io[iop++] = S.stored; io[iop++] = S.bpmset; io[iop++] = (u8)(S.keyset | S.little << 1); for (a = 0; a < n; a++) z_put(p[a]); z_end(); return (int)iop; }
    if (i >= NCLIP || !clips[i].used) return 0;
    { const clip_t *c = &clips[i]; memcpy(io + iop, c, 8); iop += 8;
      for (b = 0; b < c->bars; b++) { const u8 *p = (const u8 *)&c->b[b].l, *q = b ? (const u8 *)&c->b[b - 1].l : 0; for (a = 0; a < n; a++) z_put(q ? p[a] ^ q[a] : p[a]); z_end(); put16(c->b[b].ne); put16(c->b[b].moves); memcpy(io + iop, c->b[b].e, c->b[b].ne * sizeof(evt_t)); iop += c->b[b].ne * (u32)sizeof(evt_t); } }
    return (int)iop;
}
#define OLDB (OLDL + 4 + NEV * (int)sizeof(evt_t))  /* a bar as the first version kept it */
#define MAGIC 0x48505431u
static int olds;                                 /* the loop on the go was saved before techno's snare became all or nothing */
EX(hp_unpack) int hp_unpack(int i, int len)         /* the other way; also takes what the first version saved */
{
    u32 a, n; int b; iop = 0; ion = (u32)len; rz = rl = 0; if (len < 12 || len > (int)sizeof io || i >= NCLIP) return 0;
    if (i == -2) { if (io[3] != 2) return 0; if (io[2] == 2 && len == 4 + NOWN * 12) { memset(own, 0, sizeof own); for (b = 0; b < NOWN; b++) memcpy(&own[b], io + 4 + b * 12, 12); } else if (io[2] == 3 && len == 4 + (int)sizeof own) memcpy(own, io + 4, sizeof own); else return 0;      /* 12 bytes each before the envelope */
        for (b = 0; b < NOWN; b++) if (own[b].used && (own[b].used > 1 || own[b].layer < 1 || own[b].layer >= NL || (own[b].base & 31) >= NC * 4)) own[b].used = 0; return 1; }
    if (i < 0) memset(&S, 0, sizeof S); else memset(&clips[i], 0, sizeof clips[i]);
    if (io[0] == 'H' && io[1] == 'P' && io[2] == 2 && io[3] == (i < 0 ? 0 : 1)) {
        iop = 4; n = get16(); if (n > sizeof(loop_t)) return 0; if (i < 0) olds = n < (u32)__builtin_offsetof(loop_t, oct);
        if (i < 0) { u8 *p = (u8 *)&CUR; S.magic = MAGIC; S.groove = io[iop++]; S.sel = io[iop++]; S.stored = io[iop++]; S.bpmset = io[iop++]; S.keyset = io[iop++]; S.little = S.keyset >> 1 & 3; S.keyset &= 1; for (a = 0; a < n; a++) p[a] = z_get(); return 1; }
        { clip_t *c = &clips[i]; memcpy(c, io + iop, 8); iop += 8; if (c->bars < 1 || c->bars > 4) { c->used = 0; return 0; }
          for (b = 0; b < c->bars; b++) { u8 *p = (u8 *)&c->b[b].l, *q = b ? (u8 *)&c->b[b - 1].l : 0; rz = rl = 0; for (a = 0; a < n; a++) p[a] = (u8)(z_get() ^ (q ? q[a] : 0)); c->b[b].ne = (u16)get16(); c->b[b].moves = (u16)get16(); if (c->b[b].ne > NEV) { c->used = 0; return 0; } memcpy(c->b[b].e, io + iop, c->b[b].ne * sizeof(evt_t)); iop += c->b[b].ne * (u32)sizeof(evt_t); } }
        return 1; }
    if (i < 0) { if (len != 4 + OLDL + 8) return 0; memcpy(&S.magic, io, 4); memcpy(&CUR, io + 4, (unsigned long)OLDL); memcpy(&S.groove, io + 4 + OLDL, 5); CUR.who = 0; olds = 0; return 1; }
    if (len != 4 + 4 * OLDB) return 0;
    { clip_t *c = &clips[i]; memcpy(c, io, 4); c->pos = (u8)(i & 15); for (b = 0; b < 4; b++) { const u8 *p = io + 4 + b * OLDB; memcpy(&c->b[b].l, p, (unsigned long)OLDL); c->b[b].l.who = 0; memcpy(&c->b[b].ne, p + OLDL, 4); memcpy(c->b[b].e, p + OLDL + 4, sizeof c->b[b].e); } }
    return 1;
}
EX(hp_init) void hp_init(float sr, u32 seed)
{
    dsp_init(sr); wt_init(); sr_now = sr; rs = seed ? seed : 1; memset(&S, 0, sizeof S); S.magic = MAGIC; load_groove(0); CUR = gl; msg = 0; un_clear();
}
EX(hp_loaded) int hp_loaded(void)                    /* after the page put bytes back: are they good? */
{
    int i, b, ok = S.magic == MAGIC && good(&CUR) && S.sel < NL && S.groove < 9;
    if (!ok) { memset(&S, 0, sizeof S); S.magic = MAGIC; load_groove(0); CUR = gl; msg = 0; }
    for (i = 0; i < NCLIP; i++) if (clips[i].used) { clip_t *c = &clips[i]; if (c->used > 1 || c->bars > 4 || !c->bars || c->pos > 15 || c->face >= NC) c->used = 0; else for (b = 0; b < c->bars; b++) if (!good(&c->b[b].l) || c->b[b].ne > NEV) c->used = 0; }
    if (olds && CUR.has[0] && who_of(&CUR, 0) == C_SSSVEN) { kt = CUR.k; mood = CUR.face == C_SSSVEN && S.groove > 4 ? 2 : 1; gen_drums_as(&CUR.k, C_SSSVEN); own_hits(&CUR.k, &kt); }
    if (olds && who_of(&CUR, 4) == C_SSSVEN) for (i = 0; i < NS; i++) for (b = 0; b < NP; b++) if (CUR.m[3].e[i][b].fl & F_FX && CUR.m[3].e[i][b].deg == X_REV) memset(&CUR.m[3].e[i][b], 0, sizeof(ev_t));
    olds = 0; has_echo(&CUR); for (i = 0; i < NCLIP; i++) if (clips[i].used) for (b = 0; b < clips[i].bars; b++) has_echo(&clips[i].b[b].l);
    un_clear(); settle_all(&CUR); { for (i = 0; i < NCLIP; i++) if (clips[i].used) for (b = 0; b < clips[i].bars; b++) settle_all(&clips[i].b[b].l); }   /* from before ENERGY was for drums only: as they were heard */
    return ok;
}
EX(hp_heard) int hp_heard(int d, int t) { return heard(&CUR, d & 15, t & 63) && !(CUR.dmute >> (d & 15) & 1); }      /* for the tests */
EX(hp_fx_at) void hp_fx_at(int m, int at) { fx_at[m] = (u8)at; }      /* for the tests: when it starts */
EX(hp_little) void hp_little(int on) { little_tests = !on; }      /* for the tests: what it is before anyone has chosen */
EX(hp_all) void hp_all(int on) { all_parts = (u8)on; }      /* for the tests: songs start with every part on, as they used to */
EX(hp_fx) float hp_fx(int q, int m) { m = m < 0 || m >= NM ? 0 : m; return q == 0 ? cur_t[m] : q == 1 ? cur_s[m] : q == 2 ? set_t[m] : q == 3 ? set_s[m] : q == 4 ? swl : q == 5 ? swh : q == 6 ? tape_v : q == 8 ? dl_time * 2.f / step_samples() : mine[m]; }      /* for the tests: what an effect is set to */
EX(hp_patch_name) const char *hp_patch_name(int l, int p) { int f = (p >> 2) % NC; if (p >= 400) return PATCH4[p & 3].name; if (p >= 300) return PATCH3[(l - 1) & 3][p & 3].name; if (p >= 200) return l == L_CHORD ? DEEP_DUB.name : HYPNO_PING.name; if (l && p < 100) { int i = NEW2[f][(l - 1) & 3][p & 3]; if (i) return PATCH2[i - 1].name; if (p == C_SSSVEN * 4 && l == L_CHORD) return DEEP_DUB.name; } p %= 100; f = (p >> 2) % NC; return l ? PATCH[f][(l - 1) & 3][p & 3].name : f == C_SSSVEN && p & 2 ? KIT4[p & 1].name : KIT[f][p & 1].name; }      /* p: animal times 4, plus which; 100 more for the first set, 200 for what came between, 300 for Squelch's third, 400 for Sssven's soft candy */
EX(hp_stop) void hp_stop(void) { if (playing) stop(); }
#ifndef __wasm__
#include "test.c"
#endif
