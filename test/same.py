# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# the same presses to the browser's engine and to this one: the loops, lights and pages must stay the same
from eng import *
def go(lib,seed,steps):
    a,b=E('e_orig',seed,loop=seed%2),E(lib,seed,loop=seed%2); r=random.Random(seed); log=[]
    for e in(a,b):
        for i in range(seed%7): e.x.hp_turn(2,1,0)
        for i in range(seed*5%9): e.x.hp_turn(1,1,0)
        e.run(.2)
    for n in range(steps):
        c=r.randrange(9); w=r.choice([.02,.05,.1,.3,.6])
        if c<=1: q=('hp_button',r.randrange(14),r.randrange(2))
        elif c==2: q=('hp_key',r.randrange(16),r.randrange(2))
        elif c==3: q=('hp_move',r.randrange(11),r.randrange(2))
        elif c==4: q=('hp_turn',r.randrange(1,7),r.randrange(-3,4),r.randrange(2))
        elif c==5: q=('hp_busy',r.randrange(5),r.choice([-1,1]))
        elif c==6: q=('hp_level',r.randrange(5),r.randrange(-3,4))
        elif c==7: q=('tap',r.choice([10,10,7,11,11,1,2,3,0]))
        elif r.random()<.2: q=('hold',8); w=.1      # little hands mode, on or off
        else: q=None; w=1.2
        log.append(q)
        for e in(a,b):
            if q and q[0]=='hold': e.x.hp_button(8,1); e.run(2.1); e.x.hp_button(8,0)
            elif q: (getattr(e,q[0]) if q[0]=='tap' else getattr(e.x,q[0]))(*q[1:])
            A=e.run(w); assert np.isfinite(A).all() and abs(A).max()<=1.31,(n,q,abs(A).max())
        da,db=a.d(),b.d(); ig={50,31,32,33,34,37,43,84}      # (31 to 33: the words on the screen, which the browser has fewer of)
        bad=[(i,da[i],db[i]) for i in range(len(da)) if da[i]!=db[i] and i not in ig and not(i in(6,7) and da[2]==0)]
        if bad or a.st()!=b.st(): print(lib,seed,'step',n,'differs',bad[:6],'state',a.st()==b.st(),log[-6:]); return 0
    return 1
if __name__=='__main__':
    lib=sys.argv[1]; s0=int(sys.argv[2]); print(lib,sum(go(lib,s,400) for s in range(s0,s0+int(sys.argv[3]))),'same of',sys.argv[3])
