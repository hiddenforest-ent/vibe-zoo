# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
# Six poses each for the other five animals (rest, left, right, hands up, build, asleep): 240x240, side by side on a see-through ground
import numpy as np
src2=open('psy.py').read(); exec(src2[:src2.index("if __name__=='__main__':")])
G=lambda s,dx=0,dy=0,rot=0,cx=120,cy=110: f'<g transform="translate({dx} {dy}) rotate({rot} {cx} {cy})">{s}</g>' if dx or dy or rot else s
def lids(eyes,col): return ''.join(E(x,y,rx+.5,ry+.5,col,ST)+L(f'M{x-rx*.7:.0f} {y+1}Q{x} {y+ry*.7:.0f} {x+rx*.7:.0f} {y+1}',K,3) for x,y,rx,ry in eyes)
def shut3(x,y,s,col): return E(x,y,12*s,9*s,col)+L(f'M{x-9*s} {y}Q{x} {y+6*s} {x+9*s} {y}',K,3)
A={}  # hands: left up, right up, left down, right down, left high, right high, left in, right in
LU=('M104 118 L74 126 L60 104',(57,99)); RU=('M136 118 L166 126 L180 104',(183,99)); LD=('M104 118 L78 128 L82 152',(82,156)); RD=('M136 118 L162 128 L158 152',(158,156))
LH=('M104 118 L62 116 L44 80',(41,73)); RH=('M136 118 L178 116 L196 80',(199,73)); LI=('M104 118 L84 136 L98 148',(101,150)); RI=('M136 118 L156 136 L142 148',(139,150))
squat=[('M112 156 L92 176 L96 198',(92,200)),('M128 156 L148 176 L144 198',(148,200))]
lean=[('M112 156 L100 178 L92 198',(90,200)),('M128 156 L132 178 L134 198',(136,200))]
def dress(top,leg,shoe,skin,arms,legs,flare,prop,back='',front=''): return back+body(top,leg,shoe,skin,arms,legs,flare)+prop+front
def leroy(i):
    cfg=[(((LD[0],LD[1])),('M136 118 L176 122 L200 86',(202,80)),wide,0,0,0),(LU,RD,lean,-3,0,-7),(LD,RU,wide,3,0,7),(LH,RH,wide,0,-3,0),(LI,RI,squat,0,6,0),(LD,RD,stand,0,4,10)][i]
    a,b,l,dx,dy,ro=cfg; tail=limb(['M106 154Q66 166 64 138','M106 154Q60 160 74 130','M106 154Q70 176 54 150','M106 154Q56 150 50 118','M106 154Q70 160 78 146','M106 154Q80 176 60 180'][i],'#ff9ad5',5); tx,ty=[(64,134),(76,126),(52,146),(50,114),(80,142),(56,180)][i]
    h=lion(); h+= lids([(107,73,12,12),(133,73,12,12)],'#ff9ad5')+shut3(120,56,.8,'#ff9ad5') if i==5 else ''
    return dress('#fff6e8','#fff6e8','#ff2fa0','#ff9ad5',[a,b],l,1,swirltee(['#fff6e8','#ff8a1f','#fff6e8','#ff2fa0'])+C(120,136,6,'#ffe52e',ST),tail+C(tx,ty,9,'#22b8ff',ST))+G(h,dx,dy,ro)
def stretch(i):
    l=[kick,lean,wide,hop,squat,stand][i]; dx,dy,ro=[(0,0,0),(-2,0,-9),(2,0,9),(0,-3,-14),(0,7,5),(0,6,16)][i]; sx,sy=[(106,152),(103,144),(108,160),(106,150),(104,156),(106,152)][i]; br=[0,-4,4,-14,6,8][i]
    strum=[('M104 118 L86 138 L104 151',(106,152)),('M104 118 L84 132 L101 143',(103,144)),('M104 118 L86 142 L106 159',(108,160)),LH,('M104 118 L84 140 L102 155',(104,156)),('M104 118 L86 138 L104 151',(106,152))][i]
    nk=('M136 118 L160 126 L176 116',(178,115)); h=gir(); 
    if i==5: h+=lids([(108,51,13,12),(135,51,13,12)],'#ffe52e')
    fr=P('M101 112L112 108L118 128ZM139 112L130 108L124 128Z','#8a4bff',ST)+G(bass().replace('#e8503a','#ff3fa4')+C(178,115,7,'#ffe52e',ST),0,0,br,120,140)+(C(sx,sy,7,'#ffe52e',ST) if i!=3 else '')
    b=body('#2a1450','#ff5a1f','#ffe52e','#ffe52e',[strum,nk],l,0)
    return b+G(h,dx,dy,ro)+fr
def humphrey(i):
    cup=('M104 118 L82 126 L70 108',(68,106)); hi=('M104 118 L78 112 L70 74',(68,70)); dn=('M104 118 L78 132 L70 126',(68,124))
    a,b,l,dx,dy,ro=[(cup,('M136 118 L160 132 L148 146',(145,147)),wide,0,0,0),(cup,RU,lean,-3,0,-6),(dn,RD,wide,3,0,6),(hi,RH,wide,0,-3,0),(dn,RI,squat,0,6,0),(dn,RD,stand,0,5,8)][i]
    cy={cup:0,hi:-36,dn:18}[a]; h=cam()
    if i==5: h+=lids([(107,64,11,11),(133,64,11,11)],'#ff7ad9')+shut3(120,33,.85,'#ffe52e')
    return hump()+body('#8a4bff','#ff2f6d','#ffe52e','#00c9b7',[a,b],l,1)+shirt()+G(h,dx,dy,ro)+G(drink(),0,cy)+C(a[1][0],a[1][1],7,'#00c9b7',ST)
def sssven(i):
    dx,dy,ro=[(0,0,0),(-12,2,-10),(12,2,10),(0,-10,0),(0,14,0),(2,20,12)][i]; c=coil(); stick=L('M186 140L170 92',K,10)+L('M186 140L170 92','#ff2038',6)+L('M186 140L170 92','#fff',2); assert stick in c
    st2=[0,-22,24,-8,40,86][i]; c=c.replace(stick,G(stick,0,0,st2,186,140)); neck=c.index(L('M118 182Q86 162 112 142Q142 128 121 100','#ff2038',33))
    b=f'M118 182Q{86+dx*.4:.0f} {162+dy*.4:.0f} {112+dx*.5:.0f} {142+dy*.5:.0f}Q{142+dx*.8:.0f} {128+dy*.8:.0f} {121+dx} {100+dy}'
    c=c.replace('M118 182Q86 162 112 142Q142 128 121 100',b); col=R(106,96,29,13,'#101014',5,'stroke="#ff2038" stroke-width="2.5"'); assert col in c; c=c.replace(col,G(col,dx,dy))
    sc=L('M104 173l14 -10M97 160l17 -4M106 145l13 11M117 137l12 9M125 124l9 5','#b7ff1f',2.5); assert sc in c; c=c.replace(sc,G(sc,dx*.5,dy*.5))
    h=snake(); 
    if i==3: h+=''.join(E(x,69,13,10,'#101014',ST)+C(x,69,6,'#ff2038')+C(x,69,2.5,'#fff') for x in(103,137))
    if i==5: h+=lids([(103,69,13,10),(137,69,13,10)],'#101014').replace(f'stroke="{K}" stroke-width="3" stroke-linecap','stroke="#ff2038" stroke-width="3" stroke-linecap')
    return c+G(h,dx,dy,ro)
def squelch(i):
    a,b,l,dx,dy,ro=[(('M104 118 L80 114 L64 92',(62,88)),('M136 118 L160 114 L176 92',(178,88)),hop,0,0,0),(LU,RD,hop,-3,2,-7),(LD,RU,hop,3,2,7),(LH,RH,[('M112 154 L92 176 L78 200',(74,203)),('M128 154 L148 176 L162 200',(166,203))],0,-6,0),(LI,RI,squat,0,8,0),(LD,RD,hop,0,8,-8)][i]
    h=frog()
    if i==5: h+=lids([(97,47,17,17),(143,47,17,17)],'#39f06a')
    return dress('#7a1fff','#ff7a1f','#39f06a','#39f06a',[a,b],l,0,swirltee(['#ff2fd0','#ffe52e','#00d5ff','#ff7a1f','#39f06a','#7a1fff']))+G(h,dx,dy,ro)
def conga(x,c,h=0): return P(f'M{x-19} {165+h}Q{x-24} {188+h/2} {x-14} 214H{x+14}Q{x+24} {188+h/2} {x+19} {165+h}Z',c[0],ST)+P(f'M{x-21} {180+h}Q{x} {187+h} {x+21} {180+h}L{x+19} {194+h*.7:.0f}Q{x} {201+h*.7:.0f} {x-19} {194+h*.7:.0f}Z',c[1])+E(x,165+h,21,8,'#fff6e8',ST)+E(x,165+h,12,4,c[2])
def hibiscus(x,y,r,a,b): return ''.join(C(x+r*.8*math.cos(k*2*math.pi/5-1.57),y+r*.8*math.sin(k*2*math.pi/5-1.57),r*.62,a) for k in range(5))+C(x,y,r*.4,b)
def loud(): return ('<clipPath id="lo"><path d="M101 112 Q120 104 139 112 L135 158 L105 158Z"/></clipPath><g clip-path="url(#lo)">'+hibiscus(106,121,9,'#ff2f6d','#ffe52e')+hibiscus(134,126,9,'#ffe52e','#ff2f6d')+hibiscus(112,143,9,'#ffe52e','#ff2f6d')+hibiscus(132,150,9,'#ff2f6d','#ffe52e')+'</g>'
    +P('M108 109L120 128L132 109Z','#fff6e8',ST)+P('M106 107L98 116L112 124L118 113ZM134 107L142 116L128 124L122 113Z','#00c2a8',ST)+P('M101 112 Q120 104 139 112 L135 158 L105 158Z','none',ST))
def toucan(open_=0):
    k='#1b1464'; s=''
    for i,(a,l,c) in enumerate(((-34,28,'#ff2f6d'),(-14,34,'#ffe52e'),(8,30,'#00c2a8'))): s+=G(P(f'M108 40Q100 {40-l} 114 {34-l}Q124 {44-l} 118 40Z',c,ST),0,0,a,113,42)
    s+=P('M80 78Q76 34 116 34Q152 34 150 72Q150 112 116 114Q84 112 80 78Z',k,ST)+P('M88 88Q92 72 112 76Q134 80 136 96Q130 112 114 112Q94 110 88 88Z','#fff6e8')
    lo='M118 84Q160 84 182 104Q190 118 180 122Q160 106 122 102Z'; up='M114 62Q150 42 178 62Q200 82 188 118Q180 108 168 100Q146 90 116 90Z'
    j=G(P(lo,'#ff2f6d',ST),0,0,13 if open_ else 0,120,90)
    s+=j+'<clipPath id="bk"><path d="'+up+'"/></clipPath>'+P(up,'#ff9a2e')+'<g clip-path="url(#bk)">'+P('M112 40H146Q138 66 146 100H112Z','#ffe52e')+P('M166 40Q160 70 172 110L200 124V40Z','#ff2f6d')+P('M183 78Q180 100 180 124H200V70Z',k)+'</g>'+P(up,'none',ST)+L('M121 73q6 -3 9 0',K,3)
    s+=C(100,64,16,'#00c2a8',ST)+heye(100,64,12)+C(134,55,12,'#00c2a8',ST)+heye(134,55,9,'#ffe52e','#1b1464',d=-1)
    return s
def toco(i):
    hl,hr=[(158,158),(146,158),(158,146),(74,70),(160,160),(162,162)][i]; xl,xr=(38,202) if i==3 else (84,156)
    a=(f'M104 118 L{56 if i==3 else 76} {118 if i==3 else 134} L{xl} {hl-4}',(xl,hl)); b=(f'M136 118 L{184 if i==3 else 164} {118 if i==3 else 134} L{xr} {hr-4}',(xr,hr))
    dx,dy,ro=[(0,0,0),(-3,2,-8),(3,2,8),(0,-4,-5),(0,7,0),(0,8,12)][i]; h=toucan(i in(3,4))
    if i==5: h+=lids([(100,64,12,12),(134,55,9,9)],'#00c2a8')
    drums=conga(84,('#ff2f6d','#ffe52e','#ff9a2e'))+conga(156,('#00c2a8','#ff9a2e','#ffe52e'))
    arm=lambda q: limb(q[0],'#00c2a8',10)+C(q[1][0],q[1][1],7.5,'#1b1464',ST)
    return body('#00c2a8','#fff6e8','#ff2f6d','#1b1464',[],stand,1)+loud()+drums+arm(a)+arm(b)+G(h,dx,dy,ro,116,104)
import sys
only=sys.argv[2:]
out=sys.argv[1]; al=[]
for n,f in (('stretch',stretch),('humphrey',humphrey),('sssven',sssven),('squelch',squelch),('leroy',leroy),('toco',toco)):
    if only and n not in only: continue
    W=Image.new('RGBA',(1440,240))
    for i in range(6): W.paste(rast(f(i)),(i*240,0))
    a=np.array(W); a[...,3]=np.where(a[...,3]>127,255,0); a[a[...,3]==0]=0
    Image.fromarray(a).quantize(64 if n!='toco' else 16,method=2,dither=0).save(f'{out}/{n}.png'); al.append(Image.fromarray(a))
c=Image.new('RGBA',(1440,240*len(al)),'#5a8f86')
for i,a in enumerate(al): c.alpha_composite(a,(0,i*240))
c.convert('RGB').save('sheets.png')
