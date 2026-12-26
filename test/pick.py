# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# Any other effect's key calls off the one that is held; and DROP! held: the instruments' buttons pick which parts it brings back
import sys; sys.argv=[sys.argv[0]]
from eng import *
STUT,ROLL,TAPE,BUILD,DROP,LOW,HIGH,ECHO,FILL,NOK,SIG=range(11); F=0; ALL=[0,1,2,3,4]
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
class X(E):
    def __init__(s,face=0,L=16,seed=9,fresh=True):
        super().__init__('e_FM1',seed,loop=True); [s.x.hp_turn(2,1,0) for i in range(face)]; s.x.hp_turn(1,1,0); s.x.t_fx.restype=C.c_float
        for l in ALL:
            s.x.hp_button(l,1)
            for i in range(8):
                v=s.d()[8+l]
                if v!=L: b=13 if v<L else 12; s.x.hp_button(b,1); s.x.hp_button(b,0)
            s.x.hp_button(l,0)
        s.tap(10)
    def out(s): return [l for l in ALL if s.d()[13+l]&3!=1]
    def on(s,m): return s.d()[42]>>m&1
    def wait(s,m): return s.d()[137]>>m&1
    def to(s,step):
        while s.d()[1]==step: s.run(.003)
        while s.d()[1]!=step: s.run(.003)
    def bar(s): s.to((s.d()[1]//16*16+16)%64); s.run(.05)
    def fx(s,m): s.x.hp_move(m,1); s.x.hp_move(m,0)
    def drop(s,*ls,fx=None):
        s.x.hp_move(DROP,1); s.run(.05); [s.tap(l) for l in ls]; s.x.hp_move(DROP,0)
    def mute(s,ls):
        for l in ls:
            for i in range(3):
                if l not in s.out(): s.tap(l); s.run(.02)
    def land(s):
        while s.wait(DROP) or s.d()[38]>>17: s.run(.01)
        s.run(.05)
print('--- calling off')
n=0
for m in range(11):
    for o in range(11):
        if m==o: continue
        a,b=X(),X(); [e.run(.9) for e in(a,b)]; p=[]
        a.x.hp_move(m,1); p.append((a.run(.2),b.run(.2))); a.x.hp_move(o,1); p.append((a.run(.1),b.run(.1)))
        for k in(o,m) if (m+o)&1 else (m,o): a.x.hp_move(k,0); p.append((a.run(.1),b.run(.1)))
        p.append((a.run(2.2),b.run(2.2))); g=all((x==y).all() for x,y in p) and not a.d()[42] and not a.d()[137] and not a.d()[135] and a.d()[31]; n+=1; g or ok(0,m,o)
ok(1,'all',n,'pairs: neither starts, nothing is heard of them, whichever finger lifts first')
e=X(); e.run(.5); e.fx(ECHO); e.run(.3); e.x.hp_move(LOW,1); e.run(.1); e.fx(NOK); e.x.hp_move(LOW,0); e.run(3); ok(e.d()[42]==1<<ECHO,'one that is on already plays on')
e.x.hp_move(ECHO,1); e.run(.1); e.x.hp_move(NOK,1); e.run(.1); e.x.hp_move(NOK,0); e.run(.2); e.x.hp_move(ECHO,0); e.run(.2); ok(e.on(NOK) and e.on(ECHO),'the held key of one that is on calls nothing off, and is not a tap')
e.x.hp_move(ECHO,1); e.x.hp_move(LOW,1); e.x.hp_move(HIGH,1); e.x.hp_move(HIGH,0); e.x.hp_move(LOW,0); e.x.hp_move(ECHO,0); e.run(3); ok(e.on(ECHO) and not e.on(LOW) and not e.on(HIGH),'called off with one that is on held as well')
e.fx(BUILD); e.fx(DROP); ok(e.wait(BUILD) and e.wait(DROP),'BUILD UP and then DROP!, one after the other: as before')
e=X(); e.run(.3); e.x.hp_move(LOW,1); e.run(.1); e.x.hp_move(HIGH,1); e.run(.1); e.x.hp_move(HIGH,0); e.x.hp_move(HIGH,1); e.run(.1); e.x.hp_move(LOW,0); e.x.hp_move(HIGH,0); e.run(3); ok(e.on(HIGH) and not e.on(LOW),'the other key again starts its own')
e=X(); e.tap(10); e.x.hp_move(LOW,1); e.run(.1); e.fx(HIGH); e.x.hp_move(LOW,0); e.tap(10); e.run(3); ok(not e.d()[42],'also when stopped')
print('--- which parts come back')
import itertools
for face in(0,1,5):
    for r in range(6):
        for ls in itertools.combinations(ALL,r):
            e=X(face); e.run(.4); e.mute([(face+r)%5,3]); e.run(.1); e.drop(*ls); e.land(); g=e.out()==list(ls); g or ok(0,face,ls,'out:',e.out()); [e.run(.5) for i in range(5)]; e.out()==list(ls) or ok(0,face,ls,'later',e.out())
ok(1,'every choice of parts, on three animals: those stay out and all others come back')
e=X(); e.run(.4); e.drop(2,2,4,2); ok(e.d()[32:34]==[2,0],'the screen says which'); e.land(); ok(e.out()==[2,4],'taken out, put back, taken out again',e.out())
e.drop(); e.land(); ok(e.out()==[],'the next drop: all of them again',e.out())
e.x.hp_move(DROP,1); d=e.d(); ok(d[138]==63 and d[4]&31==31,'all buttons are lit while it is held'); e.tap(3); d=e.d(); ok(d[138]==32+31-8 and d[4]&31==23 and not d[13+3]&2,'and one goes out, while the part plays on'); e.fx(LOW); e.x.hp_move(DROP,0); e.run(5); ok(e.out()==[] and not e.d()[138],'called off: nothing happens')
e.drop(); e.land(); ok(e.out()==[],'and what was picked is forgotten')
e=X(0,64); e.run(.3); e.to(3); e.drop(1); e.run(.2); e.x.hp_move(DROP,1); e.run(.1); e.tap(1); e.tap(4); e.x.hp_move(DROP,0); ok(e.wait(DROP),'held again while it waits: the choice can still be changed'); e.to(55); e.x.hp_move(DROP,1); e.tap(0); e.x.hp_move(DROP,0); e.land(); ok(e.out()==[0,4],'until it lands',e.out())
e.to(5); e.drop(2); e.run(.1); e.fx(DROP); e.run(9); ok(e.out()==[0,4],'tapped again it is called off, with its choice',e.out()); e.tap(0); e.tap(4); e.run(.1); ok(e.out()==[],'the buttons switch parts as ever',e.out())
e.to(5); e.x.hp_turn(4,9,0); e.x.hp_turn(6,9,0); k=e.d()[23:27]; e.x.hp_move(DROP,1); e.run(.6); e.tap(2); e.run(.4); e.x.hp_move(DROP,0); e.land(); ok(e.d()[24]==64 and e.d()[26]!=k[3] and e.d()[24]!=k[1] and e.out()==[2],'picking parts: TONE and REVERB go back too',k,e.d()[23:27])
e.fx(BUILD); e.to(1); e.drop(0,1); e.land(); ok(e.out()==[0,1] and not e.d()[38]>>16,'after BUILD UP too',e.out())
e.x.hp_move(DROP,1); e.x.hp_button(2,1); e.run(.1); e.x.hp_move(DROP,0); e.run(.1); e.x.hp_button(2,0); e.land(); ok(e.out()==[2] and not e.d()[123],'DROP! let go before the button',e.out())
e.tap(10); e.x.hp_move(DROP,1); e.run(.1); ok(not e.d()[138],'stopped: nothing to pick'); e.x.hp_move(DROP,0)
print('--- the countdown')
for L in(16,32,64):
    for m in(ROLL,DROP,FILL):
        e=X(0,L); e.run(.3); e.to(1); e.fx(m); t=[]; st=60/e.d()[27]/4
        while e.wait(m) or (m==DROP and e.d()[38]>>17): t.append((e.d()[137]>>16)); e.run(.003)
        T=len(t); left=[(v,(T-i)*(128/44100)/st) for i,v in enumerate(t)]; g=[(v,round(u,2)) for v,u in left if not v-1.3<u<max(v,1)+.3]; ok(not g,L,m,'the steps it counts are the steps there are',g[:4]); need={4,3,2,1}; ok(need<={(v+3)//4 for v,u in left if v<=16},'4 3 2 1 before it starts') if m!=FILL or L>16 else None
print('--- in clips')
def shelf(e,f): e.tap(7); e.run(.1); [e.x.hp_turn(2,1,0) for i in range((f-e.d()[61])%7)]; e.run(.1); return [i for i in range(16) if e.d()[51]>>i&1]
def make(again):
    e=X(2,16); e.run(.3); e.drop(); e.land(); e.to(0); e.to(0); e.to(5); e.drop(1,2); 
    if again: e.x.hp_move(DROP,1); e.tap(1); e.tap(3); e.x.hp_turn(3,-6,0); e.x.hp_move(DROP,0)
    e.to(63); e.to(1); e.tap(11); e.run(.3)
    while e.d()[36]&255!=4 and e.d()[36]>>8>=4: e.x.hp_turn(3,1,0)
    e.tap(11); e.run(1.5); us=shelf(e,2); e.x.hp_key(us[0],1); e.x.hp_key(us[0],0)
    while e.d()[39]&255!=us[0]: e.run(.01)
    return e
for again,want in((0,[1,2]),(1,[2,3])):
    e=make(again); e.tap(6); e.run(.1); seen=[]
    for i in range(1500):
        e.run(.01); o=e.out(); seen.append(o) if not seen or seen[-1]!=o else None
    ok([] in seen and want in seen and all(o in([],want) for o in seen),'a clip keeps the choice',want,seen)
e=make(0); e.tap(6); e.run(.1); e.to(3); e.drop(0,4); e.land(); t=[]
for i in range(900): e.run(.01); t.append(tuple(e.out()))
ok(all(0 in o and 4 in o for o in t),'a drop over a clip: what is left out stays out, bar after bar',sorted(set(t))); e.to(3)
e.tap(4); e.run(.05); e.tap(4) if 4 in e.out() else None; t=[]
for i in range(900): e.run(.01); t.append(tuple(e.out()))
ok(all(4 not in o and 0 in o for o in t),'until its button is tapped',sorted(set(t))); e.drop(); e.land(); e.bar(); t=[]
for i in range(900): e.run(.01); t.append(tuple(e.out()))
ok(all(0 not in o for o in t),'or the next drop',sorted(set(t)))
print('failed',F); sys.exit(F>0)
