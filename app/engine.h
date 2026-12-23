/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* what app.c uses of the engine (hp.c, fm1.h). From the sound: hp_render and every press. From the main loop: the rest */
#pragma once
void hp_init(float sr, unsigned seed); int hp_restore(void); void hp_render(int n); void hp_gain(float g); void hp_stop(void); int hp_shed(void); int hp_called(void);
float *hp_left(void); float *hp_right(void);
void hp_button(int b, int down); void hp_key(int i, int down); void hp_move(int m, int down); void hp_turn(int e, int n, int fast);
int hp_work(unsigned now); int hp_unsaved(void); int hp_save_now(void);
int *hp_disp(void); const char *hp_patch_name(int l, int p);
enum { HPE_NEW, HPE_GROOVE, HPE_CHAR, HPE_K1 };
