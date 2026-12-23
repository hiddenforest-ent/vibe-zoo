# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# one save by itself after every start, five seconds in, and no more; the loop and the clips are as they were; a loop that is not ours is left alone
from eng import *
F=0
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
W=lambda e:C.c_int.in_dll(e.x,'fl_writes').value
def start(a=None,junk=0):
    e=E('e_FM1',5)
    if a:
        for n,k in(('fl_m',3840*63),('fl_n',4*63)): t=C.c_ubyte*k; C.memmove(t.in_dll(e.x,n),t.in_dll(a.x,n),k)
    if junk: (C.c_int*63).in_dll(e.x,'fl_n')[0]=900
    e.r=e.x.hp_restore(); return e
a=start(); a.x.hp_turn(1,2,0); a.tap(10); a.run(9); a.tap(7) if 0 else None; a.x.hp_button(7,1); a.run(.8); a.x.hp_button(7,0); a.run(8); w=W(a); ok(w>=2,'a loop and a clip saved',w,a.d()[51])
b=start(a); s=b.st(); ok(b.r==1 and W(b)==0,'started again: nothing written yet'); b.run(4.5); ok(W(b)==0,'nor after 4.5 seconds'); b.run(2); ok(W(b)==1,'once after five'); b.run(90,False); ok(W(b)==1,'and no more in a minute and a half',W(b)); ok(b.st()==s and b.d()[51]==a.d()[51],'nothing changed')
c=start(b); c.run(.1); ok(c.st()==s and c.r==1,'and it opens again')
b=start(a); b.tap(10); b.run(12); ok(W(b)==1 and b.d()[0],'playing goes on over it',W(b))
b=start(a,1); b.run(20,False); ok(b.r==0 and W(b)==0,'a loop that does not open is not written over'); b.x.hp_turn(1,1,0); b.run(8,False); ok(W(b)==1,'until something changes')
b=start(); b.run(8,False); ok(W(b)==1,'an empty flash: saved once')
print('failed',F); sys.exit(F>0)
