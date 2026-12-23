# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# BUILD UP stays on until DROP: pressed again, through a new groove, a new loop and a new animal, for 24 bars; PLAY/STOP clears it too
from eng import *
F=0
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
for face in range(7):
    e=E('e_FM1'); x=e.x
    for i in range(face): x.hp_turn(2,1,0)
    e.tap(10); e.run(2.2); e.tap(1); e.run(2.2)
    on=lambda:(e.d()[38]>>16&1, e.d()[38]&0xffff, e.d()[42]>>3&1)
    def press(m): x.hp_move(m,1); e.run(.05); x.hp_move(m,0)
    press(3); e.run(2.2); was=on(); press(3); e.run(.3); press(3); press(3); e.run(12); top=on()
    x.hp_turn(1,1,0); e.run(4); g=on(); x.hp_turn(2,1,0); e.run(4); c=on(); x.hp_turn(0,1,1); e.run(8); n=on(); press(3); e.run(4); z=on()
    ok(was[0] and all(v[0] and v[2] for v in(top,g,c,n,z)) and z[1]==1000==top[1],'animal',face,was,top,g,c,n,z)
    press(4); e.run(2.6); ok(not on()[0] and not on()[2],'  DROP ends it',on())
    press(3); e.run(1); e.tap(10); e.run(.1); ok(not on()[0],'  so does stopping',on())
print('failed',F); sys.exit(F>0)
