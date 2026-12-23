# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# random hands on the whole firmware, with power cuts: prints a script for the simulator
import random, sys
r=random.Random(int(sys.argv[1])); B='FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+'.split(); E='SELECT ALGO PRESET K1 K2 K3 K4'.split(); held=set(); keys=set()
print('tap PLAY')
if int(sys.argv[1])%2: print('press ARP\nwait 2300\nrelease ARP')      # every other one with the effects on the black keys
for i in range(int(sys.argv[2])):
    c=r.randrange(11)
    if c<3: b=r.choice(B); print('release' if b in held else 'press',b); held^={b}
    elif c==3: print('tap',r.choice(['PLAY','SAVE','REC','REC','FX','SEL','ENV','GLO','HOME']))
    elif c<6: k=r.randrange(27); print('key',k,'up' if k in keys else 'down'); keys^={k}
    elif c<8: print(r.choice(['turn','spin']),r.choice(E),r.choice([-9,-3,-1,1,2,5,30]),*( [5]))
    elif c==8: print('press SAVE\nwait 600\nrelease SAVE'); held-={'SAVE'}
    elif c==9 and r.random()<.12:
        print('flash_fail',r.randrange(2))
    elif c==10 and r.random()<.06:
        for b in held: print('release',b)
        for k in keys: print('key',k,'up')
        held=set(); keys=set(); print(r.choice(['reboot','power'])); print('wait 100\nexpect playing 0\ntap PLAY')
    print('wait',r.choice([1,5,20,60,200,900]))
print('expect peak_db_max 0\nshot fuzz%s.png'%sys.argv[1])
