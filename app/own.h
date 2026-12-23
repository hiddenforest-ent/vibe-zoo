/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (C) 2026 Hidden Forest */
/* your own patches, kept in the flash as one thing: this, then the table packed. Part of hp.c, after edit.h */
#define OWN_VER 1
static i32 own_kept;
static int own_save(void)                        /* 1: kept, or nothing to do */
{
    i32 r = own_rev; u32 f, n; if (r == own_kept) return 1;
    f = hpx_lock(); memcpy(&wb[0], own, sizeof own); hpx_unlock(f); io[0] = 'O'; io[1] = OWN_VER; io[2] = NOWN; io[3] = sizeof(own_t);
    n = pack((const u8 *)&wb[0], sizeof own, 0, 0, io + 4, OBJ_B - 4, work_h); if (!n || hpx_save(OB_OWN, io, n + 4)) return 0;
    own_kept = r; return 1;
}
static void own_load(void)
{
    int b, n = hpx_load(OB_OWN, io, OBJ_B); own_kept = own_rev; memset(own, 0, sizeof own);
    if (n < 5 || io[0] != 'O' || io[1] != OWN_VER || io[2] != NOWN || io[3] != sizeof(own_t) || unpack(io + 4, (u32)n - 4u, 0, 0, (u8 *)own, sizeof own) != sizeof own) { memset(own, 0, sizeof own); return; }
    for (b = 0; b < NOWN; b++) if (own[b].used && (own[b].used > 1 || own[b].layer < 1 || own[b].layer >= NL || (own[b].base & 31) >= NC * 4)) own[b].used = 0;
}
