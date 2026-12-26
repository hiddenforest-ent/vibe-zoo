# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# On the edit pages OCT- and OCT+ move the whole riff; everywhere else the white keys. Everything goes up to +2
import sys; sys.argv=[sys.argv[0]]
from eng import *
F=0; OCTM,OCTP,SEQ=12,13,9; LOW={1:-1,2:-1,3:-2,4:-1}
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
class X(E):
    def __init__(s,face=0,g=1,seed=9,lib='e_FM1'): super().__init__(lib,seed); [s.x.hp_turn(2,1,0) for i in range(face)]; [s.x.hp_turn(1,1,0) for i in range(g)]; s.log=(C.c_float*4096).in_dll(s.x,'t_log') if lib=='e_FM1' else None; s.k=C.c_int.in_dll(s.x,'t_n') if s.log else None
    def pick(s,l):
        for i in range(3):
            if s.d()[2]!=l or s.d()[13+l]&2: s.tap(l); s.run(.02)
        assert s.d()[2]==l
    def edit(s): s.x.hp_button(SEQ,1); s.run(.7); s.x.hp_button(SEQ,0); assert s.d()[3]==4
    def oct(s,n): [(s.x.hp_button(OCTP if n>0 else OCTM,1),s.x.hp_button(OCTP if n>0 else OCTM,0)) for i in range(abs(n))]
    def notes(s,l,t):
        a=s.k.value; s.run(t); return [round(s.log[i&4095]-1000*l,2) for i in range(a,s.k.value) if int(s.log[i&4095]//1000)==l]
print('--- the riff')
for face in range(7):
    for l in(1,2,3,4):
        a,b=X(face,2+l),X(face,2+l); [e.pick(l) for e in(a,b)]; [e.edit() for e in(a,b)]; [e.tap(10) for e in(a,b)]; [e.run(.2) for e in(a,b)]
        for n in(1,1,1,-1,-1,-1,-1,-1,-1):
            a.oct(n); v=a.d()[142]; p,q=a.notes(l,2.2),b.notes(l,2.2); fx=84. if l==4 else None; g=len(p)==len(q) and all(x-y==12*v or (y==fx and x==y) for x,y in zip(p,q)) and LOW[l]<=v<=2; ok(0,face,l,v,p[:6],q[:6]) if not g else None
            if n>0 and v==2: top=1
        a.oct(9); ok(0,'top',face,l) if a.d()[142]!=2 else None; a.oct(-9); ok(0,'bottom',face,l,a.d()[142]) if a.d()[142]!=LOW[l] else None; a.oct(-LOW[l]); ok(0,'back',face,l) if a.d()[142] or [e.notes(l,2.2) for e in(a,)][0]!=b.notes(l,2.2) else None
        others=[k for k in range(1,5) if k!=l]
ok(1,'every note of it by whole octaves, up to +2, for all animals and instruments, and back to what it was')
e=X(0,1); e.pick(3); e.edit(); e.oct(2); w=e.d()[124]; e.tap(6); ok(e.d()[142]==2 and w==0,'the white keys stay where they are'); e.oct(1); ok(e.d()[124]==1 and e.d()[142]==2,'and outside the edit pages only they move'); e.oct(9); ok(e.d()[124]==2,'also up to +2')
for l in(1,2,4): e.pick(l); e.oct(9); ok(e.d()[124]==2,'white keys of instrument',l,'up to +2'); 
for l in(2,3,4):
    e=X(1,1); e.pick(l); got=[]
    for o in(0,1,1): e.oct(o) if o else None; a=e.k.value; e.x.hp_key(3,1); e.run(.1); e.x.hp_key(3,0); got.append(sorted(e.log[i&4095]-1000*l for i in range(a,e.k.value)))
    ok(got[0] and all(abs(y-x-12)<.01 for u,v in zip(got,got[1:]) for x,y in zip(u,v)),'a white key sounds an octave higher each time',l,got)
print('--- played notes that join a moved riff')
for l,o in((3,2),(2,1),(4,1),(1,1),(3,-1)):
    e=X(1,1); e.pick(l); e.edit(); e.oct(o); e.tap(6); e.tap(10); e.run(.4); a=e.k.value; e.x.hp_key(4,1); e.run(.2); e.x.hp_key(4,0); got=[round(e.log[i&4095]-1000*l,2) for i in range(a,e.k.value) if int(e.log[i&4095]//1000)==l]; e.run(.1); e.x.hp_button(l,1); e.x.hp_button(11,1); e.x.hp_button(11,0); e.x.hp_button(l,0); later=e.notes(l,8); ok(got and got[-1] in later,l,o,'sound as they were played',got[-1:],sorted(set(later))[:9])
print('--- it stays, and it is saved')
e=X(0,1); e.pick(3); e.edit(); e.oct(1); e.x.hp_turn(0,1,0); ok(e.d()[142]==1,'busier'); e.tap(6); e.x.hp_button(3,1); e.x.hp_turn(0,1,1); e.x.hp_button(3,0); e.run(.1); ok(e.d()[142]==1,'a new riff'); e.x.hp_button(6,1); [e.tap(OCTM) for i in range(3)]; e.x.hp_button(6,0); ok(e.d()[142]==0,'undone')
e=X(0,1); e.pick(3); e.edit(); e.oct(2); e.tap(6); e.x.hp_button(7,1); e.run(.6); e.x.hp_button(7,0); e.run(.3); e.x.hp_turn(1,1,0); ok(e.d()[142]==0,'another song: as written'); e.tap(7); e.run(.1); i=[i for i in range(16) if e.d()[51]>>i&1][0]; e.x.hp_key(i,1); e.x.hp_key(i,0); e.run(3); e.tap(6); e.x.hp_button(3,1); e.x.hp_button(3,0); ok(e.d()[142]==2,'a clip keeps it')
e.pick(0); e.edit(); w=e.st(); e.oct(1); ok(e.d()[31:33]==[37,2],'drums have none')
e=X(0,1); e.tap(10); e.x.hp_move(7,1); e.x.hp_move(7,0); e.run(.3); e.pick(3); e.edit(); t=e.d()[134]; e.oct(1); ok(e.d()[142]==1 and e.d()[134]==t,'with an effect on: the riff all the same'); e.tap(6); e.oct(-1); ok(e.d()[142]==1 and e.d()[134]!=t,'and outside, the effect')
print('failed',F); sys.exit(F>0)
