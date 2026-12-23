# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# drums picked behind the edit page's back: its knobs must not write in front of the sounds (found by asan.sh, seed 51, on 2026-12-23)
from eng import *
F=0
for how in('oct','groove','char'):
    for page in range(1,5):
        e=E('e_FM1'); x=e.x; e.tap(10); e.run(2.2); e.tap(1); e.run(2.2); x.hp_button(9,1); e.run(.7); x.hp_button(9,0); e.run(.1)
        for i in range(page): x.hp_turn(2,1,0); e.run(.02)
        was=e.d()[80]; x.hp_button(0,1); e.run(.05)
        if how=='oct': x.hp_button(12,1); x.hp_button(12,0)
        elif how=='groove': x.hp_turn(1,1,0)
        else: x.hp_turn(2,1,0)
        x.hp_turn(3,1,0) if 0 else None; x.hp_button(0,0); a=e.st()
        for k in(4,5,6): x.hp_turn(k,2,0)
        d=e.d(); c=d[3]==4 and (d[2]>0 or d[80] in(0,4)); F+=not c; print('ok  ' if c else 'FAIL',how,'page',was,'then',d[80],'sel',d[2])
print('failed',F); sys.exit(F>0)
