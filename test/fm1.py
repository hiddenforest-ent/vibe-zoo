# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# saving, the shelf, damaged saves, restarts: what is different on the FM-1
from eng import *
import ctypes as C
F=0
def ok(n,c,x=''):
    global F; F+=not c; print('ok  ' if c else 'FAIL',n,x if x!='' else '')
def flash(e): return bytes(C.string_at(C.addressof((C.c_ubyte*(63*3840)).in_dll(e.x,'fl_m')),63*3840)),list((C.c_int*63).in_dll(e.x,'fl_n'))
def reboot(e,seed=3,edit=None):
    m,n=flash(e); m=bytearray(m); 
    if edit: edit(m,n)
    q=E.__new__(E); E.__init__(q,'e_FM1',seed); C.memmove(C.addressof((C.c_ubyte*(63*3840)).in_dll(q.x,'fl_m')),bytes(m),len(m)); (C.c_int*63).in_dll(q.x,'fl_n')[:]=n
    r=q.x.hp_restore(); return q,r
rms=lambda a:float(np.sqrt((a**2).mean()))
e=E('e_FM1'); x=e.x
e.tap(10); e.run(2.5); [ (e.tap(b),e.run(2.1)) for b in(1,2,3,4)]
ok('five layers',[v&1 for v in e.d()[13:18]]==[1]*5); s=e.st(); w=C.c_int.in_dll(x,'fl_writes').value
e.run(7); ok('autosave after quiet',C.c_int.in_dll(x,'fl_writes').value==w+1); e.run(8); ok('and not again',C.c_int.in_dll(x,'fl_writes').value==w+1)
q,r=reboot(e); ok('power off: the unsaved loop is back',r==1 and q.st()==e.st() and q.d()[0]==0); q.tap(10); ok('and PLAY carries on',rms(q.run(2))>.02)
q,r=reboot(e,edit=lambda m,n:m.__setitem__(slice(100,140),bytes(40))); ok('damaged autosave: starts, no crash',np.isfinite(q.run(1)).all(),r)
# KEEP a take with moves
x.hp_turn(3,-10,0);e.run(1);x.hp_move(6,1);e.run(3);x.hp_move(6,0);e.run(1.5);e.tap(11);ok('keep page',e.d()[3]==3,e.d()[36]);e.tap(11);e.run(.1);ok('take kept',e.d()[51]==1 and e.d()[52]==1 and e.d()[31]==2,e.d()[31])
take=e.run(0); e.tap(7); ok('shelf',e.d()[3]==2); x.hp_key(0,1);x.hp_key(0,0);e.run(2.2);ok('it plays',e.d()[39]&255==0);
bars=[]
for i in range(12): e.run(60/124*4/2); bars.append(e.d()[23])
ok('its knob moves play',len(set(bars))>1,sorted(set(bars))); e.tap(6)
# the loop alone, as clip; fill the shelf
for i in range(15):
    x.hp_turn(0,1,1); e.run(2.1); x.hp_button(7,1); e.run(.7); x.hp_button(7,0); e.run(.1)
ok('shelf full of 16',e.d()[51]==0xFFFF,hex(e.d()[51])); g=e.st(); x.hp_button(7,1); e.run(.7); x.hp_button(7,0); e.run(.1); ok('asks where',e.d()[47]==1 and e.d()[3]==2)
x.hp_key(5,1);x.hp_key(5,0);e.run(.1);ok('replaced',e.d()[31]==13 and e.d()[32]==5 and e.d()[47]==0,e.d()[31:33])
sizes=flash(e)[1]; print('     clip sizes',sizes[1:17],'second halves',[v for v in sizes[50:] if v>0])
q,r=reboot(e); ok('all 16 there after a restart',q.d()[51]==0xFFFF)
def play(q,i,t=4):
    q.d()[3]==2 or q.tap(7); q.x.hp_key(i,1);q.x.hp_key(i,0); return q.run(t)
for i in(0,5,15): a=play(q,i); ok(f'clip {i} plays from stopped',rms(a)>.02 and q.d()[0]==1,round(rms(a),3)); q.x.hp_stop()
# damage every clip in turn, at random
R=random.Random(4); bad=0; gone=0
for t in range(40):
    def ed(m,n):
        for i in range(16):
            for k in range(R.randrange(1,6)): m[(1+i)*3840+R.randrange(max(16,n[1+i]))]=R.randrange(256)
    q,r=reboot(e,edit=ed)
    for i in R.sample(range(16),3):
        a=play(q,i,.5); bad+=not(np.isfinite(a).all() and abs(a).max()<1.31); q.run(1)
    gone+=16-bin(q.d()[51]).count('1')
ok('damaged clips never crash',bad==0,f'{gone} of 640 taken off the shelf')
# busiest possible take: many events and a new loop every bar
e=E('e_FM1',21); x=e.x; e.x.hp_turn(1,8,0); [x.hp_turn(1,1,0) for i in range(7)]; e.tap(10); e.run(2)
for b in range(5):
    for l in range(5): x.hp_button(l,1);x.hp_button(l,0); x.hp_turn(0,1,1)
    for i in range(48): x.hp_turn(3+i%4,(-1)**(i//4),0); e.run(.018); x.hp_key(i%16,1); e.run(.018); x.hp_key(i%16,0)
e.tap(11); p=e.d()[36]; e.tap(11); e.run(.1); n=flash(e)[1]; ok('busiest 4-bar take fits',e.d()[52]==1 and e.d()[31]==2,(p&255,n[1],[v for v in n[50:] if v>0]))
q,r=reboot(e); a=play(q,0,9); ok('and comes back',rms(a)>.02 and q.d()[39]&255==0)
# flash that refuses
C.c_int.in_dll(x,'fl_fail').value=1; x.hp_button(7,1); e.run(.7); x.hp_button(7,0); e.run(.1); ok('a failed save says so',e.d()[31]==33,e.d()[31]); e.run(9); C.c_int.in_dll(x,'fl_fail').value=0
# undo depth
e=E('e_FM1',5); x=e.x; x.hp_turn(1,1,0); e.tap(1); st=[]
for i in range(12): st.append(e.lp()); x.hp_button(1,1); x.hp_turn(0,1,1); x.hp_button(1,0)
k=0
for i in range(11,-1,-1): x.hp_turn(0,-1,0); k+=e.lp()==st[i]
ok('one part turned back 12 times',k==12,k)
# two cores give what one does
a,b=E('e_FM1',8),E('e_FM1',8); C.c_int.in_dll(b.x,'par_on').value=1
o=[]
# (one core lets tails go when it is busy, so: drums, bass and lead)
for q in(a,b): q.tap(10); q.tap(1); q.tap(3); o.append(q.run(6))
ok('second core: same sound',abs(o[0]-o[1]).max()<1e-4,abs(o[0]-o[1]).max())
# long silence, tape at slow and fast, stutter
for bpm in(60,124,180):
    q=E('e_FM1',4); q.x.hp_turn(1,1,0); q.x.hp_button(10,1); q.x.hp_turn(3,1,0); q.x.hp_turn(3,bpm-q.d()[27],0); q.x.hp_button(10,0); q.tap(10); q.run(1); pk=0
    for m in(0,1,2): q.x.hp_move(m,1); a=q.run(60/bpm*4); q.x.hp_move(m,0); q.run(.5); pk=max(pk,abs(a).max())
    ok(f'stutter, roll, tape at {q.d()[27]}',.1<pk<1.31 and q.d()[27]==bpm,round(float(pk),2))
print('failed',F)
