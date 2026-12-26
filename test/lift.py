# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# Effects are set up while their key is held, and start after the finger has lifted: at once, with the longest loop that is playing, or (FILL) in the bar before it
from eng import *
F=0
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
STUT,ROLL,TAPE,BUILD,DROP,LOW,HIGH,ECHO,FILL,NOK,SIG=range(11); OCTM,OCTP=12,13; ONCE=(STUT,TAPE,ECHO,NOK); LOOP=(ROLL,BUILD,LOW,HIGH,SIG)
NAME='STUTTER ROLL TAPE BUILD DROP LOW HIGH ECHO FILL NOKICK OWN'.split()
class X(E):
    def __init__(s,face=0,L=None,seed=9):      # L: the drums' length in steps; bass is one bar, the rest is off
        super().__init__('e_FM1',seed,loop=True); [s.x.hp_turn(2,1,0) for i in range(face)]; s.x.hp_turn(1,1,0); s.x.t_fx.restype=C.c_float
        if L:
            for l in range(5): s.len(l,L if l==0 else 16)
            for l in range(2,5):
                if not s.d()[13+l]&2: s.tap(l)
                if not s.d()[13+l]&2: s.tap(l)
        s.tap(10); s.n=0; s.last=0
    def len(s,l,n):
        if s.d()[8+l]==n: return
        s.x.hp_button(l,1)
        for i in range(8):
            v=s.d()[8+l]
            if v==n: break
            s.x.hp_button(OCTP if v<n else OCTM,1); s.x.hp_button(OCTP if v<n else OCTM,0)
        s.x.hp_button(l,0); assert s.d()[8+l]==n,(l,n,s.d()[8:13])
    def on(s,m): return s.d()[42]>>m&1
    def wait(s,m): return s.d()[137]>>m&1
    def to(s,step):      # until this step of 64 has just been played
        while s.d()[1]==step: s.run(.003)
        while s.d()[1]!=step: s.run(.003)
    def fx(s,m): s.x.hp_move(m,1); s.x.hp_move(m,0)
print('--- held: nothing is heard of it, whatever is set up')
for f in(0,1,5):
    for m in range(11):
        a,b=X(f),X(f); [e.run(1.3) for e in(a,b)]; a.x.hp_move(m,1); o=[(a.run(1.1),b.run(1.1))]; a.x.hp_turn(4,-4,0); a.x.hp_button(OCTP,1) if m not in(DROP,FILL,NOK,SIG) else None; a.x.hp_button(OCTP,0) if m not in(DROP,FILL,NOK,SIG) else None; o.append((a.run(5),b.run(5)))
        g=all((p==q).all() for p,q in o) and not a.d()[42] and a.d()[135]>>16&3==3; ok(g,f,NAME[m]) if not g else None
        s=55 if m==ROLL else 80; a.x.hp_move(m,0); a.run(.2) if m in ONCE else None; g=(a.on(m) or a.wait(m) or a.on(FILL)) and a.x.t_fx(3,m)==s; g or ok(0,f,NAME[m],'let go: on or waiting, as strong as it was set',a.x.t_fx(3,m))
ok(1,'all eleven, on three animals')
print('--- let go: when it starts')
for L in(4,16,32,64):
    q=max(L,16)
    for m in LOOP+ONCE+(FILL,DROP):
        for at in(2,9,q-3,q-1):
            e=X(0,L); e.run(.5); e.to(at); e.x.hp_move(m,1); e.run(.02); assert e.d()[1]==at; e.x.hp_move(m,0); s0=None; off=None; want={**{k:0 for k in LOOP},**{k:(at+1)%q for k in ONCE},ROLL:(at//16+1)*16%q,FILL:q-16 if at<q-16 else (at+1)%q if at<q-1 else (0 if q==16 else q-16),DROP:0}[m]
            if m!=DROP and m not in ONCE and at<q-1 and want!=(at+1)%q: assert e.wait(m) and not e.on(m),(L,NAME[m],at)
            p=e.d()[1]; n=0
            while n<9000 and s0 is None:
                e.run(.003); n+=1; st=e.d()[1]
                if m==DROP:
                    if not e.wait(m) and not e.d()[38]>>17: s0=st
                elif e.on(m): s0=st
            ok(s0%q==want,(L,at),NAME[m],'starts at step',s0%q,'not',want) if s0 is None or s0%q!=want else None
            if m==FILL:
                while e.on(m): e.run(.003)
                e.d()[1]%q==0 or ok(0,L,at,'FILL ends as the loop comes round',e.d()[1])
ok(1,'loops of a beat, 1, 2 and 4 bars: STUTTER, TAPE STOP, ECHO and NO KICK on the next step, FILL for the last bar, ROLL with the next bar, all others as the loop comes round')
e=X(0,16); e.len(2,64); e.run(.5); e.to(5); e.fx(LOW); e.to(0); ok(e.on(LOW),'a longer part that is off does not count'); e.fx(LOW); e.run(.2); ok(not e.on(LOW),'a tap switches it off at once')
print('--- waiting')
e=X(0,64); e.run(.3); e.to(3)
for m in(ROLL,LOW,SIG,FILL,DROP): e.fx(m); e.run(.05); a=e.wait(m); e.fx(m); e.run(.3); ok(a and not e.wait(m) and not e.on(m),NAME[m],'a second tap calls it off')
e.fx(BUILD); e.run(.1); e.fx(BUILD); e.run(.1); ok(e.wait(BUILD),'but not BUILD UP: only DROP! ends that'); n=e.d()[137]; ok(n>>12&15==BUILD+1 and 40<n>>16<64,'it tells what waits and for how long',n>>16)
e.fx(DROP); e.to(0); e.run(.1); ok(e.d()[38]>>16&3==1 and e.wait(DROP) and e.d()[137]>>16>50,'BUILD UP and DROP! in one breath: first the one',e.d()[137]>>16); e.to(50); ok(e.d()[38]>>16&1 and e.d()[38]&65535>600,'which rises'); e.to(1); ok(not e.d()[38]>>16 and not e.d()[137],'and a loop later the other')
e.to(8); e.fx(ECHO); e.run(.3); e.fx(ROLL); e.fx(LOW); e.x.hp_move(LOW,1); e.x.hp_button(OCTM,1); e.x.hp_button(OCTM,0); e.x.hp_move(LOW,0); ok(e.wait(LOW) and e.wait(ROLL),'one that waits can still be set'); e.to(0); e.run(.05); ok(e.on(LOW) and e.on(ROLL) and e.on(ECHO) and e.x.t_fx(0,LOW)==1,'several at the same time'); e.fx(DROP); e.to(60); e.to(1); ok(not e.d()[42],'DROP! clears them all')
e.to(8); e.fx(ROLL); e.tap(10); e.run(.2); e.tap(10); e.run(9); ok(not e.on(ROLL),'stopping calls off what waits')
e.to(8); e.x.hp_move(ROLL,1); e.run(.1); e.x.hp_button(8,1); e.run(2.2); e.x.hp_button(8,0); e.x.hp_move(ROLL,0); e.run(9); ok(not e.on(ROLL) and e.d()[136],'little hands mode switched on meanwhile: nothing starts'); e.x.hp_button(8,1); e.run(2.2); e.x.hp_button(8,0)
k=e.d()[23:27]; e.x.hp_turn(4,9,0); k2=e.d()[23:27]; e.x.hp_move(DROP,1); e.run(.6); e.x.hp_move(DROP,0); ok(e.d()[23:27]==k2,'DROP! held a little longer'); e.to(1); ok(e.d()[24]!=k2[1],'puts TONE and REVERB back as it lands')
def lands(e):      # when DROP! lands, in steps from now
    p=e.d()[1]; n=0
    while e.wait(DROP) or e.d()[38]>>17:
        e.run(.003); q=e.d()[1]; n+=(q-p)%64; p=q
        if n>200: return -1
    return n
for at,roll,drop in((3,16,64),(20,32,64),(35,48,64),(50,64,128),(62,64,128)):
    e=X(0,64); e.run(.5); e.to(at); e.fx(ROLL); e.fx(DROP); e.run(.02); n=e.d()[137]; left=n>>16; w=n>>12&15; e.to(roll%64); on=e.on(ROLL) and e.wait(DROP); m=lands(e); ok(on and w==DROP+1 and abs(left-(drop-at))<2 and roll+m in(drop,drop+1) and not e.on(ROLL),'ROLL and DROP! in step',at+1,'of 64: the roll at',roll,'the drop at',roll+m,'and the screen says in',left)
e=X(0,64); e.run(.5); e.to(20); e.fx(DROP); e.fx(ROLL); e.to(32); ok(e.on(ROLL),'DROP! first, then ROLL: the roll starts with the bar'); e.to(0); e.run(.1); ok(not e.on(ROLL) and not e.wait(DROP),'and the drop ends it')
e=X(0,16); e.run(.5); e.to(5); e.fx(ROLL); e.fx(DROP); e.to(16); a=e.on(ROLL); e.to(24); b=e.on(ROLL); e.to(32); e.run(.05); ok(a and b and not e.on(ROLL),'a loop of one bar: a bar of the roll, then the drop')
print('--- in clips')
def shelf(e,f): e.tap(7); e.run(.1); [e.x.hp_turn(2,1,0) for i in range((f-e.d()[61])%7)]; e.run(.1); return [i for i in range(16) if e.d()[51]>>i&1]
e=X(2,16); e.run(.3); [e.to(0) for i in range(2)]; e.to(60); e.fx(BUILD); e.fx(ECHO); e.to(20); e.fx(FILL); e.to(36); e.fx(DROP); e.to(60); e.to(2); e.tap(11); e.run(.3)
while e.d()[36]&255!=4 and e.d()[36]>>8>=4: e.x.hp_turn(3,1,0)
e.tap(11); e.run(1.5); us=shelf(e,2); ok(us,'kept',us); e.x.hp_key(us[0],1); e.x.hp_key(us[0],0); seen=set()
while e.d()[39]&255!=us[0]: e.run(.01)
e.to(1)
for i in range(1200):
    e.run(.01); s=e.d()
    for m in(ECHO,FILL): s[42]>>m&1 and seen.add(NAME[m])
    s[38]>>16&1 and seen.add('BUILD'); s[38]>>17&1 and seen.add('DROP')
ok(seen=={'ECHO','FILL','BUILD','DROP'},'all of them play in the clip',sorted(seen))
e.tap(6); e.fx(LOW) if e.on(LOW) else None; e.to(3); w=e.d()[137]; e.fx(HIGH); w=e.d()[137]>>16; ok(0<w<=64,'over a clip it waits for the clip to come round',w); r0=None; n=0
while not e.on(HIGH) and n<9000: e.run(.003); n+=1
ok(e.d()[1]&15==0 and abs(n*.003/(60/e.d()[27]/4)-w)<1.6,'and starts there',round(n*.003/(60/e.d()[27]/4),1))
print('failed',F); sys.exit(F>0)
