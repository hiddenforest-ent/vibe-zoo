# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# clips and the kept loop from an earlier version sound the same here, to the last bit: OLD=e_FM1v12 (1.0, the usual), e_FM1v14 (1.1) e_FM1v15 (1.2) or e_FM1v20 (1.3, with the mixer down over the drop too)
from eng import *
OLD=os.environ.get('OLD','e_FM1v12')
F=0; NP=3840*61
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
def give(a,lib):
    e=E(lib,5)
    for n,k in(('fl_m',NP),('fl_n',4*61)): t=C.c_ubyte*k; C.memmove(t.in_dll(e.x,n),t.in_dll(a.x,n),k)
    e.x.hp_restore(); return e
def store(e): e.x.hp_button(7,1); e.run(.6); e.x.hp_button(7,0); e.run(.2)
def same(a,what,b=None,sec=9.):
    p=[give(a,l) for l in(OLD,'e_FM1')]
    q=[]
    for e in p:
        if b is None: e.tap(10); q.append(e.run(sec)); continue
        e.tap(7); e.run(.1); [e.x.hp_turn(2,1,0) for i in range((b[0]-e.d()[61])%7)]; e.run(.1); assert e.d()[51]>>b[1]&1,(what,b,e.d()[51]); e.x.hp_key(b[1],1); e.x.hp_key(b[1],0); q.append(e.run(sec))
    d=abs(q[0]-q[1]).max(); ok(d==0 and abs(q[0]).max()>.05,what,b,'biggest difference',float(d),'loud',round(float(abs(q[0]).max()),2))
part=[int(v) for v in sys.argv[1:]] or range(7)
for face in part:
    a=E(OLD,40+face); [a.x.hp_turn(2,1,0) for i in range(face)]; r=random.Random(face)
    for g in range(8): a.x.hp_turn(1,1,0); a.run(.2); store(a)
    for g in range(4):      # riffs made new, a kit and sounds from elsewhere, another animal on one part
        a.x.hp_turn(0,1,1); a.run(.1); l=r.randrange(5); a.x.hp_button(l,1); a.x.hp_turn(r.choice([1,2]),r.choice([1,2]),0); a.x.hp_button(l,0); a.run(.1); store(a)
    a.tap(10); a.run(4.2)
    for m in(1,0,3,5,7): a.x.hp_move(m,1); a.x.hp_move(m,0); a.run(.9); [a.tap(13 if face%3 else 12) for i in range(face%3 or 1)] if m<2 and face else None; a.run(.3); a.x.hp_turn(3+m%4,-3,0); a.x.hp_key(m+3,1); a.run(.1); a.x.hp_key(m+3,0)
    if OLD=='e_FM1v20': a.tap(8); a.x.hp_turn(6,-40,0); a.x.hp_turn(4,-6,0)
    a.x.hp_move(4,1); a.run(.5) if OLD=='e_FM1v20' else None; a.x.hp_move(4,0); a.run(2.3); a.tap(11); a.run(.3); a.tap(11); a.run(1.5); a.tap(10); a.run(.2); a.tap(7); a.run(.1); n=a.d()[51]; a.tap(6); a.run(7,False)
    pos=[i for i in range(16) if n>>i&1]; ok(len(pos)>=13,'saved',len(pos))
    for i in pos: same(a,'clip',(face,i))
    same(a,'the kept loop')
print('failed',F); sys.exit(F>0)
