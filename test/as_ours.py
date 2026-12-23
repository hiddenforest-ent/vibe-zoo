# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
"""What the FM-1 does differently on purpose after trying it on a real one, done to a copy of the browser's engine, so that
same.py still compares everything else. Usage: as_ours.py HP.C"""
import sys
CHANGES = [
    ("static u8 offer; static u32 offer_t;", "static u8 offer;"),                          # no ADD IT: it waits until KEEP is pressed with the instrument held
    ("    npn = 0; offer = 0; if (pend_any) bring_in();", "    if (pend_any) bring_in();"),
    ("moves_off(); offer = 0; npn = 0;", "moves_off(); offer = npn > 0;"),
    ("offer = 1; offer_t = s;", "offer = 1;"),
    ("    if (offer && s > offer_t + 64u) { offer = 0; npn = 0; }\n", ""),
    ("    if (offer && l == plast_layer) { merge(); return; }\n", ""),
    ("    if (offer) { if (blink) { lit |= 1u << plast_layer; glow |= 1u << plast_layer; } else lit &= ~(1u << plast_layer); }\n", "    if (npn && held[plast_layer] && page != P_SHELF && page != P_KEEP) glow |= 1u << B_KEEP;\n"),
    ("d[35] = offer ?", "d[35] = npn ?"),
    ("        if (b == B_SETUP) for (i = 1; i < NL; i++) if (held[i])", "        if (b == B_KEEP && page != P_SHELF && page != P_KEEP) for (i = 0; i < NL; i++) if (held[i]) { used_hold[i] = used_hold[b] = 1; if (npn && plast_layer == i) merge(); return; }\n        if (b == B_SETUP) for (i = 1; i < NL; i++) if (held[i])"),
    ("    if (CUR.has[l]) { CUR.mute[l] ^= 1;", "    if (now_ms_f - btn_t[l] > 400) return;\n    if (CUR.has[l]) { CUR.mute[l] ^= 1;"),        # held to look at its knobs: not turned off
    ("        if (held[B_PLAY] && k == 0) {", "        if (held[0]) used_hold[0] = 1;\n        if (held[B_PLAY] && k == 0) {"),
]
p = sys.argv[1]; s = open(p).read()
for a, b in CHANGES:
    assert s.count(a) == 1, a; s = s.replace(a, b)
open(p, "w").write(s)
