# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# ALGORITHM (engine knob 0): new riffs for the whole song, or for the part whose button is held, and back
from eng import *
F=0
def ok(n,c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',n,*a)
# (left out: the sound the bass had before an off-beat line, which only counts during one, and which part is picked)
E.lp=lambda s: (lambda b: b[:7516]+bytes(9)+b[7525:7564]+bytes(5)+b[7569:7571])(C.string_at(s.x.hp_state(),7584)[4:])
has=lambda e:[v&1 for v in e.d()[13:18]]; pend=lambda e:[v>>2&1 for v in e.d()[13:18]]
for play in(0,1):
    w='playing' if play else 'stopped'; bar=2.3 if play else .05
    e=E('e_FM1',7); x=e.x
    # an empty loop: one part a click, back takes them off again
    if play: e.tap(10); e.run(.1)
    n=[]
    while sum(has(e))<5 and len(n)<9: x.hp_turn(0,1,0); e.run(bar); n.append(sum(has(e)))
    ok(w+': adds one part a click',n==list(range(1+play,6)),n)
    for i in range(3): x.hp_turn(0,-1,0); e.run(bar)
    ok(w+': back takes them off',has(e)==[1,1,0,0,0],has(e)); a=e.lp()
    x.hp_turn(0,1,1); e.run(bar); ok(w+': a spin changes what is there, adds nothing',has(e)==[1,1,0,0,0] and e.lp()!=a); x.hp_turn(0,-1,0); e.run(bar)
    if not play: ok(w+': and back, exactly',e.lp()==a)
    # songs of every animal
    good=deep=0; dep=[]; parts=set()
    for f in range(7):
        e=E('e_FM1',20+f); x=e.x
        for i in range(f): x.hp_turn(2,1,0)
        for i in range(1+f): x.hp_turn(1,1,0)
        if play: e.tap(10)
        e.run(bar); snd=e.d()[18:23]; bl=e.d()[9]; key=e.d()[28:30]; st=[]
        riff=lambda: e.lp() if not play else e.lp()[:0]
        K=8; same=True
        for i in range(K):
            st.append(e.lp()); x.hp_turn(0,1,i&1); p=pend(e); e.run(bar)
            if play: same&=p==[1]*5
            same&=e.lp()!=st[-1] and (e.d()[18:23]==snd or e.d()[18:19]+e.d()[20:23]==snd[:1]+snd[2:] and 4 in(e.d()[9],bl)) and e.d()[28:30]==key and e.d()[59]==f
        k=0
        while k<K:
            x.hp_turn(0,-1,0); e.run(bar)
            if e.d()[31]==20: break
            if not play and e.lp()!=st[K-1-k]: print('     animal',f,'step',k,'differs at',[j for j in range(len(st[0])) if e.lp()[j]!=st[K-1-k][j]][:8]); break
            k+=1
        dep.append(k); good+=same
    ok(w+': all five change, sounds, key and animal stay',good==7,good); ok(w+': the whole song back in one turn, times',min(dep)>=3,dep)
# one part, then the song, then back in order
e=E('e_FM1',3); x=e.x; x.hp_turn(1,1,0); s=[e.lp()]; off=[v&2 for v in e.d()[13:18]]      # (a song starts with some parts off)
def held(l,n,f=0): x.hp_button(l,1); x.hp_turn(0,n,f); x.hp_button(l,0)
held(1,1,1); s.append(e.lp()); x.hp_turn(0,1,0); s.append(e.lp()); held(3,1,0); s.append(e.lp())
r=[]
for i in(2,1,0): x.hp_turn(0,-1,0); r.append(e.lp()==s[i])
ok('one part and the song, back in order',all(r),r)
x.hp_turn(0,-1,0); ok('nothing left: it says so',e.d()[31]==20 and e.lp()==s[0])
x.hp_turn(0,1,1); a=e.lp(); held(2,-1); b=e.lp(); ok('one part back out of a whole change',a!=b!=s[0]); x.hp_turn(0,-1,0); ok('then the rest',e.lp()==s[0])
ok('holding did not mute',[v&2 for v in e.d()[13:18]]==off)
# busier and simpler on the edit page, for the part it shows
e=E('e_FM1',3); x=e.x; x.hp_turn(1,1,0); e.run(.1); e.tap(2); x.hp_button(9,1); e.run(.7); x.hp_button(9,0); e.run(.1); a=e.lp(); x.hp_turn(0,1,0); d=e.d(); ok('edit: busier',d[31]==17 and d[32]==d[2]==2 and e.lp()!=a,d[31:34])
x.hp_turn(0,-1,0); x.hp_turn(2,1,0); ok('edit: SELECT turns the page',e.d()[80]==1,e.d()[80]); v=e.d()[20]; x.hp_turn(1,1,0); ok('edit: PRESETS turns the sound',e.d()[20]!=v,v,e.d()[20])
print('failed',F); sys.exit(F>0)
