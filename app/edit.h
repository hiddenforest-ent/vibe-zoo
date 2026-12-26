/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Vibe Zoo: Edit. Hold STEPS to get in, HOME to get out. SELECT turns its pages, PRESETS the sound, ALGORITHM makes the
 * part busier or simpler; the four knobs do what the page says.
 * Also undo, a layer's own key, and your own patches. Part of hp.c. */
enum { EP_STEPS, EP_SOUND, EP_SHAPE, EP_CHORDS, EP_KIT, EP_ENV };
static u8 epage;
static int snd_page(void) { return epage == EP_SOUND || epage == EP_SHAPE || epage == EP_ENV; }
static int edited(int l) { int i, any = 0; for (i = 0; i < 8; i++) any |= CUR.snd[l - 1][i]; for (i = 0; i < 4; i++) any |= CUR.env[l - 1][i]; return any; }
static u8 ebar, edrum, skey; static i32 esel = -1; static i8 elast[NL]; static i32 eacc[4]; static u8 kwas, kused;
static int alive(const ev_t *e) { return e->vel && !(e->fl & F_HID); }

/* ---- undo: hold HOME and tap SHORTER, or LONGER to do it again. Up to eight steps, packed, as many as fit. */
#define NU 9
static u8 un_m[12288] POOL; static hp_ent un_e[NU]; static u8 un_i[NU], ung[NU], unn, upos, ucnt; static heap_t unh = {un_m, sizeof un_m, 0, un_e, NU}; static i32 ukind; static u32 ut;      /* unn: how many are there, which can be one more than the steps */
static void un_cut(int n) { while (unn > n) h_free(&unh, un_i[--unn]); }
static void un_clear(void) { un_cut(0); upos = ucnt = 0; ukind = -1; }
static void un_drop(void) { int i; h_free(&unh, un_i[0]); for (i = 1; i < unn; i++) { un_i[i - 1] = un_i[i]; ung[i - 1] = ung[i]; } unn--; upos--; ucnt--; }
static int un_put(void)                             /* the loop as it is, after step upos */
{
    int k; un_cut(upos); while (upos == NU - 1) un_drop();
    while ((k = h_pack(&unh, 0, 0, &CUR, sizeof(loop_t))) < 0) { if (!upos) return 0; un_drop(); }
    un_i[unn] = (u8)k; ung[unn++] = S.groove; while (unh.cap - unh.used < 3000u && upos > 1) un_drop(); return 1;
}
static void touch(int kind)                         /* about to change something; turning on with the same knob is one step */
{
    if (kind == ukind && now_ms_f - ut < 1500) { ut = now_ms_f; return; } ukind = kind; ut = now_ms_f;
    if (clip_play >= 0) unclip();
    if (un_put()) ucnt = ++upos; else un_clear();
}
static void undo(int dir)
{
    int l; if (dir < 0 ? !upos : upos >= ucnt) { say(MSG_UNDO, dir < 0 ? 2 : 3, 0); return; }
    if (dir < 0) { if (upos == ucnt) { int was = upos; if (!un_put()) return; if (was != upos && !upos) { ucnt = 0; return; } } upos--; } else upos++;
    { const hp_ent *q = &un_e[un_i[upos]]; unpack(un_m + q->off, q->len, 0, 0, (u8 *)&CUR, sizeof(loop_t)); S.groove = ung[upos]; }
    ukind = -1; memset(pend, 0, sizeof pend); pend_any = pprog = 0; glide_n = 0; gl_wait = 0; face_next = -1; esel = -1; for (l = 1; l < NL; l++) layer_off(l); say(MSG_UNDO, dir < 0 ? 0 : 1, 0);
}

/* ---- your own patches: a factory sound and how far each knob was turned from it */
#define NOWN 64
typedef struct { u8 used, layer, base, n; i8 v[8], e[5]; } own_t;      /* v, e: as snd and env in a loop */
static own_t own[NOWN]; static i32 own_rev;
static int memcmp5(const i8 *a, const i8 *b) { int i, r = 0; for (i = 0; i < 5; i++) r |= a[i] ^ b[i]; return r; }
static int own_at(int l) { int i, k; if (!l) return -1; for (i = 0; i < NOWN; i++) if (own[i].used && own[i].layer == l && own[i].base == who_of(&CUR, l) * 4 + patch_of(l) + set_of(l)) { for (k = 0; k < 8; k++) if (own[i].v[k] != CUR.snd[l - 1][k]) break; if (k == 8 && !memcmp5(own[i].e, CUR.env[l - 1])) return i; } return -1; }
static void own_say(int l) { int i = own_at(l); say(MSG_SOUND, l, who_of(&CUR, l) * 4 + patch_of(l) + (i < 0 ? 0 : 100 * own[i].n)); }
static void own_keep(int l)
{
    int i, n = 1; if (!l) return; if (!edited(l)) { say(MSG_OWN, 3, 0); return; } if (own_at(l) >= 0) { say(MSG_OWN, 0, own_at(l)); return; }
    { int b = who_of(&CUR, l) * 4 + patch_of(l) + set_of(l), again = 1; while (again) { again = 0; for (i = 0; i < NOWN; i++) if (own[i].used && own[i].layer == l && own[i].base == b && own[i].n == n) { n++; again = 1; } }
      for (i = 0; i < NOWN && own[i].used; i++) {} if (i == NOWN) { say(MSG_OWN, 1, 0); return; }
      own[i].used = 1; own[i].layer = (u8)l; own[i].base = (u8)b; own[i].n = (u8)n; memcpy(own[i].v, CUR.snd[l - 1], 8); memcpy(own[i].e, CUR.env[l - 1], 5); own_rev++; say(MSG_OWN, 0, i); }
}
static void own_drop(int l) { int i = own_at(l); if (i < 0) return; own[i].used = 0; own_rev++; say(MSG_OWN, 2, 0); }
static void kit_turn(int n)                        /* the drums: the animal's own kits first. Techno has four, everyone else two */
{
    u8 c[NC * 2 + 2]; int i, j, m = 0, at = 0, cur = who_of(&CUR, 0) * 4 + (steel(&CUR) ? patch_of(0) : patch_of(0) & 1); touch(50);
    for (i = 0; i < NC; i++) { int f = (CUR.face + i) % NC; for (j = 0; j < (f == C_SSSVEN ? 4 : 2); j++) { if (f * 4 + j == cur) at = m; c[m++] = (u8)(f * 4 + j); } }
    i = c[(at + (n > 0 ? 1 : m - 1)) % m]; who_set(&CUR, 0, i >> 2); CUR.patch[0] = (u8)((CUR.patch[0] & 0xFC) | (i & 3)); CUR.hand |= 1 | SOFT(0); CUR.bank |= 48; own_say(0);
}
static void sound_turn(int l, int n)                /* a layer's sound: the animal's own first, then everyone else's, then yours */
{
    if (!l) { kit_turn(n); return; }
    int per = 4, all = NC * per, q, i, m = 0, at = own_at(l), u[NOWN]; touch(50 + l);
    for (i = 0; l && i < NOWN; i++) if (own[i].used && own[i].layer == l) u[m++] = i;
    q = ((who_of(&CUR, l) - CUR.face + NC) % NC) * per + (patch_of(l) & (per - 1)); if (at >= 0) for (i = 0; i < m; i++) if (u[i] == at) q = all + i;
    q = (q + (n > 0 ? 1 : all + m - 1)) % (all + m); if (l) { memset(CUR.snd[l - 1], 0, 8); memset(CUR.env[l - 1], 0, 5); }
    i = q < all ? ((CUR.face + q / per) % NC) * 4 + q % per : own[u[q - all]].base; if (q >= all) { memcpy(CUR.snd[l - 1], own[u[q - all]].v, 8); memcpy(CUR.env[l - 1], own[u[q - all]].e, 5); }
    who_set(&CUR, l, i >> 2 & 7); CUR.patch[l] = (u8)((CUR.patch[l] & 0xFC) | (i & 3)); CUR.hand |= (u8)(1 << l); if (l == L_CHORD || l == L_LEAD) { if (q >= all && !(i & 192)) CUR.sty &= (u8)~(1 << l); else CUR.sty |= (u8)(1 << l); }
    if (l) { if (q >= all && !(i & 32)) CUR.sty &= (u8)~ACB(l); else CUR.sty |= (u8)ACB(l); }
    if (l) { if (q >= all && !(i & 128)) CUR.bank &= (u8)~(1 << (l - 1)); else CUR.bank |= (u8)(1 << (l - 1)); }
    if (l) soft_to(&CUR.hand, l, q >= all && (i & 224) != 96 ? 0 : SOFTS);
    if (l) layer_off(l); own_say(l);
}

/* ---- a step at a time */
static int nbars(void) { int n = CUR.len[S.sel] / 16; return n < 1 ? 1 : n; }
static int epages(void) { return S.sel ? 5 : 2; }
static int step_on(int l, int s) { int j; if (!l) return (CUR.k.v[edrum][s] & 127) && CUR.k.th[edrum][s] <= CUR.knob[0]; for (j = 0; j < NP; j++) if (alive(&CUR.m[l - 1].e[s][j])) return 1; return 0; }
static ev_t *first(int l, int s) { int j; for (j = 0; j < NP; j++) if (alive(&CUR.m[l - 1].e[s][j])) return &CUR.m[l - 1].e[s][j]; return 0; }
static void by_me(int l) { CUR.ed |= (u8)(1 << l); }      /* a step was changed by hand, so LONGER leaves the new bars empty */
static int note_deg(int l, const ev_t *e, int s)    /* where a note sits, counted from the key */
{
    int d = e->deg, r = chord_at((u32)s); if (e->fl & F_ABS) return d; if (e->fl & F_CHORD) return (s & 15) >= 14 ? chord_at((u32)s + 2) : r; if (l == L_BASS) return d + (r > 3 ? r - 7 : r); return e->fl & F_SNAP ? snap(d, r) : d;
}
static void hear(int l, int s)                      /* what was just changed, when nothing plays */
{
    int j; if (playing) return; if (!l) { drum_hit(edrum, .8f); return; } layer_off(l); for (j = 0; j < NP; j++) if (alive(&CUR.m[l - 1].e[s][j])) fire_riff(l, &CUR.m[l - 1].e[s][j], (u32)s, 1.f);
}
static void step_make(int l, int s)
{
    CUR.has[l] = 1; if (!l) { CUR.k.v[edrum][s] = 105 | 128; CUR.k.th[edrum][s] = 0; CUR.dmute &= (u16)~(1 << edrum); }
    else { mel_t *m = &CUR.m[l - 1]; memset(m->e[s], 0, sizeof m->e[s]); if (l == L_CHORD) put(m, s, 0, 100, 7, F_CHORD, 0); else put(m, s, elast[l], 100, 3, l == L_BASS ? 0 : F_ABS, 0); }
}
static void step_clear(int l, int s) { int d = l ? 0 : edrum, w; if (l) memset(CUR.m[l - 1].e[s], 0, sizeof CUR.m[0].e[0]); else { CUR.k.v[edrum][s] = 0; CUR.k.th[edrum][s] = 0; } for (w = 0; w < 3; w++) lk_set(l, s, w | d << 4, 0); }
static void edit_key(int i, int down)
{
    int l = S.sel, s = ebar * 16 + i;
    if (epage == EP_STEPS) {
        if (down) { if (s >= CUR.len[l]) return; kwas = (u8)(esel == s && step_on(l, s)); kused = 0; esel = s; memset(eacc, 0, sizeof eacc); if (!step_on(l, s)) { touch(100 + s); step_make(l, s); by_me(l); } if (!kwas) hear(l, s); }
        else if (esel == s && kwas && !kused) { touch(200 + s); step_clear(l, s); by_me(l); kwas = 0; }
        return; }
    if (epage == EP_CHORDS && down) {
        if (i < 6) { touch(300); CUR.maj = (u8)i; S.keyset = 1; all_off(); say(MSG_SCALE, i, 0); }
        else if (i >= 8 && i < 8 + NC) { const i8 *p; u8 t[4]; int k, tries = 9; touch(301 + i); do { p = i == 8 ? PR4[ri(N(PR4))] : PRX[i - 8][ri(8)]; for (k = 0; k < 4; k++) t[k] = (u8)p[k]; } while (--tries && !memcmp4(t, CUR.prog)); memcpy(CUR.prog, t, 4); say(MSG_CHORDS, i - 8, 0); }
        if (!playing) { taste(L_CHORD); } }
}
static int slow(int k, int n, int per) { int q; if ((eacc[k] > 0) != (n > 0)) eacc[k] = 0; eacc[k] += n; q = eacc[k] / per; eacc[k] -= q * per; return q; }
static int cl(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static const u8 OFT[6] = {0, 90, 75, 50, 25, 10};     /* how often, in a hundred; 0 is always */
/* the envelope of a layer: attack, hold, decay, sustain, release, and length, which is the last three at once */
enum { E_ATT, E_HOLD, E_DEC, E_SUS, E_REL, E_LEN };
static const u8 ENVK[4] = {E_ATT, E_HOLD, E_DEC, E_REL};      /* the four knobs of its page */
static void env_turn(int l, int what, int n)
{
    static u32 t; i8 *s = CUR.snd[l - 1], *e = CUR.env[l - 1], *v = what == E_ATT ? &s[4] : what == E_LEN ? &s[5] : &e[what - E_HOLD];
    touch(600 + l * 8 + what); if (!e[4]) { e[4] = 1; s[4] = (i8)(s[4] * 7 / 9); }      /* the attack reaches further now; what START was set to stays where it was */
    *v = (i8)cl(*v + n * 2, what == E_HOLD ? 0 : -64, 63); CUR.hand |= (u8)(1 << l); pt(l); if (!playing && now_ms_f - t > 220) { t = now_ms_f; taste(l); }
}
/* another instrument can be picked without the page knowing (its loop length, sound or player changed while its button was held): drums
 * have the kit where the others have a sound, and neither has the other's pages */
static void edit_fit(void) { if (page != P_EDIT || epage == EP_STEPS) return; if (!S.sel && epage != EP_KIT) epage = EP_KIT; else if (S.sel && epage == EP_KIT) epage = EP_SOUND; }
static void edit_knob(int k, int n)
{
    int l = S.sel, s = esel, q = n, j; if (clip_play >= 0) unclip();
    if (epage == EP_ENV) { env_turn(l, ENVK[k], n); return; }
    if (epage == EP_SHAPE && k < 2) { env_turn(l, k ? E_LEN : E_ATT, n); return; }
    if (epage == EP_SOUND || epage == EP_SHAPE) { i8 *v = &CUR.snd[l - 1][(epage == EP_SHAPE) * 4 + k]; touch(400 + epage * 4 + k); *v = (i8)cl(*v + n * 2, -64, 63); CUR.hand |= (u8)(1 << l); pt(l); { static u32 t; if (!playing && now_ms_f - t > 220) { t = now_ms_f; taste(l); } } return; }
    if (epage == EP_KIT) { if (k == 3) { if (!(q = slow(3, n, 4))) return; touch(423); CUR.ksw[edrum] = (u8)((CUR.ksw[edrum] + (q > 0 ? 1 : NC * 2)) % (NC * 2 + 1)); say(MSG_SWAP, CUR.ksw[edrum], edrum); }
        else { int w = k == 0 && ks_down() >= 0 ? 3 : k; touch(420 + w); if (w == 3) kused = 1; CUR.ktw[edrum][w] = (i8)cl(CUR.ktw[edrum][w] + n * 2, -64, 63); } if (!playing) { kit_sync(); drum_hit(edrum, .85f); } return; }
    if (epage == EP_CHORDS) { if (!(q = slow(k, n, 3))) return; touch(430 + k); CUR.prog[k] = (u8)(((CUR.prog[k] + (q > 0 ? 1 : 6)) % 7));
        if (k * 16 >= CUR.len[L_CHORD] && CUR.has[L_CHORD]) { int o = CUR.len[L_CHORD], i, t = k > 1 ? 64 : 32; for (i = o; i < t; i++) memcpy(CUR.m[1].e[i], CUR.m[1].e[i % o], sizeof CUR.m[1].e[0]); CUR.len[L_CHORD] = (u8)t; }
        if (!playing) { layer_off(L_CHORD); play_chord(L_CHORD, CUR.prog[k], .8f, (int)(SR * .5f), -1); } return; }
    if (s < 0 || !step_on(l, s)) { if (!l && k == 0 && (q = slow(0, n, 4))) { edrum = (u8)((edrum + q) & 15); drum_hit(edrum, .8f); } return; }
    if (k == 0 && ks_down() >= 0 && l) { q = lk_get(l, s, 1); touch(500 + s); kused = 1; lk_set(l, s, 1, cl(q + n * 2, -64, 63)); hear(l, s); return; }      /* holding the step: its own brightness */
    if (!l) {
        u8 *v = &CUR.k.v[edrum][s];
        if (k == 0) { if ((q = slow(0, n, 4))) { edrum = (u8)((edrum + q) & 15); esel = -1; drum_hit(edrum, .8f); } return; }
        touch(440 + k); if (k == 1) *v = (u8)((*v & 128) | cl((*v & 127) + n * 2, 8, 127));
        else if (k == 2) { q = lk_get(0, s, 2 | edrum << 4); lk_set(0, s, 2 | edrum << 4, cl(q + n, -24, 24)); }
        else if ((q = slow(3, n, 5))) { for (j = 0; j < 5 && OFT[j] != lk_get(0, s, edrum << 4); j++) {} lk_set(0, s, edrum << 4, OFT[cl(j - q, 0, 5)]); }
        if (!playing) { note_kt = lk_get(0, s, 2 | edrum << 4); drum_step(edrum, (float)(*v & 127) * (1.f / 127.f)); }
        by_me(0); return; }
    { ev_t *e = first(l, s); if (k == 0) { if (!(q = slow(0, n, 3))) return; } else if (k > 1 && !(q = slow(k, n, k == 2 ? 4 : 5))) return; touch(450 + k);
      if (k == 0) { if (e->fl & F_FX) { static const u8 X[] = {X_ZAP, X_BLIP, X_RIMECHO, X_CHIRP, X_REV, X_RISER, X_DROP}; for (j = 0; j < 6 && X[j] != e->deg; j++) {} e->deg = (i8)X[(j + 70 + q) % 7]; }
          else if (l == L_BASS && !(e->fl & F_ABS)) { e->deg = (i8)cl(e->deg + q, -7, 14); elast[l] = e->deg; }
          else { e->deg = (i8)cl(note_deg(l, e, s) + q, l == L_CHORD ? 0 : -3, l == L_CHORD ? 6 : 14); e->fl = (u8)((e->fl | F_ABS) & ~F_SNAP); if (l != L_CHORD) elast[l] = e->deg; } }
      else for (j = 0; j < NP; j++) { ev_t *t = &CUR.m[l - 1].e[s][j]; if (!alive(t)) continue; if (k == 1) t->vel = (u8)cl(t->vel + n * 2, 8, 127); else if (k == 2) { int len = (t->len + 4) / 4 + q; t->len = (u8)(cl(len, 1, 16) * 4 - 1); if (len < 1) t->len = 1; t->fl &= (u8)~F_SLIDE; } }
      if (k == 3) { for (j = 0; j < 5 && OFT[j] != lk_get(l, s, 0); j++) {} lk_set(l, s, 0, OFT[cl(j - q, 0, 5)]); }
      by_me(l); if (k != 3) hear(l, s); }
}
static void edit_open(void) { page = P_EDIT; epage = EP_STEPS; ebar = 0; esel = -1; say(MSG_EDIT, epage, 0); }
static void edit_page(int n) { static const u8 PG[5] = {EP_STEPS, EP_SOUND, EP_SHAPE, EP_ENV, EP_CHORDS}; int c = epages(), at; for (at = 0; at < 4 && PG[at] != epage; at++) {} if (epage == EP_KIT) at = 1; at = (at + (n > 0 ? 1 : c - 1)) % c; epage = (u8)(!S.sel && at == 1 ? EP_KIT : PG[at]); esel = -1; memset(eacc, 0, sizeof eacc); say(MSG_EDIT, epage, 0); }
static void edit_layer(int l) { S.sel = (u8)l; esel = -1; if (ebar >= nbars()) ebar = 0; if (!l && epage != EP_STEPS) epage = EP_KIT; else if (l && epage == EP_KIT) epage = EP_SOUND; say(MSG_PICK, l, 0); }
static void edit_lights(u32 *kl, u32 *kg, u32 cs)
{
    int i, l = S.sel;
    if (epage == EP_STEPS) { for (i = 0; i < 16; i++) { int s = ebar * 16 + i; if (s < CUR.len[l] && step_on(l, s)) *kg |= 1u << i; if (playing && (int)(cs % CUR.len[l]) == s) *kl |= 1u << i; } }
    else if (epage == EP_CHORDS) { *kg |= 0x3F3Fu; *kl |= 1u << CUR.maj; }
    else if (epage == EP_KIT) { *kg = 0xFFFFu; for (i = 0; i < ND; i++) if (dr[i].on && dr[i].t < .09f) *kl |= 1u << i; }
    else { int r = chord_at(cs); for (i = 0; i < 16; i++) if (in_chord(i, r)) *kg |= 1u << i; }
}
static void edit_disp(i32 *d)                       /* 80-111: what the edit pages draw */
{
    int i, l = S.sel, s; d[80] = epage; d[81] = ebar; d[82] = esel; d[83] = edrum; d[84] = upos | ucnt << 8; d[85] = skey; d[86] = own_rev; d[87] = own_at(l);
    for (i = 0; i < NL; i++) d[104 + i] = CUR.lkey[i]; for (i = 0; i < 4; i++) d[112 + i] = CUR.prog[i]; { int n = 0; for (i = 0; i < NOWN; i++) n += own[i].used; d[109] = n; } d[111] = own_at(l) < 0 ? 0 : own[own_at(l)].n;
    for (i = 0; i < 16; i++) { s = ebar * 16 + i; d[88 + i] = 0; if (s >= CUR.len[l]) { d[88 + i] = -1; continue; } if (!step_on(l, s)) continue;          /* note, how hard, steps long, how often, kind */
        if (!l) d[88 + i] = (lk_get(0, s, 2 | edrum << 4) + 64) | (CUR.k.v[edrum][s] & 127) << 7 | 1 << 14 | lk_get(0, s, edrum << 4) << 20 | 1 << 27;
        else { ev_t *e = first(l, s); int fx = e->fl & F_FX, nt = fx ? e->deg : note_for(l, note_deg(l, e, s)) + 12 * riff_oct(l); if (l == L_CHORD) nt = note_deg(l, e, s); d[88 + i] = nt | e->vel << 7 | ((e->len + 4) / 4 > 63 ? 63 : (e->len + 4) / 4) << 14 | lk_get(l, s, 0) << 20 | (fx ? 2 : l == L_CHORD ? 3 : 1) << 27; } }
    for (i = 0; i < 4; i++) d[116 + i] = epage == EP_KIT ? (i == 3 ? CUR.ksw[edrum] : CUR.ktw[edrum][i]) : l ? CUR.snd[l - 1][(epage == EP_SHAPE) * 4 + i] : 0;
    d[120] = epage == EP_KIT ? CUR.ktw[edrum][3] : esel >= 0 ? lk_get(l, esel, 1) : 0;
}
