# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# What came with version 1.1: ROLL as a snare roll, little hands mode, songs that start with fewer parts
from eng import *
F=0; NP=3840*61
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
STUT,ROLL,TAPE,BUILD,DROP=range(5); ARP,OCTM,OCTP=8,12,13
def rms(a): return float(np.sqrt((a**2).mean()))
class X(E):
    def __init__(s,face=0,groove=1,lib='e_FM1',seed=9,play=True,little=False):
        super().__init__(lib,seed,little=little); [s.x.hp_turn(2,1,0) for i in range(face)]; [s.x.hp_turn(1,1,0) for i in range(groove)]
        if hasattr(s.x,'t_fx'): s.x.t_fx.restype=C.c_float
        if play: s.tap(10)
    def fx(s,m): s.x.hp_move(m,1); s.run(.03); s.x.hp_move(m,0)
    def bar(s):
        while s.d()[1]&15!=15: s.run(.003)
        while s.d()[1]&15==15: s.run(.003)
    def on(s,m): return s.d()[42]>>m&1
    def parts(s): return ''.join(str(s.d()[13+i]&3) for i in range(5))
    def quiet(s):
        for l in range(4,-1,-1):
            for k in range(3):
                if not s.d()[13+l]&2: s.tap(l); s.run(.05)
    def bpm(s,b):
        if b!=s.d()[27]: s.x.hp_button(10,1); s.x.hp_turn(3,b-s.d()[27],0); s.x.hp_button(10,0)
def copy(a,lib='e_FM1',little=False):
    e=X(lib=lib,groove=0,play=False,little=little)
    for n,k in(('fl_m',3840*63),('fl_n',4*63)): t=C.c_ubyte*k; C.memmove(t.in_dll(e.x,n),t.in_dll(a.x,n),k)
    e.r=e.x.hp_restore(); return e
def shelf(e,f): e.tap(7); e.run(.1); [e.x.hp_turn(2,1,0) for i in range((f-e.d()[61])%7)]; e.run(.1); return [i for i in range(16) if e.d()[51]>>i&1]
print('--- ROLL: where its hits are')
for face in(0,3,5,6):
    for bpm in(90,124,180):
        for t,n in((-1,4),(0,8),(1,16),(2,32)):
            e=X(face,1); e.bpm(bpm); e.quiet(); e.x.hp_turn(6,-127,0); e.x.hp_turn(5,-64,0); e.run(4); e.fx(ROLL); [e.tap(OCTP if t>0 else OCTM) for i in range(abs(t))]; e.bar(); e.bar()
            e.x.t_hits.restype=C.c_int; a=e.x.t_hits(); s=e.run(240/bpm*4); k=(e.x.t_hits()-a)/4; ok(abs(k-n)<.3 and np.isfinite(s).all() and abs(s).max()<1.31 and rms(s)>.004,(face,bpm),'at',t,'hits in a bar',k)
e=X(3,1); e.bpm(124); e.quiet(); e.run(3); e.fx(ROLL); e.tap(OCTP); e.tap(OCTP); e.bar(); at=[]; n=e.x.t_hits(); st=44100*15/124; z=0
while len(at)<33: 
    e.run(128/44100); z+=128; k=e.x.t_hits()
    if k!=n: at.append(z); n=k
g=np.diff(at)/st; ok(abs(g-.5).max()<.09,'1/32 notes evenly apart, in steps:',round(float(g.min()),3),'to',round(float(g.max()),3))
print('--- ROLL: settings and other effects')
e=X(0,1); e.run(1); T=lambda q,m:e.x.t_fx(q,m)
ok(T(2,ROLL)==0 and T(3,ROLL)==75,'starts at 1/8 notes, 75 %'); e.fx(ROLL); e.run(.3); ok(e.on(ROLL),'on'); [e.tap(OCTM) for i in range(3)]; ok(T(2,ROLL)==-1,'OCT- slowest 1/4'); [e.tap(OCTP) for i in range(6)]; ok(T(2,ROLL)==2,'OCT+ fastest 1/32')
e.fx(STUT); e.run(.3); ok(e.on(STUT) and e.on(ROLL),'STUTTER goes on beside it'); e.fx(ROLL); e.run(.3); ok(e.on(STUT) and not e.on(ROLL),'off by itself'); e.tap(6); e.run(.1); e.tap(6); e.run(.2); ok(T(2,ROLL)==0 and T(3,ROLL)==75,'HOME twice: 1/8 notes, 75 %')
e.fx(ROLL); e.run(.3); e.fx(BUILD); e.run(3); e.fx(DROP); e.run(3); ok(not e.on(ROLL) and not e.d()[38]>>16,'DROP clears it')
lev=[]; bad=[]
for f in range(7):
    for g in(1,4,7):
        a,b=X(f,g),X(f,g); [h.run(2) for h in(a,b)]; [h.bar() for h in(a,b)]; a.x.hp_move(ROLL,1); a.x.hp_turn(3,-13,0); a.run(.03); a.x.hp_move(ROLL,0); b.run(.03); p,q=a.run(4),b.run(4)
        c=X(f,g); c.quiet(); c.run(4); c.bar(); c.fx(ROLL); s=c.run(4); d=X(f,g); d.run(2); d.bar(); d.fx(ROLL); full=d.run(4); lev.append(20*np.log10(rms(s)/rms(q))); w=lambda o:20*np.log10(np.sqrt((o[:,:o.shape[1]//8820*8820].reshape(2,-1,8820)**2).mean((0,2)))+1e-4); r=float((w(p)-w(q)).mean()); z=float((w(p)-w(q)).min())      # softest roll: nothing may be missing (it does cut the ring of the loop's own snare short, which is one drum with it)
        if not -1<r<1.3 or z<-6 or abs(full).max()>1.31: bad.append((f,g,round(r,2),round(z,1)))
ok(not bad,'everything else plays on, nothing too loud',bad); print('     the roll alone against its whole loop, dB:',' '.join('%.1f'%v for v in lev)); ok(max(lev)-min(lev)<14,'about as loud everywhere')
print('--- ROLL in clips')
for f in range(7):
    e=X(f,1); x=e.x; e.bar(); e.bar(); e.run(.1); e.fx(ROLL); e.run(.5); e.tap(OCTP); e.bar(); e.run(1.); e.fx(ROLL); e.bar(); e.run(.05); e.tap(11); e.run(.3); e.tap(11); e.run(1.5)
    e.tap(10); e.run(9,False); h=copy(e); us=shelf(h,f); n=h.x.t_hits()
    if us: h.x.hp_key(us[0],1); h.x.hp_key(us[0],0)
    seen=set()
    for i in range(900):
        h.run(.01)
        if h.on(ROLL): seen.add((int(h.x.t_fx(0,ROLL)),int(h.x.t_fx(1,ROLL)),h.x.t_kept()))
    ok(us and seen=={(0,75,0),(1,75,0)} and h.x.t_hits()>n+20,f,'kept, saved and played back as a snare roll',sorted(seen),h.x.t_hits()-n)
if os.path.exists(H+'/e_FM1v12.so'):
    a=X(2,1,'e_FM1v12'); a.bar(); a.bar(); a.run(.1); a.fx(ROLL); a.bar(); a.run(1.5); a.fx(ROLL); a.bar(); a.tap(11); a.run(.3); a.tap(11); a.run(1.5); a.tap(10); a.run(9,False)
    h=copy(a); ok(h.r==1 and not h.d()[136],'saves from 1.0 open'); us=shelf(h,2); h.x.hp_key(us[0],1); h.x.hp_key(us[0],0); k=n=0
    for i in range(600): h.run(.01); k+=h.on(ROLL) and h.x.t_kept(); n+=h.on(ROLL)
    ok(n>30 and k==n,'a clip from 1.0 keeps the old ROLL',k,n); h.tap(7); h.run(.1)
    while h.on(ROLL): h.run(.01)
    h.tap(6); h.run(.3); h.fx(ROLL); h.run(.1); ok(h.on(ROLL) and not h.x.t_kept(),'pressed by hand over it: the new one'); h.run(6)
print('--- little hands')
e=X(0,1); x=e.x; e.run(1); e.fx(STUT); e.fx(ROLL); e.run(.4); x.hp_button(ARP,1); e.run(1.8); ok(not e.d()[136] and e.d()[31]==40 and e.d()[32]==2 and 80<e.d()[33]<100,'not before two seconds, and it says how far',e.d()[31:34]); e.run(.4); ok(e.d()[136]==1 and not e.d()[42] and e.d()[31:33]==[40,1],'on, and the effects that ran are gone'); e.run(3); ok(e.d()[136]==1,'held longer: still on'); x.hp_button(ARP,0)
for l in range(5):
    e.tap(l)
    if not e.d()[13+l]&1 or e.d()[13+l]&2 or e.d()[2]!=l: e.tap(l)
    for m in range(11):
        x.hp_move(m,1); e.run(.12); a=e.d()[6]; x.hp_move(m,0); e.run(.12); g=a and not e.d()[42] and (l==0 or not e.d()[6]); g or ok(0,'part',l,'black key',m,'plays',a)      # (on the drums the loop lights the keys too)
[x.hp_move(m,v) for m in(BUILD,DROP) for v in(1,0)]; e.run(1); ok(not e.d()[42] and not e.d()[38]>>16,'every black key plays on every part; no effect, BUILD UP or DROP starts')
m0=e.d()[44]; e.tap(0); x.hp_move(1,1); x.hp_key(3,1); e.run(1.2); x.hp_move(1,0); x.hp_key(3,0); ok(e.d()[44]==m0,'a long hold turns no drum off')
e.tap(4); e.tap(4); r=random.Random(3); dn=set()
for i in range(600):
    m=r.randrange(27); v=m not in dn; (dn.add if v else dn.discard)(m); x.hp_key(m,v) if m<16 else x.hp_move(m-16,v); o=e.run(.02); assert np.isfinite(o).all() and abs(o).max()<1.31
[x.hp_key(m,0) if m<16 else x.hp_move(m-16,0) for m in dn]; e.run(.5); ok(not e.d()[6] and not e.d()[42] and e.d()[136]==1,'600 grabs at both rows: nothing hangs')
x.hp_button(ARP,1); e.run(1); x.hp_button(5,1); e.run(1.5); x.hp_button(5,0); x.hp_button(ARP,0); ok(e.d()[136]==1,'a whole hand on the buttons does not switch it')
e.tap(6); e.run(9,False); h=copy(e); ok(h.r==1 and h.d()[136]==1,'still on after switching off and on')
if os.path.exists(H+'/e_FM1v12.so'): ok(copy(e,'e_FM1v12').r==1,'version 1.0 can read what this one saved')
x.hp_move(2,1); x.hp_button(ARP,1); e.run(2.2); x.hp_button(ARP,0); x.hp_move(2,0); e.run(.1); ok(not e.d()[136] and not e.d()[6],'off again; a key held across it is let go'); e.fx(STUT); e.run(.3); ok(e.on(STUT),'the effects are back'); e.fx(STUT); e.tap(ARP); ok(e.d()[31:33]==[43,1],'a tap is for the mixer')
e=X(0,1,little=True); e.run(1); ok(e.d()[136]==1,'on from the first start'); e.x.hp_move(0,1); e.run(.1); ok(not e.d()[42] and e.d()[6],'so a black key plays a note'); e.x.hp_move(0,0); e.run(8,False); h=copy(e,little=True); ok(h.r==1 and h.d()[136]==1,'and at the next')
h.x.hp_button(ARP,1); h.run(2.2); h.x.hp_button(ARP,0); ok(h.d()[136]==0 and h.d()[31:33]==[40,0],'switched off'); h.run(8,False); h=copy(h,little=True); ok(h.r==1 and h.d()[136]==0,'and that is kept over a power off'); h.tap(6); h.tap(6); h.x.hp_turn(2,1,0); h.x.hp_turn(1,2,0); h.run(8,False); h=copy(h,little=True); ok(h.d()[136]==0,'also after another animal and song')
if os.path.exists(H+'/e_FM1v12.so'):
    a=X(1,2,'e_FM1v12'); a.bar(); a.bar(); a.run(.1)
    for m in(STUT,ROLL,TAPE,5,7,9): a.fx(m); a.run(.5); a.fx(m); a.run(.12)
    a.bar(); a.run(.1); a.tap(11); a.run(.3); a.tap(11); a.run(1.5); a.tap(10); a.run(9,False); o=[]
    for l in(True,False):
        h=copy(a,little=l); on=h.d()[136]; us=shelf(h,1); h.x.hp_key(us[0],1); h.x.hp_key(us[0],0); seen=set(); w=[]
        for i in range(900): w.append(h.run(.01)); seen|={m for m in range(11) if h.on(m)}
        o.append(np.concatenate(w,1)); ok(on==l and len(seen)>=2,'a clip from 1.0 plays its effects, little hands mode',on,sorted(seen))
    ok((o[0]==o[1]).all(),'the same sound to the last bit with it on and off; and a save from 1.0 opens with it on')
print('--- songs that start with fewer parts')
bad=[]; t=[]
for f in range(7):
    t.append([])
    for g in range(1,9):
        s=X(f,g,play=False); o=E('e_orig',9); [o.x.hp_turn(2,1,0) for i in range(f)]; [o.x.hp_turn(1,1,0) for i in range(g)]; p=s.parts(); t[f].append(''.join(n for n,c in zip('dbCLY',p) if c=='1')[2:] or '-')
        if p[:2]!='11' or set(p[2:])-{'1','3'} or s.lp()!=o.lp() or s.parts()!=''.join(str(o.d()[13+i]&3) for i in range(5)): bad.append((f,g,p))
ok(not bad,'all 56: drums and bass on, the rest there; every note, drum, sound and part is the browser version\'s',bad); print('     on besides drums and bass (C chords, L lead, Y candy):',*(' '.join(q)+' |' for q in t))
e=X(3,2); e.run(1); mel=lambda l:e.st()[4+2048+(l-1)*1280:4+2048+l*1280]; o=[mel(l) for l in(2,3,4)]; e.x.hp_turn(0,1,1); ok(e.d()[31]==10,'ALGORITHM says new riffs, not a part added',e.d()[31:34]); e.run(4); ok(all(mel(l)!=o[l-2] for l in(2,3,4)) and e.parts()=='11333','new riffs for the parts that are off too, which stay off')
e.tap(2); ok(e.parts()=='11133' and e.d()[2]==2 and e.d()[31:34]==[35,2,1],'one tap brings a part in, and says so',e.d()[31:34]); e.tap(2); ok(e.parts()=='11333','and out'); e.tap(2); e.tap(1); ok(e.parts()=='11133' and e.d()[2]==1,'a part that is on is only picked by the first tap'); e.tap(3); e.x.hp_turn(1,1,0); e.run(4); ok(e.parts()=='11333','the next song starts lean again')
e=X(3,2); n=0
for i in range(200): e.run(.04); n+=e.d()[4]>>2&1
ok(10<n<40,'the button of a part that is off winks',n/200)
e=X(0,1); e.fx(10); e.run(.6); ok(rms(e.run(3))>.05,'PIANO SOLO plays though the lead is off')
print('failed',F); sys.exit(F>0)
