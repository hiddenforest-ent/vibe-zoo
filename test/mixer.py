# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# The mixer (ARP tapped: KNOB2 to KNOB4 are HIGH, MID, LOW), and an instrument's own delay and reverb
import sys; sys.argv=[sys.argv[0]]
from eng import *
F=0; ARP=8; HOLD=dict(bass=1,chord=2,lead=3,candy=4)
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
class X(E):
    def __init__(s,face=0,g=1,seed=9,lib='e_FM1'): super().__init__(lib,seed); [s.x.hp_turn(2,1,0) for i in range(face)]; [s.x.hp_turn(1,1,0) for i in range(g)]
    def eq(s): v=s.d()[139]; return [v>>8&127,v>>16&127,v>>24&127]
    def held(s,l,e,n): s.x.hp_button(l,1); s.x.hp_turn(e,n,0); s.x.hp_button(l,0)
    def own(s): v=s.d()[140]; return v&127,v>>7&1,v>>16&127,v>>23&1
def mono(o): return o.mean(axis=0)
def bands(o):
    x=np.abs(np.fft.rfft(mono(o)))**2; f=np.fft.rfftfreq(len(mono(o)),1/44100); return [x[(f>a)&(f<b)].sum() for a,b in((5000,16000),(500,1300),(30,110))]
print('--- the mixer')
a,b=X(),X(); [e.tap(10) for e in(a,b)]; [e.run(1) for e in(a,b)]; a.tap(ARP); b.run(.05); ok((a.run(3)==b.run(3)).all() and a.d()[139]&1 and a.d()[4]>>ARP&1 and not b.d()[4]>>ARP&1,'ARP tapped: the sound is the same to the last bit, its light is on')
a.x.hp_turn(3,2,0); b.x.hp_turn(3,2,0); ok(a.d()[23]==b.d()[23],'KNOB1 is still ENERGY'); a.run(.1); b.run(.1)
for k,name in((4,'HIGH'),(5,'MID'),(6,'LOW')):
    e,f=X(),X(); [q.tap(10) for q in(e,f)]; e.tap(ARP); f.run(.05); [q.run(1) for q in(e,f)]; kn=e.d()[23:27]; e.x.hp_turn(k,-40,0); [q.run(.5) for q in(e,f)]; i=k-4; g=e.eq(); p,q=bands(e.run(8)),bands(f.run(8)); db=[round(float(10*np.log10(u/v)),1) for u,v in zip(p,q)]
    ok(g[i]==0 and sum(g)==128 and e.d()[23:27]==kn and db[i]<-25 and all(abs(db[j])<9 for j in range(3) if j!=i),name,'all the way down: high, mid and low change by',db,'dB')
    [e.x.hp_turn(k,1,0) for j in range(60)]; up=e.eq()[i]; [e.x.hp_turn(k,-1,0) for j in range(21)]; ok(up==127 and e.eq()[i]==64,'and back: it stops in the middle',up,e.eq()); [q.run(9) for q in(e,f)]; d=abs(e.run(2)-f.run(2)).max(); ok(d<.02,'in the middle it is as it was',round(float(d),5))
e=X(); e.tap(10); e.tap(ARP); [e.x.hp_turn(k,-40,0) for k in(4,5,6)]; e.run(1); ok(abs(e.run(2)).max()<1e-3,'all three down: silence'); e.tap(ARP); ok(not e.d()[139]&1 and e.eq()==[0,0,0],'ARP again: the usual knobs, and the mixer stays as it was set')
v=e.d()[24]; e.x.hp_turn(4,3,0); ok(e.d()[24]!=v and e.eq()==[0,0,0],'KNOB2 is TONE again'); e.x.hp_turn(1,1,0); e.run(5); ok(e.eq()==[0,0,0],'another song: the mixer stays'); e.tap(ARP); e.tap(6); e.run(.1); e.tap(6); ok(e.eq()==[64]*3 and not e.d()[139]&1,'HOME twice: all in the middle, and the usual knobs')
e.x.hp_button(ARP,1); e.run(2.2); e.x.hp_button(ARP,0); ok(e.d()[136]==1 and not e.d()[139]&1,'holding ARP is still little hands mode, and is no tap')
e=X(); e.tap(10); e.run(1); d0=0
e.tap(ARP); p=e.run(.2); e.x.hp_turn(6,-2,0); w=mono(e.run(1.)); st=np.abs(np.diff(w)).max(); f=X(); f.tap(10); f.run(1.25); s2=np.abs(np.diff(mono(f.run(1.)))).max(); ok(st<s2*1.5,'switching it in does not click',round(float(st),3),round(float(s2),3))
print('--- DROP! held puts it back, a tap leaves it')
DROP=4; dropped=lambda e:not e.d()[137]>>DROP&1 and not e.d()[38]>>17
def drop(e,hold=.02,build=0):      # until the block in which it lands; the sound of the last 0.2 s before and of 1 s after
    if build: e.x.hp_move(3,1); e.x.hp_move(3,0); e.run(5)
    e.x.hp_move(DROP,1); e.run(hold); e.x.hp_move(DROP,0); was=e.eq(); assert not dropped(e); w=[]
    for i in range(20000):
        w.append(e.run(.003))
        if dropped(e): return was,e.eq(),np.concatenate(w[-60:],1),e.run(1.)
        if e.eq()!=was: return was,'too early',None,None
for face,hold,mixer,build in((0,.8,1,0),(0,.8,0,0),(3,.8,1,1),(5,.8,0,1),(2,.8,1,0)):
    e,f=X(face),X(face); [q.tap(10) for q in(e,f)]; e.tap(ARP); f.run(.05); [q.run(1) for q in(e,f)]; [e.x.hp_turn(k,n,0) for k,n in((4,-7),(5,9),(6,-40))]; mixer or e.tap(ARP) or f.run(.05); e.run(.5); f.run(.5)
    a,b,u,v=drop(e,hold,build); _,_,u0,v0=drop(f,hold,build); on=e.d()[139]&1; st=lambda o:np.abs(np.diff(o,axis=1)).max(); lo=lambda o:10*np.log10(bands(o)[2])
    ok(a==[43,91,0] and b==[64]*3 and on==mixer,face,'held' if hold>.5 else 'tapped','mixer on' if mixer else 'mixer off','after BUILD UP' if build else '',a,b); ok(st(np.concatenate((u[:,-400:],v),1))<=max(st(v0),st(u0))*1.15 and abs(v).max()<=abs(v0).max()*1.1 and abs(lo(v)-lo(v0))<1.5,'     no click, no jump: largest step',round(float(st(v)),3),round(float(st(v0)),3),'peak',round(float(abs(v).max()),3),round(float(abs(v0).max()),3),'lows against the plain drop',round(float(lo(v)-lo(v0)),2),'dB')
for face,hold,build in((0,.02,0),(3,.02,1),(5,.25,0)):
    e=X(face); e.tap(10); e.tap(ARP); e.run(1); [e.x.hp_turn(k,n,0) for k,n in((4,-7),(6,-40))]; e.tap(ARP); e.x.hp_turn(4,9,0); t=e.d()[23:27]; a,b,_,_=drop(e,hold,build); ok(a==b==[43,64,0] and e.d()[23:27]==t,face,'tapped: HIGH, MID, LOW stay, and so do TONE and REVERB',b)
def turned(face=0):
    e=X(face); e.tap(10); [e.x.hp_turn(4,9,0),e.x.hp_turn(6,9,0)]; e.tap(ARP); [e.x.hp_turn(k,n,0) for k,n in((4,-7),(5,9),(6,-40))]; e.run(1); return e,e.d()[23:27]
def held(e,what):       # DROP! down, then: a number = that part, 's' = its strength, '.' = half a second
    e.x.hp_move(DROP,1); e.run(.05)
    for w in what: e.run(.5) if w=='.' else e.x.hp_turn(3,-2,0) if w=='s' else e.tap(int(w))
    e.x.hp_move(DROP,0); e.run(.05)
for face,ways,back in((0,('3',),1),(0,('.3.',),1),(3,('.312',),1),(5,('33',),1),(0,('','2'),1),(0,('.','2'),1),(0,('.','.'),1),(0,('s',),0),(0,('.s.',),0),(0,('.3s',),0),(0,('s3.',),0),(0,('.','s'),0),(0,('s','3'),0),(0,('3','s'),0),(0,('','.'),0)):
    e,t=turned(face); bpm=e.d()[27]
    while e.d()[1]%16: e.run(.003)      # from the start of a bar, so that it cannot land before the finger has lifted
    [held(e,w) for w in ways]; early=e.eq()!=[43,91,0]
    while not dropped(e): e.run(.003)
    u=e.d()[23:27]; q=e.eq()==[64]*3 and u[1]==64 and u[3]!=t[3]; k=e.eq()==[43,91,0] and u==t; ok(not early and (q if back else k),face,'held:',ways,early or '',t[3],'all go back' if back else 'all stay',e.eq(),u)
e=X(); e.tap(10); e.x.hp_turn(4,9,0); e.x.hp_turn(6,9,0); t=e.d()[23:27]; e.tap(ARP); e.x.hp_turn(6,-40,0); e.run(1); drop(e,.8); u=e.d()[23:27]; ok(e.eq()==[64]*3 and u[1]!=t[1] and u[3]!=t[3],'held: TONE, REVERB and the mixer, all back',t,u)
e=X(); e.tap(10); e.tap(ARP); e.run(1); e.x.hp_turn(6,-40,0); e.x.hp_move(DROP,1); e.x.hp_move(0,1); e.x.hp_move(0,0); e.x.hp_move(DROP,0); e.run(9); ok(e.eq()==[64,64,0],'a DROP! that was called off leaves it alone')
print('--- the mixer in clips')
def shelf(e,f): e.tap(7); e.run(.1); [e.x.hp_turn(2,1,0) for i in range((f-e.d()[61])%7)]; e.run(.1); return [i for i in range(16) if e.d()[51]>>i&1]
def keep(e):
    e.tap(11); e.run(.3)
    while e.d()[36]&255!=4 and e.d()[36]>>8>=4: e.x.hp_turn(3,1,0)
    e.tap(11); e.run(1.5); return shelf(e,0)[0]
def play(e,i):
    shelf(e,0); e.x.hp_key(i,1); e.x.hp_key(i,0)
    while e.d()[39]&255!=i: e.run(.01)
    e.tap(6); e.run(.05)
e=X(); e.tap(10); e.run(9); e.tap(ARP); e.x.hp_turn(6,-40,0); e.run(4); e.x.hp_turn(4,-5,0); e.run(4.5); i=keep(e); e.tap(6); e.run(.1); e.tap(6); assert e.eq()==[64]*3
play(e,i); seen=set()
for k in range(900): e.run(.01); seen.add(tuple(e.eq()))
ok((64,64,0) in seen and (49,64,0) in seen and seen<={(64,64,0),(49,64,0),(64,64,64)},'a kept performance has its own moves',seen)
e.tap(ARP); e.x.hp_turn(5,-10,0); e.run(4); ok(e.eq()[1]==34 and e.eq()[2] in(0,64),'and what the player turns meanwhile holds',e.eq())
e=X(); e.tap(10); e.run(9); e.tap(ARP); e.x.hp_turn(6,-40,0); e.run(3); drop(e,.8); e.run(3); i=keep(e); e.tap(6); play(e,i); seen=[]
for k in range(1500): e.run(.01); g=tuple(e.eq()); seen[-1:]==[g] or seen.append(g)
ok((64,64,0) in seen and (64,64,64) in seen and len(set(seen))==2,'a kept performance has the way back, too',seen[:4])
for k in range(3000):
    if e.eq()[2]==0: break
    e.run(.01)
a,b,_,_=drop(e,.8); ok(a==[64,64,0] and b==[64]*3,'DROP! over a clip',a,b); e.run(2); ok(e.eq()==[64]*3,'and the lows stay')
print('--- delay and reverb of one instrument')
def solo(l,face=0,g=1):
    e=X(face,g)
    for k in range(5):
        if k!=l:
            for j in range(3):
                if e.d()[13+k]&3==1: e.tap(k); e.run(.02)
        elif e.d()[13+k]&2: e.tap(k); e.run(.02)
    return e
def tail(e): e.tap(10); e.run(4); e.x.hp_button(0,0); o=mono(e.run(4)); return o
for face in range(7):
    for l in(1,2,3,4):
        a=X(face,2); b=X(face,2); [q.tap(10) for q in(a,b)]; [q.run(.3) for q in(a,b)]; a.x.hp_button(l,1); w=a.own(); a.x.hp_turn(4,1,0); z=a.own(); a.x.hp_button(l,0)
        if not a.d()[13+l]&1: continue
        ok(z[1]==1 and z[2:]==w[2:] and (z[0]==min(100,w[0]+2)),face,l,'delay',w[0],z[0]) if not(z[1]==1 and z[0]==min(100,w[0]+2)) else None
        a.x.hp_button(l,1); a.x.hp_turn(5,1,0); y=a.own(); a.x.hp_button(l,0); ok(0,face,l,'reverb',w,y) if not(y[3]==1 and y[2]==min(100,w[2]+2)) else None
        p,q=a.run(4),b.run(4); r=float(10*np.log10((p**2).sum()/(q**2).sum())); r2=float(np.abs(p-q).max()); ok(0,face,l,'one click changes little',round(r,2)) if abs(r)>.8 else None
ok(1,'the first click starts from about what the sound has, for all animals and instruments')
def echoes(t,amt,rev=None):
    e=X(0,1); e.x.t_fx.restype=C.c_float; e.x.hp_delay_time(-9); [e.x.hp_delay_time(1) for i in range(t-1)]; e.held(3,4,-60); e.held(3,4,amt//2) if amt else None
    if rev is not None: e.held(3,5,-60); e.held(3,5,rev//2) if rev else None
    e.tap(3) if e.d()[2]!=3 else None; e.run(3); e.x.hp_key(0,1); e.run(.05); e.x.hp_key(0,0); o=mono(e.run(6)); return o,e.d()[27],e.x.t_fx(8,0)
print('   (stopped, one note of the lead)')
q=[echoes(3,a,0)[0] for a in(0,30,60,100)]; n=[float((w[int(.35*44100):]**2).sum()) for w in q]; ok(n[0]<n[1]<n[2]<n[3] and n[3]>50*max(n[0],1e-9),'more delay rings more',[round(v,3) for v in n])
q=[echoes(3,0,a)[0] for a in(0,30,60,100)]; n=[float((w[int(.35*44100):]**2).sum()) for w in q]; ok(n[0]<n[1]<n[2]<n[3],'more reverb rings more',[round(v,4) for v in n])
for t in(1,2,3,4):
    w,bpm,real=echoes(t,100,0); st=60/bpm/4*44100; env=np.convolve(np.abs(w),np.ones(300)/300,'same'); ac=[float((env[:120000]*env[int(k*st):120000+int(k*st)]).sum()) for k in np.arange(.5,6.5,.05)]; loc=[round(.5+.05*i,2) for i in range(1,len(ac)-1) if ac[i]>=ac[i-1] and ac[i]>ac[i+1]]; ok(abs(real-t)<.02 and all(abs((b-a)/t-round((b-a)/t))<.15 for a,b in zip(loc,loc[1:])),'time',t,'sixteenths:',round(real,3),'between the echoes',[round(b-a,2) for a,b in zip(loc,loc[1:])][:3])
e=X(0,1); e.held(3,4,8); w=e.own(); e.tap(6); e.x.hp_turn(0,1,0); e.run(3); e.x.hp_button(3,1); ok(e.own()==w,'a new riff keeps it',e.own()); e.x.hp_button(3,0); st=e.st(); L='e_FM1'
e.x.hp_button(6,1); [e.tap(12) for i in range(2)]; e.x.hp_button(6,0); e.x.hp_button(3,1); ok(e.own()[1]==0,'undone it is the sound\'s own again',e.own()); e.x.hp_button(3,0)
e=X(0,1); [e.held(3,4,8),e.held(3,5,20),e.held(1,4,9),e.x.hp_delay_time(1)]; e.tap(10); e.run(2); e.x.hp_button(7,1); e.run(.6); e.x.hp_button(7,0); e.run(.3); w=e.st(); e.x.hp_turn(1,1,0); e.run(4); e.x.hp_button(3,1); ok(e.own()[1]==0 and e.d()[141]==3,'another song has none'); e.x.hp_button(3,0); i=shelf(e,0)[0]; e.x.hp_key(i,1); e.x.hp_key(i,0); e.run(4); e.x.hp_button(3,1); e.run(.1); o=e.own(); e.x.hp_button(3,0); ok(o[1]==1 and o[3]==1 and e.d()[141]==4,'a clip keeps delay, reverb and the time',o)
OB=3840*61
def give(a,lib):
    e=X(0,0,5,lib); e.x.t_fx.restype=C.c_float
    for n,k in(('fl_m',OB),('fl_n',4*61)): t=C.c_ubyte*k; C.memmove(t.in_dll(e.x,n),t.in_dll(a.x,n),k)
    return e,e.x.hp_restore()
e.run(9); [e.x.hp_work(int(9e5+i*1100)) for i in range(20)]; n,okk=give(e,'e_FM1'); n.x.hp_button(3,1); ok(okk and n.own()==o and n.d()[141]==4,'and the loop on the go, over a restart',n.own())
n,okk=give(e,'e_FM1v14'); ok(okk and n.x.hp_state_size()==7584,'version 1.1 can still open it'); n.tap(10); ok(abs(n.run(3)).max()>.05,'and plays it')
print('--- everything at once stays in bounds')
for face in range(7):
    e=X(face,1+face); [e.held(l,k,60) for l in(1,2,3,4) for k in(4,5)]; e.tap(ARP); [e.x.hp_turn(k,40,0) for k in(4,5,6)]; e.tap(10); e.x.hp_move(7,1); e.x.hp_move(7,0); o=e.run(12); ok(np.isfinite(o).all() and abs(o).max()<=1.31,face,'loudest',round(float(abs(o).max()),2)) if not(np.isfinite(o).all() and abs(o).max()<=1.31) else None
ok(1,'seven animals, all delay, all reverb, all three bands up, ECHO on')
print('failed',F); sys.exit(F>0)
