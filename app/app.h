/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Vibe Zoo on the FM-1: what the platform (fm1-base) needs to know about this app. After fm1-base's template (MPL-2.0) */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "VIBE ZOO"
#define LOGO_FIRST                       /* Hidden Forest's leaf before the name at the start. Take this line out to leave the leaf out */
#define APP_SPLASH                       /* the first screen is ours, see app_splash */
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 16u)       /* the platform's own canvas is not used: app.c draws in strips of its own */
#define APP_LOOP                         /* saving and reading clips goes on between frames */
#define APP_OVERLOAD                     /* too much to play at once: the quietest tail goes */
#define FM1B_ERASE_SLICED 1              /* the sound plays on while the flash is erased */

/* The store. The loop, the clips and your sounds share 66 sectors, so saving wears them evenly, and what was there before is only
 * written over once the new copy is safe. The numbers are in the saved records: keep them from one version to the next */
enum { OBJ_PANEL, OBJ_LOOP, OBJ_NOBJ = OBJ_LOOP + 63 };        /* from OBJ_LOOP on, the engine's own list: OB_ in fm1.h (the loop, 48 clips, your sounds, 13 second halves) */
#define APP_STORE_MAP {0xDC000u}
#define APP_STORE_POOL
#define APP_STORE_POOL_BASE 0x97000u
#define APP_STORE_POOL_N 66u
#define APP_STORE_POOL_OLD 66u
#define APP_STORE_POOL_OBJ0 OBJ_LOOP
#define APP_STORE_POOL_OBJN 63

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_loop(void);
void app_overload(void);
void app_splash(void);
void app_say(const char *a, const char *b);

/* the host simulator's checks: playing, page, layers (bits), tempo, clips (bits), perf (bits), key, groove, sel, unsaved, warn, fps */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
