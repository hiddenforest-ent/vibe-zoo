# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# Tusk's six poses, 240x240 each, side by side on a see-through ground
import numpy as np
src=open('psy.py').read(); exec(src[:src.index("if __name__=='__main__':")])
base=ele()
def trunk(p):
    path='M%d %d Q%d %d %d %d Q%d %d %d %d'%p; a,b,c,d,e=[(p[i],p[i+1]) for i in range(0,10,2)]; s=L(path,K,21); pts=[]
    bez=lambda p0,p1,p2,t: tuple((1-t)**2*x+2*(1-t)*t*y+t*t*z for x,y,z in zip(p0,p1,p2))
    for t in range(15): pts.append(bez(a,b,c,t/14))
    for t in range(1,15): pts.append(bez(c,d,e,t/14))
    for i,(x,y) in enumerate(pts): s+=C(x,y,8,(['#ff4fb8','#ffe52e','#2fe0b0','#b14cff'])[(i//3)%4])
    return s
down=(120,86,120,106,102,118,84,132,94,148); up=(120,86,122,116,98,114,66,108,72,74); mid=(120,86,121,108,108,120,96,132,110,148)
t0=trunk(down); assert t0 in base
def head(tr,closed=0):
    s=base.replace(t0,trunk(tr))
    if closed:
        for x,d in((106,1),(134,-1)):
            e=heye(x,71,11,b='#00a7ff',d=d); assert e in s
            s=s.replace(e,C(x,71,11,'#8a2be0',ST)+L(f'M{x-8} 72Q{x} 80 {x+8} 72',K,3))
        s=s.replace(third(120,51,.95),L('M111 51Q120 57 129 51',K,3))
    return s
Lu=('M104 118 L74 126 L60 116',(56,113)); Ru=('M136 118 L166 126 L180 116',(184,113))
Ld=('M104 118 L78 128 L88 146',(89,149)); Rd=('M136 118 L162 128 L152 146',(151,149))
Lh=('M104 118 L62 128 L40 90',(38,84)); Rh=('M136 118 L178 128 L200 90',(202,84))
Ls=('M104 118 L84 134 L96 148',(99,150)); Rs=('M136 118 L156 134 L144 148',(141,150))
prop=swirltee(['#0fc9b0','#ffe52e','#2b7bff'])+L('M108 110Q124 144 137 110',K,8)+L('M108 110Q124 144 137 110','#ffd42e',4.5)+C(124,133,6.5,'#ffd42e',ST)+piano2()
def fig(a,b,tr,closed=0):
    bd=body('#0fc9b0','#2b1a8a','#ffe52e','#b14cff',[],stand)
    hands=lambda arm: limb(arm[0],'#0fc9b0',10)+C(*arm[1],7,'#b14cff','stroke="%s" stroke-width="2.5"'%K)
    return rast(hands(a)+hands(b)+bd+prop+head(tr,closed)+''.join(C(*x[1],7,'#b14cff','stroke="%s" stroke-width="2.5"'%K) for x in(a,b) if x[1][1]>140))
P6=[fig(Lu,Ru,down),fig(Ld,Ru,mid),fig(Lu,Rd,down),fig(Lh,Rh,up),fig(Ld,Rd,down),fig(Ls,Rs,down,1)]
W=Image.new('RGBA',(1440,240))
for i,p in enumerate(P6): W.paste(p,(i*240,0))
a=np.array(W); a[...,3]=np.where(a[...,3]>127,255,0); a[a[...,3]==0]=0
Image.fromarray(a).quantize(64,method=2,dither=0).save('tusk.png')
bg=Image.new('RGBA',W.size,'#2fe0b0'); bg.alpha_composite(Image.open('tusk.png').convert('RGBA')); bg.save('tusk_chk.png')
