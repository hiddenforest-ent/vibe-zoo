# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# every sound and every drum, the browser's engine against this one: how loud, and how the loudness is spread from low to high
from eng import *
B=[20,120,400,1200,3500,8000,20000]
def bands(x):
    X=(np.abs(np.fft.rfft(x*np.hanning(x.shape[1])))**2).sum(0); f=np.fft.rfftfreq(x.shape[1],1/44100); return np.array([X[(f>=a)&(f<b)].sum()+1e-9 for a,b in zip(B,B[1:])])
def name(e,l,c): 
    e.x.hp_patch_name.restype=C.c_char_p; return e.x.hp_patch_name(l,c).decode()
def both(f,l,k,seeds=3):
    out=[]
    for lib in('e_orig','e_FM1'):
        s=0; n=''
        for seed in range(seeds):
            e=E(lib,seed+1); x=e.x
            for i in range(f): x.hp_turn(2,1,0)
            x.hp_button(l,1); [x.hp_turn(1,1,0) for i in range(k)]; x.hp_button(l,0); e.run(1.6)
            if not l: x.hp_turn(6,-60,0)      # drums dry: the reverb's tail goes silent under about -70 dB here, which would be all this saw
            for key in((2,9) if l else range(16)):
                x.hp_key(key,1); a=e.run(.5); x.hp_key(key,0); b=e.run(.5 if l else .2); a=np.concatenate([a,b],1); 
                if l: s=s+bands(a)
                else: out.append((lib,key,bands(a)))
            n=name(e,l,e.d()[18+l])
        if l: out.append((lib,n,s))
    return out
if __name__=='__main__':
    bad=0; l=int(sys.argv[1]); print('layer',l)
    for f in range(7):
        for k in range(4 if l else (4 if f==3 else 2)):
            r=both(f,l,k)
            if l: r=[(r[0][1],r[0][2],r[1][2],r[1][1])]
            else: r=[('%s drum %d'%('',q),sum(z[2] for z in r if z[0]=='e_orig' and z[1]==q),sum(z[2] for z in r if z[0]=='e_FM1' and z[1]==q),'') for q in range(16)]
            for n,o,w,n2 in r:
                t=10*np.log10(w.sum()/o.sum()); big=o>o.max()*10**-2.5; db=np.where(big,10*np.log10(w/o),0)
                if abs(t)>1 or abs(db).max()>2.5: bad+=1; print(' animal',f,'sound',k,n,n2 if n2!=n else '','level %+.1f dB'%t,'bands',np.round(db,1))
    print('layer',l,'apart by more than 1 dB, or 2.5 dB in a band:',bad)
