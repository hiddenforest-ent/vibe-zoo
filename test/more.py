# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# all 48 clips on the seven shelves, your own sounds, very full loops, old and damaged own sounds
from eng import *
exec(open(H+'/fm1.py').read().split("rms=lambda")[0].split('import ctypes as C',1)[1])
rms=lambda a:float(np.sqrt((a**2).mean()))
e=E('e_FM1',11); x=e.x; e.tap(10); e.run(2); want=[]
for i in range(48):
    if i and i%7==0: x.hp_turn(2,1,0); e.run(2.2)
    x.hp_turn(0,1,1); e.run(.5); x.hp_button(7,1); e.run(.7); x.hp_button(7,0); e.run(.1); ok('saved',e.d()[31]==2,i) if e.d()[31]!=2 else 0
ok('48 clips',e.d()[62]==48,e.d()[62]); x.hp_button(7,1); e.run(.7); x.hp_button(7,0); e.run(.1); ok('the 49th asks',e.d()[47]==1)
q,r=reboot(e); ok('48 after a restart',q.d()[62]==48,(q.d()[62],bin(q.d()[63])))
q.tap(7); n=0
for f in range(7):
    m=q.d()[51]
    for i in range(16):
        if m>>i&1:
            if q.d()[3]!=2: q.tap(7)
            while q.d()[61]!=f: q.x.hp_turn(2,1,0); q.run(.05)
            q.x.hp_key(i,1); q.x.hp_key(i,0); a=q.run(2.6); n+=rms(a)>.01 and q.d()[59]==f
            break
    if q.d()[3]!=2: q.tap(7)
    k=(f+1)%7
    while q.d()[61]!=k: q.x.hp_turn(2,1,0); q.run(.05)
ok('one clip of each animal plays',n==7,n)
# own sounds
e=E('e_FM1',12); x=e.x; e.tap(10); e.run(1); e.tap(2); e.run(1); x.hp_button(9,1); e.run(.7); x.hp_button(9,0)
x.hp_turn(2,1,0); e.run(.1); ok('sound page',e.d()[80]==1,e.d()[80]); x.hp_turn(3,20,0); e.run(.1); e.tap(7); e.run(.5); ok('kept as yours',e.d()[109]==1,(e.d()[109],e.d()[31:33]))
e.run(12); q,r=reboot(e); q.run(.2); ok('still there after a restart',q.d()[109]==1)
q,r=reboot(e,edit=lambda m,n:m.__setitem__(slice(49*3840+4,49*3840+20),bytes(range(16)))); q.run(1); ok('damaged own sounds: starts',1,q.d()[109])
# every step of every layer written by hand, at random
e=E('e_FM1',13); x=e.x; e.tap(10); [ (e.tap(b),e.run(.6)) for b in(1,2,3,4)]; R=random.Random(1); x.hp_button(9,1); e.run(.7); x.hp_button(9,0)
for l in range(5):
    e.tap(l); 
    for r in range(3):
        x.hp_button(l,1); x.hp_button(13,1); x.hp_button(13,0); x.hp_button(l,0)
    for bar in range(4):
        for d in range(6 if l==0 else 1):
            if l==0: x.hp_turn(3,1,0)
            for i in range(16):
                x.hp_key(i,1); x.hp_key(i,0)
                for k in(3,4,5,6): x.hp_turn(k,R.randrange(-20,20),0)
        x.hp_button(9,1); x.hp_button(9,0)
e.run(8); w=C.c_int.in_dll(x,'fl_writes').value; n=flash(e)[1]; ok('a loop full of edits is kept',w>0 and n[0]>0,('loop',n[0],'notes',sum(v>0 for v in e.d()[88:104])))
e.tap(6); x.hp_button(7,1); e.run(.7); x.hp_button(7,0); e.run(.2); ok('and as a clip',e.d()[31]==2,flash(e)[1][1]); s=e.st(); e.run(7); q,r=reboot(e); ok('and it comes back',q.st()==e.st())
e.run(3); e.tap(11); e.tap(11); e.run(.3); ok('live bars of it too',1,(e.d()[31],e.d()[36],flash(e)[1][:3],flash(e)[1][50:54]))
print('failed',F)
