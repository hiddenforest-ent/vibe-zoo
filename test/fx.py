# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# The effect keys' settings: OCT- and OCT+ set the timing, a knob turned while the key is held sets the strength.
# With the settings left alone every effect sounds as it did (compared with e_FM1v12.so, the code of version 1.0, if it is there)
from eng import *
F=0
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
STUT,ROLL,TAPE,BUILD,DROP,LOW,HIGH,ECHO,FILL,NOK,SIG=range(11); OCTM,OCTP=12,13
NAME='STUTTER ROLL TAPE BUILD DROP LOW HIGH ECHO FILL NOKICK OWN'.split()
class X(E):
    def __init__(s,face=0,bpm=0,lib='e_FM1',groove=1):
        super().__init__(lib)
        for i in range(face): s.x.hp_turn(2,1,0)
        for i in range(groove): s.x.hp_turn(1,1,0)
        if hasattr(s.x,'t_fx'): s.x.t_fx.restype=C.c_float
        s.tap(10)
        if bpm and bpm!=s.d()[27]: s.x.hp_button(10,1); s.x.hp_turn(3,bpm-s.d()[27],0); s.x.hp_button(10,0)
        s.run(2.3)
    def fx(s,m): s.x.hp_move(m,1); s.x.hp_move(m,0)
    def oct(s,n):      # n steps shorter: OCT- is shorter, OCT+ longer (ROLL: OCT+ is faster)
        for i in range(abs(n)): s.x.hp_button(OCTM if n>0 else OCTP,1); s.x.hp_button(OCTM if n>0 else OCTP,0)
    def strength(s,m,n): s.x.hp_move(m,1); s.x.hp_turn(4,n,0); s.x.hp_move(m,0)
    def t(s,q,m=0): return s.x.t_fx(q,m)
    def bar(s):      # to the start of the next bar
        while s.d()[1]&15!=15: s.run(.003)
        while s.d()[1]&15==15: s.run(.003)
old=os.path.exists(H+'/e_FM1v12.so')
print('--- as in version 1.0 with the settings left alone: a loop kept by it, both engines')
for face in range(7):
    if not old: break
    k=E('e_FM1v12'); [k.x.hp_turn(2,1,0) for i in range(face)]; k.x.hp_turn(1,1,0); k.run(9,False)
    for m in range(11):
        if m==ROLL: continue        # another effect since 1.1: roll.py
        o=[]
        for lib in('e_FM1','e_FM1v12'):
            e=E(lib)
            for n,z in(('fl_m',3840*63),('fl_n',4*63)): t=C.c_ubyte*z; C.memmove(t.in_dll(e.x,n),t.in_dll(k.x,n),z)
            assert e.x.hp_restore()==1; e.tap(10); q=[e.run(2.3)]; e.x.hp_move(m,1); e.x.hp_move(m,0); q.append(e.run(3))
            if m==BUILD: e.x.hp_move(DROP,1); e.x.hp_move(DROP,0); q.append(e.run(3))
            elif m!=DROP: e.x.hp_move(m,1); e.x.hp_move(m,0); q.append(e.run(1))
            o.append(np.concatenate(q,1))
        d=abs(o[0]-o[1]).max(); ok(d==0 and abs(o[0]).max()>.05,face,NAME[m],'biggest difference',float(d))
print('--- timing')
for bpm in(100,124,180):
    st=44100*15/bpm
    for m,lo,hi in((STUT,-1,3),):
        for v in range(lo,hi+1):
            e=X(0,bpm); e.fx(m); e.oct(v); assert e.t(2,m)==v,(bpm,m,v,e.t(2,m)); e.run(60/bpm*4.6); T=st*2*2.**-v; o=e.run(T*4/44100+.1)[0]; n=int(round(T))
            k=len(o)-n; c=max(np.corrcoef(o[:k],o[n+j:n+j+k][:k])[0,1] if j<=0 else 0 for j in(-1,0)); ok(c>.93 and abs(e.t(7)-T)<2,NAME[m],bpm,v,'repeats every',round(T/st/4,4),'beat, alike',round(float(c),3))
    for v in(-1,0,1,2):
        e=X(0,bpm); e.fx(TAPE); e.oct(v); 
        while not 0<e.t(6)<1: e.run(.003)
        n=0
        while e.t(6)>0 and n<9000: e.run(.003); n+=1
        s=n*128/st; ok(abs(s-9*2.**-v)<.4,'TAPE STOP',bpm,v,'steps',round(s,2))
    for m,q,lo,hi,base in((BUILD,0,-1,2,64),(LOW,4,-2,1,32),(HIGH,5,-2,1,32)):
        for v in range(lo,hi+1):
            e=X(0,bpm); e.fx(m); e.oct(v); n=0
            g=lambda:(e.d()[38]&0xffff)/1000 if m==BUILD else 1-e.t(4) if m==LOW else e.t(5)
            while g()==0: e.run(.003)
            while g()<.9999 and n<30000: e.run(.003); n+=1
            s=n*128/st; ok(abs(s-base*2.**-v)<1.3,NAME[m],bpm,v,'bars',round(s/16,2))
    for v in(-1,0,1,2):
        e=X(0,bpm); e.fx(ECHO); e.oct(v); e.run(3); s=e.t(8); ok(abs(s-(3-v))<.02,'ECHO',bpm,v,'steps',round(s,2))
e=X(0,90); e.fx(STUT); e.oct(-1); m=e.d()[31:34]; ok(e.t(2,STUT)==0 and m[2]&32,'no whole beat to repeat at 90 BPM: says SLOWEST'); e.oct(9); ok(e.t(2,STUT)==3 and e.d()[33]&16,'and FASTEST at the other end')
print('--- speed changed while it repeats: no clicks louder than the music, never silent')
for bpm in(80,124,170):
    e=X(1,bpm); e.fx(STUT); e.run(60/bpm*2.2); r=random.Random(4); o=[]
    for i in range(40): e.oct(r.choice([-2,-1,1,2])); o.append(e.run(r.random()*.4))
    q=np.concatenate(o,1); j=abs(np.diff(q[0])).max(); w=np.sqrt((q[:,:q.shape[1]//2205*2205].reshape(2,-1,2205)**2).mean((0,2))); ok(np.isfinite(q).all() and abs(q).max()<1.31,bpm,'biggest step',round(float(j),2),'quietest 50 ms',round(float(w.min()),4))
print('--- strength')
for face in range(7):
    for m in range(11):
        r=[]
        for s in(0,-10,-18):
            a,b=X(face,120),X(face,120)
            a.strength(m,s) if s else None; a.x.hp_move(m,1); a.x.hp_move(m,0) if s==0 or not a.d()[42]>>m&1 else None
            z=[]
            for i in range(9 if m in(LOW,HIGH) else 7): z.append((a.run(.5),b.run(.5)))
            if m==BUILD: a.fx(DROP); a.run(.1)
            A=np.concatenate([q[0] for q in z],1); B=np.concatenate([q[1] for q in z],1); S=lambda x:np.log10(abs(np.fft.rfft(x[0][:len(x[0])//4096*4096].reshape(-1,4096)*np.hanning(4096)))+.05); r.append(float(abs(S(A)-S(B)).mean())); assert np.isfinite(A).all() and abs(A).max()<1.31
        ok(r[0]>r[1]>r[2]*.99 and r[2]<r[0]*.96,face,NAME[m],'away from the plain music at 100, 50, 10 % (ROLL 75, 25, 10):',*(round(v,3) for v in r))
print('--- keys')
e=X(0); x=e.x; on=lambda m:e.d()[42]>>m&1
e.oct(1); ok(e.d()[31]!=38,'nothing on: OCT is not an effect\'s'); e.x.hp_button(1,1); e.x.hp_button(1,0); o0=e.d()[124]; e.oct(-1); ok(e.d()[124]==o0+1,'it is the octave')
x.hp_move(ECHO,1); ok(on(ECHO),'on as soon as it is pressed'); x.hp_move(ECHO,0); e.run(.3); x.hp_move(ECHO,1); ok(on(ECHO),'still on while pressed again'); x.hp_move(ECHO,0); ok(not on(ECHO),'off as it is let go'); e.run(.3)
e.fx(ECHO); e.run(.3); x.hp_move(ECHO,1); x.hp_turn(5,-4,0); x.hp_move(ECHO,0); e.run(.3); ok(on(ECHO) and e.t(1,ECHO)==80,'a knob turned while it is held: stays on, 80 %'); x.hp_move(ECHO,1); e.oct(1); x.hp_move(ECHO,0); e.run(.2); ok(on(ECHO) and e.t(0,ECHO)==1,'so with OCT')
x.hp_move(ECHO,1); e.run(.6); ok(e.d()[135]==ECHO+1|80<<8|1<<16,'held longer: shown'); x.hp_move(ECHO,0); e.run(.2); ok(on(ECHO),'and that does not switch it off')
k=e.d()[23:27]; e.fx(LOW); e.run(.2); ok(e.d()[134]&255==LOW+1,'OCT is for the last one switched on'); e.fx(FILL); ok(e.d()[134]&255==LOW+1,'FILL has no timing'); e.fx(LOW); e.run(.3); ok(e.d()[134]&255==ECHO+1,'and goes back to the one before'); ok(e.d()[23:27]==k,'the knobs did not move')
e.fx(ECHO); e.run(.3); e.fx(ECHO); e.run(.3); ok(e.t(0,ECHO)==1 and e.t(1,ECHO)==80,'it stays set for the next time'); e.tap(6); e.tap(6); e.run(.1); ok(e.t(0,ECHO)==0 and e.t(1,ECHO)==100,'HOME twice puts it back')
e.oct(1); e.run(2.1); e.fx(BUILD); e.run(1); x.hp_move(BUILD,1); e.oct(1); x.hp_move(BUILD,0); e.run(.1); ok(e.d()[38]>>16&1 and e.t(0,BUILD)==1,'BUILD UP stays on')
b=e.d()[23:27]; x.hp_turn(4,9,0); x.hp_move(DROP,1); e.run(.2); x.hp_turn(4,-6,0); k=e.d()[23:27]; e.run(2.5); x.hp_move(DROP,0); ok(e.d()[23:27]==k and e.t(3,DROP)==70 and not e.d()[38]>>16&1,'DROP held with a knob turned: its strength, and the knobs stay',e.t(3,DROP))
x.hp_button(10,1); x.hp_button(10,0); e.run(.2); x.hp_move(ROLL,1); x.hp_turn(3,-2,0); e.oct(-1); x.hp_move(ROLL,0); ok(e.t(3,ROLL)==65 and e.t(2,ROLL)==1,'they can be set while it is stopped')
print('--- in clips')
e=X(0,124); x=e.x; e.bar(); e.bar(); e.run(.1)
e.fx(STUT); e.run(.5); e.oct(2); e.run(.4); e.strength(STUT,-6); e.run(.4); 
while not e.d()[1]&15==12: e.run(.003)
e.fx(STUT); e.strength(ECHO,-8); e.oct(1); 
if not e.d()[42]>>ECHO&1: e.fx(ECHO)
e.bar(); e.run(1.); e.fx(ECHO); e.run(.4); e.bar(); e.run(.05); e.tap(11); e.run(.3)
n=e.d()[36]>>8
while e.d()[36]&255!=2 and n>=2: x.hp_turn(3,-1 if e.d()[36]&255>2 else 1,0); n-=.2
e.tap(11); e.run(1.5); us=[i for i in range(16) if e.d()[51]>>i&1]; ok(us,'saved',us,e.d()[36])
e.tap(10); e.run(.3); e.tap(6);e.tap(6); e.run(.5); e.tap(7); e.run(.1); e.x.hp_key(us[0],1); e.x.hp_key(us[0],0); e.run(.3)
if not e.d()[0]: e.tap(10)
seen=set()
for i in range(3000):
    e.run(.003); mv=e.d()[42]
    for m in(STUT,ECHO):
        if mv>>m&1: seen.add((m,int(e.t(0,m)),int(e.t(1,m))))
want={(STUT,0,100),(STUT,2,100),(STUT,2,70),(ECHO,1,60)}; ok(want==seen,'plays back with its settings',sorted(seen)); ok(e.t(2,ECHO)==0 and e.t(3,STUT)==100,'the player\'s own stay as they are')
e.bar(); e.fx(BUILD); e.run(6); ok(e.d()[38]>>16&1,'BUILD UP switched on over a clip lasts longer than a bar',e.d()[38]&0xffff)
print('failed',F); sys.exit(F>0)
