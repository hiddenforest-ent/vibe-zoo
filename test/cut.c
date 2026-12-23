/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* Power cuts while something is being saved, on fm1-base's own storage code and Vibe Zoo's layout. A cut leaves the sector it was working
 * on uncertain (it can read differently each time, and M-Flasher then refuses the whole flash) until it has been erased again.
 * After a cut the firmware starts, and saves the loop once (hp_restore): is the sector sound again, and is everything still there?
 * gcc -O2 -w -I$FM1B/include -I$FM1B/device -Iapp -o /tmp/cut test/cut.c && /tmp/cut */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static uint8_t nor[0x100000], shaky[256]; static int cut_at = -1, early; static uint32_t R = 7; static uint32_t rnd(uint32_t n) { R ^= R << 13; R ^= R >> 17; R ^= R << 5; return R % n; }
static int st_read(uint32_t o, void *d, uint32_t n) { memcpy(d, nor + o, n); return 0; }
static int cut(void) { return cut_at >= 0 && !cut_at--; }
static int off_;                              /* the power is off */
static int st_erase(uint32_t o)
{
    uint32_t i; if (off_) return -9;
    if (cut()) { off_ = 1; shaky[o >> 12] = 1; if (early) { for (i = 0; i < 4096; i++) if (rnd(4096) < 3) nor[o + i] &= (uint8_t)rnd(256); }      /* hardly begun: nearly all of it still reads as before */
        else { int m = (int)rnd(3); for (i = 0; i < 4096; i++) nor[o + i] = m == 0 ? 0 : m == 1 ? (uint8_t)(rnd(256) | rnd(256)) : rnd(200) ? 0xFF : (uint8_t)rnd(256); } return -9; }
    memset(nor + o, 0xFF, 4096); shaky[o >> 12] = 0; return 0;
}
static int st_prog(uint32_t o, const void *s, uint32_t n)
{
    uint32_t i, k = n; if (off_) return -9; if (cut()) { off_ = 1; shaky[o >> 12] = 1; k = rnd(n); }
    for (i = 0; i < k; i++) nor[o + i] &= ((const uint8_t *)s)[i]; return off_ ? -9 : 0;
}
#include "app.h"
#ifndef PLAT_STORE_MAX
#include "plat.h"
#endif
#include "storage.c"
static uint8_t want[OBJ_NOBJ][ST_PAYLOAD_MAX], buf[ST_PAYLOAD_MAX]; static int wl[OBJ_NOBJ];
static int wrong(int but) { int o, n, b = 0; for (o = OBJ_LOOP; o < OBJ_LOOP + 61; o++) { n = st_load((uint32_t)o, buf, sizeof buf); if (o != but && (n < 0 ? 0 : n) != wl[o]) b++; else if (o != but && n > 0 && memcmp(buf, want[o], (size_t)n)) b++; } return b; }
static int save(int o, int l) { int i, r; static uint8_t p[ST_PAYLOAD_MAX]; for (i = 0; i < l; i++) p[i] = (uint8_t)rnd(256); r = st_save((uint32_t)o, p, (uint32_t)l); if (!r) { memcpy(want[o], p, (size_t)l); wl[o] = l; } return r; }
int main(void)
{
    int e, t, i, left[2][4] = {{0}}, lost = 0, runs[2] = {0};
    for (e = 0; e < 2; e++) for (t = 0; t < 3000; t++) {
        int clips = (int)rnd(61), o, l; memset(nor, 0xFF, sizeof nor); memset(shaky, 0, sizeof shaky); memset(wl, 0, sizeof wl); off_ = 0; cut_at = -1; early = e; st_pool_scan = APP_STORE_POOL_OLD;
        for (i = 0; i < clips; i++) { save(OBJ_LOOP + 1 + (int)rnd(60), 200 + (int)rnd(3000)); if (!rnd(2)) save(OBJ_LOOP, 2500); } for (i = (int)rnd(90); i; i--) save(OBJ_LOOP, 2500);
        o = rnd(3) ? OBJ_LOOP : OBJ_LOOP + 1 + (int)rnd(60); l = 200 + (int)rnd(3000); cut_at = rnd(2) || e ? 0 : (int)rnd(2 + (l + 255) / 256); if (save(o, l) != -9) { cut_at = -1; continue; }
        runs[e]++; off_ = 0; cut_at = -1; lost += wrong(o);
        { int n = st_load((uint32_t)o, buf, sizeof buf); if (n > 0) { memcpy(want[o], buf, (size_t)n); wl[o] = n; } }      /* as it was, or as it was to be */
        for (i = 0; i < 4; i++) { int k, s = 0; for (k = 0; k < 256; k++) s += shaky[k]; left[e][i] += s > 0; save(OBJ_LOOP, 2500); }
        lost += wrong(-1); }
    for (e = 0; e < 2; e++) printf("%s: %d cuts; an uncertain sector left after 0, 1, 2, 3 saves: %d %d %d %d\n", e ? "just as an erase begins" : "anywhere in a save", runs[e], left[e][0], left[e][1], left[e][2], left[e][3]);
    printf("things lost: %d\n", lost); return lost != 0;
}
