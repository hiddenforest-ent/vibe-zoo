# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# another fm1-base firmware's saves (LOOM-8's) found where ours go: none may show up as a clip, and all 48 of ours still fit
from eng import *
exec(open(H+'/fm1.py').read().split("rms=lambda")[0].split('import ctypes as C',1)[1])
R=random.Random(5); bad=0
for t in range(60):
    e=E('e_FM1',t+1)
    def ed(m,n):
        for o in range(63):
            if o and o<24 or t>30:
                k=R.choice([4,300,3840]); b=bytearray(R.randbytes(k))
                if t%3==0: b[0]=2; b[1]=R.randrange(1,5)       # begins like one of ours
                if t%6==0 and k>30: b[4]=0; b[5]=0; b[6]=1
                m[o*3840:o*3840+k]=b; n[o]=k
    q,r=reboot(e,edit=ed); a=q.run(.2); q.tap(10); a=q.run(1); bad+=q.d()[62]!=0 or q.d()[109]!=0 or not np.isfinite(a).all()
ok('other firmware\'s saves are left alone',bad==0,bad)
q.tap(1); q.run(1)
for i in range(48):
    if i and i%7==0: q.x.hp_turn(2,1,0); q.run(2.2)
    q.x.hp_turn(0,1,1); q.run(.3); q.x.hp_button(7,1); q.run(.7); q.x.hp_button(7,0); q.run(.1)
ok('48 clips saved over them',q.d()[62]==48,q.d()[62]); q,r=reboot(q); ok('and there after a restart',q.d()[62]==48,q.d()[62]); print('failed',F)
