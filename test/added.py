# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# what you play waits, without a word, until KEEP is pressed with its instrument held
from eng import *
F=0
def ok(n,c,x=''):
    global F; F+=not c; print('ok  ' if c else 'FAIL',n,x)
e=E('e_FM1'); x=e.x; hold=lambda b,t=.1:(x.hp_button(b,1),e.run(t)); up=lambda b:(x.hp_button(b,0),e.run(.1))
e.tap(10); e.run(2.2); e.tap(1); e.run(2.2)
def riff(): 
    for k in(2,4,6): x.hp_key(k,1); e.run(.2); x.hp_key(k,0); e.run(.1)
a=e.st(); riff(); e.run(3); ok('nothing blinks or asks',e.d()[31]!=6 and not e.d()[5]&3,(e.d()[31],e.d()[5])); m=e.d()[14]; e.tap(1); e.run(.1); ok('the button only turns it off and on',e.d()[14]!=m); e.tap(1); e.run(9)
hold(1); ok('held: KEEP blinks',e.d()[5]>>11&1); e.tap(11); e.run(.1); up(1); ok('added, still on, no keep page',e.d()[31]==6 and e.d()[14]==1 and e.d()[3]==0,e.d()[31]); b=e.st(); ok('the loop changed',a!=b)
hold(1); e.tap(11); e.run(.05); ok('a second time: nothing to add',e.d()[31]==37 and e.d()[32]==4,e.d()[31:33]); up(1); ok('and it stays on',e.d()[14]==1)
x.hp_button(6,1); e.tap(12); x.hp_button(6,0); e.run(.1); ok('undone',e.d()[31]==20 and e.d()[32]==0)
riff(); e.tap(10); e.run(.5); hold(1); e.tap(11); up(1); ok('also after stopping',e.d()[31]==6,e.d()[31])
e.tap(10); e.run(1); riff(); hold(2); e.tap(11); ok('another instrument: no',e.d()[31]==37); up(2); hold(1); e.tap(11); ok('right away, for its own',e.d()[31]==6); up(1)
e.tap(0); e.run(.1); e.tap(0) if e.d()[2] else 0; riff(); hold(0); e.tap(11); ok('drums too',e.d()[31]==6,e.d()[31]); up(0)
hold(1,.9); up(1); ok('held only to look: still on',e.d()[14]==1); print('failed',F); sys.exit(F>0)
