# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# KNOB2 with an instrument held: which clicks are the delay's time and which are how much. Runs the code of app.c itself, with hands of many speeds
import re, subprocess, os, sys, random, tempfile
here=os.path.dirname(os.path.abspath(__file__)); s=open(here+'/../app/app.c').read()
code=s[s.index('#define DLY_GAP'):s.index('static void input(void)')]
src='''#include <stdint.h>
#include <stdio.h>
enum { Q_TURN = 3, HPE_K1 = 3 }; static int D[143], amt; static int lag_t[8], lag_n;
static int *hp_disp(void) { return D; }
static int32_t clamp(int32_t v, int32_t a, int32_t b) { return v < a ? a : v > b ? b : v; }
static int q_put(int q, int e, int n, int f) { if (f == 2) { int t = D[141] + n; D[141] = t < 1 ? 1 : t > 4 ? 4 : t; } else amt += n; return 1; }
'''+code+'''
int main(void) { int n, t, d; while (scanf("%d %d", &D[141], &n) == 2) { uint32_t now = 10000; int i = 0, T[99], E[99]; for (i = 0; i < n; i++) { scanf("%d %d", &t, &d); T[i] = t; E[i] = d; }
  amt = 0; dly.t = 0; dly.n = dly.count = 0; dly.spin = dly.moved = 0; for (i = 0, now = 10000; now < 40000; now += 5) { while (i < n && 10000 + T[i] <= (int)now) dly_turn(now, E[i++]); if (dly.count && now - dly.t >= DLY_GAP) dly_time_(); } printf("%d %d\\n", D[141], amt); } }
'''
d=tempfile.mkdtemp(); open(d+'/k.c','w').write(src); subprocess.check_call(['gcc','-w','-O1','-o',d+'/k',d+'/k.c'])
def go(start,clicks): return tuple(map(int,subprocess.run([d+'/k'],input='%d %d '%(start,len(clicks))+' '.join('%d %d'%c for c in clicks),capture_output=True,text=True).stdout.split()))
def seq(gaps,dirs=None): t=0; o=[(0,(dirs or [1])[0])]; [o.append((t:=t+g,(dirs or [1]*99)[i+1])) for i,g in enumerate(gaps)]; return o
F=0
def ok(c,*a):
    global F; F+=not c; print('ok  ' if c else 'FAIL',*a)
ok(go(3,[(0,1)])==(4,0) and go(3,[(0,-1)])==(2,0),'a click by itself: the next time, or the one before')
ok(go(1,seq([300,300]))==(4,0) and go(4,seq([600,600,600],[-1]*4))==(1,0),'slow clicks: a time each, both ways')
ok(go(4,[(0,1)])==(4,0) and go(1,[(0,-1)])==(1,0),'at the end it stays there')
ok(go(1,seq([120]))==(3,0),'two quick clicks: two times')
ok(go(3,seq([80]*9))==(3,10) and go(3,seq([80]*9,[-1]*10))==(3,-10),'a spin: how much, both ways, every click of it, the time untouched')
ok(go(3,[(0,12)])==(3,12),'many clicks at once, too')
bad=[(st,g1,sg) for st in(1,2,3,4) for g1 in range(20,481,20) for sg in(1,-1) for q in(40,90,150) if go(st,seq([g1]+[q]*10,[sg]*12))!=(st,12*sg)]; ok(not bad,'a slow first click, up to half a second before the rest: the time comes back, and the click counts',bad[:4])
bad=[x for x in((st,go(st,seq([400,300,200,120,80,60,60],[sg]*8)),sg) for st in(1,2,3,4) for sg in(1,-1)) if x[1]!=(x[0],8*x[2])]; ok(not bad,'a turn that gathers speed',bad)
ok(go(3,seq([80,80,80,200,300,400,450]))==(3,8),'and one that slows down: all of it is how much')
ok(go(3,seq([80]*6+[700]))==(4,7),'after a rest a click is the time again')
ok(go(3,seq([700]+[80]*6,[-1]+[1]*8))==(2,7),'the time first, a moment later a spin: both stay')
ok(go(3,seq([80]*5,[1,1,1,-1,-1,-1]))==(3,0),'to and fro in one spin'); ok(go(3,seq([100],[1,-1]))==(3,0),'there and back: nothing')
random.seed(4); n=0
for i in range(400):
    st=random.randint(1,4); sg=random.choice((1,-1)); k=random.randint(4,30); r=go(st,seq([random.uniform(15,235).__int__() for j in range(k)],[sg]*(k+1))); n+=r!=(st,sg*(k+1))
ok(not n,'400 uneven spins: none moves the time',n)
print('failed',F); sys.exit(F>0)
