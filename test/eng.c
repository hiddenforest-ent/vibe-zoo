/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* the engine alone, for the tests: with HP_FM1 its flash is an array here */
#ifdef STRESS
#include <stdio.h>
#include <stdlib.h>
#endif
#define key_t keyt_
#include "../app/dsp.h"
static int snares;                                  /* how many snares were hit, for roll.py */
#define drum_hit(d, v) (snares += (d) == D_SNARE, drum_hit(d, v))
float t_log[4096]; int t_n;                         /* the notes as they sound: layer * 1000 + pitch */
#define note_on(l, p, m, ...) (t_log[t_n++ & 4095] = (float)(l) * 1000.f + (m), note_on(l, p, m, __VA_ARGS__))
#include "../app/hp.c"
#ifdef HP_FM1
_Static_assert(sizeof(loop_t) == 7570 && sizeof S == 7584, "saved clips and loops count on these sizes");
float t_fx(int q, int m) { return q == 0 ? cur_t[m] : q == 1 ? cur_s[m] : q == 2 ? set_t[m] : q == 3 ? set_s[m] : q == 4 ? swl : q == 5 ? swh : q == 6 ? tape_v : q == 7 ? st_sl : q == 8 ? dl_time * 2.f / step_samples() : mine[m]; }      /* for fx.py: what an effect is set to */
void hp_fx_at(int m, int at) { fx_at[m] = (u8)at; } int t_hits(void) { return snares; } int t_kept(void) { return roll_kept; }
u8 fl_m[OB_N][OBJ_B]; int fl_n[OB_N], fl_fail, fl_writes, par_on;
/* irq_on: the sound breaks in at every point where it may, and presses things while it is there */
int irq_on, in_irq, irq_n; static u32 ir = 7; static u32 irr(u32 n) { ir = ir * 1664525u + 1013904223u; return (ir >> 12) % n; }
static void irq(void) { u32 k; if (!irq_on || in_irq) return; in_irq = 1; irq_n++; for (k = irr(4); k; k--) { hp_render(128); }
    if (!irr(3)) switch (irr(7)) { case 0: hp_button(B_PLAY, 1); hp_button(B_PLAY, 0); break; case 1: hp_button(B_KEEP, 1); hp_button(B_KEEP, 0); break; case 2: hp_button(B_CLIPS, 1); hp_button(B_CLIPS, 0); break; case 3: hp_key((int)irr(16), 1); break; case 4: hp_key((int)irr(16), 0); break; case 5: hp_turn(E_NEW, 1, 1); break; default: hp_turn(E_GROOVE, 1, 0); }
    if (!irr(40)) for (k = irr(900); k; k--) hp_render(128);
    in_irq = 0; }
u32 hpx_lock(void) { irq(); return 0; } void hpx_unlock(u32 f) { (void)f; irq(); }
int hpx_save(int o, const void *p, u32 n) { irq(); if (n > OBJ_B || fl_fail) return -1; memcpy(fl_m[o], p, n); fl_n[o] = (int)n; fl_writes++; irq(); return 0; }
int hpx_load(int o, void *p, u32 max) { irq(); if (fl_n[o] <= 0) return -1; if ((u32)fl_n[o] > max) return -1; memcpy(p, fl_m[o], (u32)fl_n[o]); return fl_n[o]; }
int hpx_par(void (*fn)(u32), u32 a) { if (!par_on) return 0; fn(a); return 1; }
int hpx_join(void) { return 0; }
#endif
#ifdef STRESS
int main(int c, char **v) { u32 seed = (u32)atoi(v[1]); int i, j, bad = 0; ir = seed * 77u + 1; hp_init(44100.f, seed); hp_restore(); hp_button(B_PLAY, 1); hp_button(B_PLAY, 0); irq_on = 1;
    for (i = 0; i < (c > 2 ? atoi(v[2]) : 6000); i++) { if (!(i % 200)) { store_loop(-1); } if (!(i % 1500) && i) { fl_n[1 + irr(48)] = (int)irr(700); }
        hp_work((u32)i * 40u); hp_disp(); hp_render(128); for (j = 0; j < 128; j++) if (!(ol[j] < 1.31f && ol[j] > -1.31f)) bad++; }
    { int n = 0; for (i = 0; i < NCLIP; i++) n += shelf[i].used; printf("seed %u: %d breaks, %d saves, %d clips, %d bad\n", seed, irq_n, fl_writes, n, bad); } return bad != 0; }
#endif
