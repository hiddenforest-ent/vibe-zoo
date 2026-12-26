# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
import ctypes as C, numpy as np, random, sys, os, shutil, tempfile
H=os.path.dirname(os.path.abspath(__file__))
class E:
    n=0
    def __init__(s,lib,seed=9,sr=44100.,little=False,loop=False):      # little: leave little hands mode as it is, on from the first start; most tests want the effects
        E.n+=1; p=tempfile.mktemp(suffix='.so'); shutil.copy(f'{H}/{lib}.so',p); s.x=C.CDLL(p); os.unlink(p); x=s.x; s.fm1='FM1' in lib
        x.hp_init.argtypes=[C.c_float,C.c_uint32]; x.hp_volume.argtypes=[C.c_float]
        for f in('hp_left','hp_right'): getattr(x,f).restype=C.POINTER(C.c_float)
        x.hp_disp.restype=C.POINTER(C.c_int32); x.hp_state.restype=C.c_void_p
        x.hp_init(sr,seed); s.at(0) if lib in('e_FM1','e_orig') and not loop else None; x.hp_volume(.8); s.L=np.ctypeslib.as_array(x.hp_left(),(128,)); s.R=np.ctypeslib.as_array(x.hp_right(),(128,)); s.ms=0.; s.work=True
        if (lib.endswith('FM1') or lib[-3:] in('v14','v15')) and not little:
            f=x.hp_restore
            def off(): r=f(); b=C.c_ubyte.from_address(x.hp_state()+4+7570+5); b.value=b.value or 2; return r
            x.hp_restore=off
        if hasattr(x,'hp_little') and not little: C.c_ubyte.from_address(x.hp_state()+4+7570+5).value=2
        if s.fm1: x.hp_restore()
    def run(s,t,keep=True):
        o=[]
        for i in range(int(t*44100/128)):
            s.x.hp_render(128)
            if keep: o.append(np.stack([s.L,s.R]).copy())
            s.ms+=128/44.1
            if s.fm1 and s.work: s.x.hp_work(int(s.ms))
        return np.concatenate(o,1) if o else np.zeros((2,0))
    def at(s,v): [s.x.hp_fx_at(m,v) for m in range(11)]      # when effects start: most tests want them at once (0), not with the loop
    def d(s): return list(s.x.hp_disp()[:143])
    def st(s): return C.string_at(s.x.hp_state(),s.x.hp_state_size())
    def tap(s,b): s.x.hp_button(b,1); s.run(.05); s.x.hp_button(b,0)
    def lp(s): b=s.st(); return b[4:-8]
