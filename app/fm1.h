/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Vibe Zoo on the FM-1, the engine's side: what needs hundreds of KB in the browser, done in a few dozen. hp.c includes this.
 *
 * Two callers. The sound (hp_render, an interrupt) plays, and runs every button, key and knob. The main loop calls hp_work,
 * again and again: it packs bars and clips, reads and writes the flash, and gets the next bar of a clip ready. The sound can
 * interrupt the main loop at any point and never the other way round, so the main loop takes hpx_lock for what they share, and
 * the sound needs no lock. What the sound never touches: wb, io, waitb, the bars' heap. */
#pragma once
/* the FM-1's side of this (app.c) */
u32 hpx_lock(void); void hpx_unlock(u32 f);
int hpx_save(int obj, const void *p, u32 n);     /* 0 = kept. obj: one of OB_ */
int hpx_load(int obj, void *p, u32 max);         /* how many bytes, or < 0: none */
int hpx_par(void (*fn)(u32), u32 arg);           /* 1: the second core has it */
int hpx_join(void);                              /* 0: it is done, else do it again here */
#define OBJ_B 3840                               /* what one saved thing can hold */
#define NSEC 13                                  /* clips that may need a second one */
enum { OB_LOOP, OB_CLIP, OB_OWN = OB_CLIP + NCLIP, OB_SEC, OB_N = OB_SEC + NSEC };

/* packed things of any size, side by side */
typedef struct { u16 off, len; } hp_ent;
typedef struct { u8 *m; u32 cap, used; hp_ent *e; int ne; } heap_t;
static int h_put(heap_t *h, const u8 *p, u32 n)
{
    int i; if (n > h->cap - h->used) return -1;
    for (i = 0; i < h->ne; i++) if (!h->e[i].len) { h->e[i].off = (u16)h->used; h->e[i].len = (u16)n; memcpy(h->m + h->used, p, n); h->used += n; return i; }
    return -1;
}
static void h_free(heap_t *h, int k)
{
    u32 at = h->e[k].off, n = h->e[k].len, i; int j; if (!n) return;
    for (i = at; i + n < h->used; i++) h->m[i] = h->m[i + n];
    for (j = 0; j < h->ne; j++) if (h->e[j].len && h->e[j].off > at) h->e[j].off = (u16)(h->e[j].off - n);
    h->used -= n; h->e[k].len = 0;
}

static u16 pack_h[PK_H] POOL;                     /* the sound's packer's */
static int h_pack(heap_t *h, const u8 *head, u32 hn_, const void *p, u32 n)      /* a head as it is, then n bytes packed, straight into the free end */
{
    int i; u32 k, room = h->cap - h->used; u8 *o = h->m + h->used; if (room < hn_ + 8) return -1;
    for (i = 0; i < h->ne; i++) if (!h->e[i].len) { if (hn_) memcpy(o, head, hn_); k = pack(p, n, 0, 0, o + hn_, room - hn_, pack_h); if (!k) return -1; h->e[i].off = (u16)h->used; h->e[i].len = (u16)(k + hn_); h->used += k + hn_; return i; }
    return -1;
}

/* ---- new riffs, turned back: the last 12 of each layer (the sound's). Entries with one number were changed at one go, and are forgotten at one go too */
typedef struct { u8 prog[4], pump, ed, full, sty, bank, len, neat, soft, none; } hh_t;                       /* what goes with a riff or a beat */
static u8 hist_m[16384] POOL; static hp_ent hist_e[NL * NH]; static u8 hist_i[NL][NH]; static u32 hist_s[NL][NH];
static heap_t hist = {hist_m, sizeof hist_m, 0, hist_e, NL * NH};
static void hist_drop(int l) { int i; h_free(&hist, hist_i[l][0]); for (i = 1; i < hn[l]; i++) { hist_i[l][i - 1] = hist_i[l][i]; hist_s[l][i - 1] = hist_s[l][i]; } hn[l]--; }
static void hist_none(int l) { while (hn[l]) hist_drop(l); }
static void hist_old(u32 s) { int l; for (l = 0; l < NL; l++) while (hn[l] && hist_s[l][0] <= s) hist_drop(l); }      /* the changes up to number s */
static void hist_clear(void) { int i; for (i = 0; i < NL * NH; i++) hist_e[i].len = 0; hist.used = 0; memset(hn, 0, sizeof hn); }
static void hist_push(int l, const void *p, u32 n, const hh_t *head)
{
    int at; if (hn[l] == NH) hist_old(hist_s[l][0]);
    while ((at = h_pack(&hist, (const u8 *)head, sizeof *head, p, n)) < 0) { int i, b = -1; for (i = 0; i < NL; i++) if (hn[i] && (b < 0 || hist_s[i][0] < hist_s[b][0])) b = i; if (b < 0) return; hist_old(hist_s[b][0]); }
    hist_s[l][hn[l]] = hseq; hist_i[l][hn[l]++] = (u8)at;
}
static void hist_pop(int l, void *p, u32 n, hh_t *head)
{
    hp_ent *e = &hist_e[hist_i[l][hn[l] - 1]]; const u8 *m = hist_m + e->off; memcpy(head, m, sizeof *head); unpack(m + sizeof *head, e->len - (u32)sizeof *head, 0, 0, p, n); h_free(&hist, hist_i[l][--hn[l]]);
}

/* ---- the drums each animal had when another took over (the sound's) */
static u8 kits_m[4096] POOL; static hp_ent kits_e[NC]; static u8 kits_i[NC];                /* kits_i: which, plus one */
static heap_t kits = {kits_m, sizeof kits_m, 0, kits_e, NC};
static int kit_put(int f, const kit_t *k) { int i; if (kits_i[f]) { h_free(&kits, kits_i[f] - 1); kits_i[f] = 0; } i = h_pack(&kits, 0, 0, k, sizeof *k); if (i < 0) return 0; kits_i[f] = (u8)(i + 1); return 1; }
static int kit_get(int f, kit_t *k) { const hp_ent *e; if (!kits_i[f]) return 0; e = &kits_e[kits_i[f] - 1]; return unpack(kits_m + e->off, e->len, 0, 0, (u8 *)k, sizeof *k) == sizeof *k; }

/* ---- bars of live play, and clips */
/* BAR_LEN is two bytes short: the last event's b and c are not kept (the head is padded to a multiple of four). Saved clips and older
 * versions count on that length, so it stays, and a bar now ends in an event that says nothing (V_LAST). In a clip from before that, what
 * the last one was is worked out in bar_tail: a note or a knob without its value is left out */
#define BAR_HEAD ((u32)(sizeof(loop_t) + 4))
#define BAR_LEN(b) (BAR_HEAD + (u32)(b)->ne * (u32)sizeof(evt_t))
static bar_t rb[2] POOL; static u8 rbi; static volatile u8 rdone; static u8 live_gen;     /* the bar being recorded, and the one just finished */
#define rec rb[rbi]
static bar_t pb[2] POOL; static u8 pbi; static volatile i32 pn_clip = -1, pn_bar;             /* the clip's bar that plays, and the next, once it is ready */
static u8 clip_start;                                                                /* PLAY as soon as the clip is there */
static bar_t wb[2] POOL; static u8 io[OBJ_B * 2] POOL, waitb[OBJ_B * 2] POOL; static u32 waitn; static u16 work_h[PK_H] POOL;
#define NBE 12
static u8 bars_m[16384] POOL; static hp_ent bars_e[NBE]; static u8 bars_key[NBE], live_s[4], kept_s[4];
static heap_t barh = {bars_m, sizeof bars_m, 0, bars_e, NBE};
typedef struct { u8 used, bars, perf, mixed, second, pos, face; u16 who; } shelf_t; static shelf_t shelf[NCLIP];                            /* what is on the shelf */
static u8 put_pos, put_say; static volatile u8 store_req, keep_req, put_req;                                     /* store_req: 1 the whole loop, 2 + a layer */
/* a saved clip: this, then its bars, each packed from the one before it; past 3840 bytes the rest is in a second object */
typedef struct { u8 ver, bars, perf, m, mixed, second, pos, face; u16 who, len[4], r; } ch_t;
#define CH_VER 2
#define CH_TAG 0x5A56                             /* 'VZ', in r: other firmwares on fm1-base (LOOM-8) keep their things under the same numbers in the same place */
static u8 bar_key(const loop_t *l) { return (u8)(l->key | l->maj << 4 | (own_keys(l) ? 128 : 0)); }

static void live_add(void)                       /* the bar just finished, packed */
{
    bar_t *b = &rb[rbi ^ 1]; u8 gen = live_gen, key = bar_key(&b->l); u32 n, f; int i, j, at = -1;
    if (b->ne && b->ne < NEV && b->e[b->ne - 1].type != V_LAST) { evt_t *e = &b->e[b->ne++]; memset(e, 0, sizeof *e); e->at = 15.99f; e->type = V_LAST; }
    n = pack((const u8 *)b, BAR_LEN(b), 0, 0, io, sizeof io, work_h);
    for (;;) {                                   /* bars nobody needs any more make room */
        f = hpx_lock(); { u8 L[4], K_[4]; int ln = live_n, kn = page == P_KEEP || keep_req ? kept_n : 0; memcpy(L, live_s, 4); memcpy(K_, kept_s, 4); hpx_unlock(f);
            for (i = 0; i < NBE; i++) if (bars_e[i].len) { for (j = 0; j < ln; j++) if (L[j] == i) break; if (j < ln) continue; for (j = 0; j < kn; j++) if (K_[j] == i) break; if (j == kn) h_free(&barh, i); } }
        if (n && (at = h_put(&barh, io, n)) >= 0) break;
        f = hpx_lock(); if (gen == live_gen && live_n) { for (i = 1; i < live_n; i++) live_s[i - 1] = live_s[i]; live_n--; hpx_unlock(f); } else { hpx_unlock(f); break; }
    }
    if (at >= 0) bars_key[at] = key;
    f = hpx_lock(); if (gen == live_gen) { if (at >= 0) { if (live_n == 4) { for (i = 1; i < 4; i++) live_s[i - 1] = live_s[i]; live_n = 3; } live_s[live_n++] = (u8)at; } rdone = 0; } hpx_unlock(f);
}
static int clip_read(int i)                      /* a saved clip into io: how long, 0 if it is not good */
{
    const ch_t *h = (const ch_t *)io; int n = hpx_load(OB_CLIP + i, io, OBJ_B), k; u32 w = sizeof *h;
    if (n < (int)sizeof *h || h->ver != CH_VER || h->r != CH_TAG || h->bars < 1 || h->bars > 4 || h->pos > 15 || h->face >= NC) return 0;
    for (k = 0; k < h->bars; k++) w += h->len[k];
    if (w > sizeof io) return 0;
    if (w > (u32)n) { if (n != OBJ_B || h->second < 1 || h->second > NSEC || hpx_load(OB_SEC - 1 + h->second, io + OBJ_B, OBJ_B) != (int)(w - OBJ_B)) return 0; }
    return (int)w;
}
static void bar_tail(bar_t *b)
{
    evt_t *e; if (!b->ne || b->ne > NEV) return; e = &b->e[b->ne - 1]; e->b = e->c = 0;
    if (e->type == V_KNOB || e->type == V_DMUTE) e->c = 1; else if (e->type == V_MOVE) e->b = e->a == M_BUILD || e->a == M_DROP;
}
static int bar_ok(const bar_t *b, u32 n)         /* nothing in it can lead the sequencer astray */
{
    const loop_t *l = &b->l; int i, j, k; if (n < BAR_HEAD || b->ne > NEV || n != BAR_LEN(b) || !good(l)) return 0;
    for (i = 0; i < NL; i++) if (l->full[i] > 64) return 0;
    for (i = 0; i < 4; i++) { if (l->prog[i] > 6 || l->knob[i] > 127) return 0; for (j = 0; j < NS; j++) for (k = 0; k < NP; k++) if (l->m[i].e[j][k].deg > 90 || l->m[i].e[j][k].deg < -90) return 0; }
    for (i = 0; i < b->ne; i++) { const evt_t *e = &b->e[i]; if (!(e->at >= 0 && e->at < 16.f) || (e->type == V_NOTE && (e->a >= NL || (i8)e->b > 90 || (i8)e->b < -90)) || (e->type == V_KNOB && (e->a > 8 || e->b > 127)) || (e->type == V_MOVE && e->a >= NM) || (e->type == V_FX && (e->a >= NM || e->b > 15 || e->c > 100))) return 0; }
    return 1;
}
static void clip_get(int c, int b)               /* bar b of clip c, ready for the next bar line */
{
    const ch_t *h = (const ch_t *)io; bar_t *t = &pb[pbi ^ 1]; u32 f, at = sizeof *h, n = 0; int k;
    if (clip_read(c) && b < h->bars) { for (k = 0; k < b; k++) at += h->len[k];
        n = unpack(io + at, h->len[b], b ? (const u8 *)&pb[pbi] : 0, b ? BAR_LEN(&pb[pbi]) : 0, (u8 *)t, sizeof *t); bar_tail(t); if (!bar_ok(t, n)) n = 0; }
    f = hpx_lock();
    if (n) { pn_clip = c; pn_bar = b; }
    else { if (clip_next == c) clip_next = -1; if (clip_play == c) clip_play = -1; shelf[c].used = 0; }          /* damaged: off the shelf, the music goes on */
    hpx_unlock(f);
}
static u32 clip_shut(ch_t *h, u32 n) { h->ver = CH_VER; h->second = 0; h->r = CH_TAG; return n; }
static void shelf_put(int i, const ch_t *h) { shelf_t *s = &shelf[i]; s->bars = h->bars; s->perf = h->perf; s->mixed = h->mixed; s->second = h->second; s->pos = h->pos; s->face = h->face; s->who = h->who; s->used = 1; }
static int clip_write(int i, u8 *p, u32 n)       /* the second half first, under a number no clip uses, then the first: at no point is a clip lost */
{
    ch_t *h = (ch_t *)p; int k, j; h->second = 0;
    if (n > OBJ_B) { for (k = 1; k <= NSEC; k++) { for (j = 0; j < NCLIP; j++) if (shelf[j].used && shelf[j].second == k) break; if (j == NCLIP) break; }
        if (k > NSEC) return -1; h->second = (u8)k; if (hpx_save(OB_SEC - 1 + k, p + OBJ_B, n - OBJ_B)) return -1; }
    if (hpx_save(OB_CLIP + i, p, n > OBJ_B ? OBJ_B : n)) return -1;
    { u32 f = hpx_lock(); shelf_put(i, h); S.stored = 1; if (pn_clip == i) pn_clip = -1; hpx_unlock(f); }
    return 0;
}
static void clip_new(u32 n)                      /* the clip in io: onto the shelf, or if that is full, ask where */
{
    int i, p; u32 f; ch_t *h = (ch_t *)io; p = shelf_room(h->face); h->pos = (u8)(p < 0 ? 0 : p);
    if (p >= 0) for (i = 0; i < NCLIP; i++) if (!shelf[i].used) { int bad = clip_write(i, io, n); f = hpx_lock(); if (bad) say(MSG_NOSAVE, 0, 0); else { disp[40]++; disp[41] = i; say(MSG_SAVED, p, h->perf); } hpx_unlock(f); return; }
    memcpy(waitb, io, n); waitn = n; f = hpx_lock(); shelf_face = h->face; store_waiting = 1; page = P_SHELF; say(MSG_FULL, 0, 0); hpx_unlock(f);
}
static void store_now(int only)                  /* the loop as it stands (only: one layer of it) */
{
    ch_t *h = (ch_t *)io; bar_t *b = &wb[0]; int i, m = 8, any = 0; u32 n, f = hpx_lock();
    b->l = CUR; b->ne = b->moves = 0;
    for (i = 0; i < NL; i++) if (pend[i]) { if (i) { b->l.m[i - 1] = nx.m[i - 1]; if (i == L_BASS && nx.pump != CUR.pump) pump_set(&b->l, nx.pump); } else b->l.k = nx.k; b->l.has[i] = 1; }
    hpx_unlock(f);
    if (only >= 0) for (i = 0; i < NL; i++) if (i != only) b->l.has[i] = 0;
    for (i = 0; i < NL; i++) if (b->l.has[i]) { any = 1; if (b->l.len[i] > m) m = b->l.len[i]; }
    if (!any) return;
    memset(h, 0, sizeof *h); h->bars = 1; h->m = (u8)m; h->face = b->l.face; h->who = b->l.who; h->mixed = (u8)own_keys(&b->l); n = pack((const u8 *)b, BAR_LEN(b), 0, 0, io + sizeof *h, sizeof io - sizeof *h, work_h); h->len[0] = (u16)n;
    if (n) clip_new(clip_shut(h, sizeof *h + n));
}
static void keep_now(void)                       /* the last bars played, as many as were picked */
{
    ch_t *h = (ch_t *)io; int i, first, cnt; u32 w = sizeof *h; memset(h, 0, sizeof *h); cnt = keep_pick; first = kept_n - cnt; h->perf = 1; h->m = (u8)(cnt * 16);
    for (i = 0; i < cnt; i++) { int s = kept_s[first + i]; bar_t *b = &wb[h->bars & 1], *a = &wb[~h->bars & 1]; u32 n = unpack(bars_m + bars_e[s].off, bars_e[s].len, 0, 0, (u8 *)b, sizeof *b), k;
        if (!n) continue;
        k = pack((const u8 *)b, n, h->bars ? (const u8 *)a : 0, h->bars ? BAR_LEN(a) : 0, io + w, sizeof io - w, work_h); if (!k) break;
        if (bars_key[s] != bars_key[kept_s[first]] || bars_key[s] & 128) h->mixed = 1; if (!h->bars) { h->face = b->l.face; h->who = b->l.who; } h->len[h->bars++] = (u16)k; w += k; }
    keep_req = 0; if (h->bars) clip_new(clip_shut(h, w));
}

/* ---- the loop, kept by itself: five seconds after the last change, and at least every minute while things keep changing */
static u32 auto_sum, auto_t, auto_first; static u8 auto_dirty;
static u32 sum_of(const u8 *p, u32 n) { u32 h = 2166136261u; while (n >= 4) { h = (h ^ pk_4(p)) * 16777619u; h ^= h >> 15; p += 4; n -= 4; } return h; }
static u32 state_copy(void) { u32 f = hpx_lock(), n = sizeof S; memcpy(&wb[0], &S, n); hpx_unlock(f); return n; }
static int auto_save(void)
{
    u32 n = state_copy(), k = pack((const u8 *)&wb[0], n, 0, 0, io, OBJ_B, work_h); if (!k) return 0;
    if (hpx_save(OB_LOOP, io, k)) return 0; auto_dirty = 0; return 1;
}
static int auto_look(u32 now)
{
    static u32 last; u32 s; if (now - last < 1000) return 0; last = now;
    { u32 n = state_copy(); s = sum_of((const u8 *)&wb[0], n); }
    if (s != auto_sum) { auto_sum = s; auto_t = now; if (!auto_dirty) auto_first = now; auto_dirty = 1; return 0; }
    return auto_dirty && now - auto_t >= 5000;
}
static int own_save(void); static void own_load(void);
/* the main loop calls this every time round. now: any clock in ms. At most one job each time; 1 if it did one */
int hp_work(u32 now)
{
    int c, b; u32 f;
    if (rdone) { live_add(); return 1; }
    f = hpx_lock(); c = clip_next >= 0 ? clip_next : clip_play; b = clip_next >= 0 || c < 0 ? 0 : (clip_bar + 1) % shelf[c].bars; if (c >= 0 && pn_clip == c && pn_bar == b) c = -1; if (c >= 0) pn_clip = -1; hpx_unlock(f);
    if (c >= 0) { clip_get(c, b); return 1; }
    if (put_req) { int i = put_req - 1, bad; ((ch_t *)waitb)->pos = put_pos; bad = clip_write(i, waitb, waitn); f = hpx_lock(); put_req = 0; if (bad) say(MSG_NOSAVE, 0, 0); else { disp[40]++; disp[41] = i; say(MSG_REPLACED, put_say, 0); } hpx_unlock(f); return 1; }
    if (keep_req) { keep_now(); return 1; }
    if (store_req) { int o = store_req; store_req = 0; store_now(o >= 2 ? o - 2 : -1); return 1; }
    { static u32 next; if ((i32)(now - next) >= 0 && !own_save()) { next = now + 10000; f = hpx_lock(); say(MSG_NOSAVE, 0, 0); hpx_unlock(f); return 1; } }
    if (auto_look(now) || (auto_dirty && now - auto_first >= 60000)) { if (!auto_save()) { auto_first = auto_t = now; } return 1; }
    return 0;
}
int hp_unsaved(void) { return auto_dirty; }
int hp_save_now(void) { return auto_save(); }                                        /* before something that ends the session */
/* at the start: the loop and the shelf as they were left. After hp_init, before the first hp_render */
int hp_loaded(void);
int hp_restore(void)
{
    int i, ok = 0, n = hpx_load(OB_LOOP, io, OBJ_B); u32 k; bar_t *t = &wb[0];
    if (n > 0) { memset(t, 0, sizeof *t); k = unpack(io, (u32)n, 0, 0, (u8 *)t, sizeof *t); if (k == sizeof S) { memcpy(&S, t, sizeof S); ok = 1; } }
    if (ok) ok = hp_loaded(); own_load();
    for (i = 0; i < NCLIP; i++) { const ch_t *h = (const ch_t *)io; memset(&shelf[i], 0, sizeof shelf[i]); if (clip_read(i)) { shelf_put(i, h); } }
    auto_sum = sum_of((const u8 *)&S, state_copy()); auto_t = auto_first = 0;
    /* saved once, some seconds after every start: if the power went during a save, the sector it was in reads differently each time until
     * it is erased again, and M-Flasher then refuses to connect. The store's next save takes that sector first (test/cut.c). Not over a loop
     * that is somebody else's or damaged: that waits until something is changed here, as before */
    auto_dirty = ok || n <= 0; return ok;
}
