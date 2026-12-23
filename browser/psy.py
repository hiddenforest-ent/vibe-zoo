# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
import re, numpy as np, math, io, cairosvg
from scipy.ndimage import distance_transform_edt
from PIL import Image, ImageDraw, ImageFont
src=open('animals.py').read(); exec(src[:src.index("stand=[")])
def rings(x,y,rx,ry,cs,e=''):
    n=len(cs); return ''.join(E(x,y,rx*(n-i)/n,ry*(n-i)/n,c,ST if i==0 else e) for i,c in enumerate(cs))
def spiral(x,y,r,c,w,turns=2.2,ph=0,d=1):
    p=[(x+r*t/40*math.cos(d*t/40*turns*2*math.pi+ph),y+r*t/40*math.sin(d*t/40*turns*2*math.pi+ph)) for t in range(41)]
    return L('M'+'L'.join(f'{a:.1f} {b:.1f}' for a,b in p),c,w)
def heye(x,y,r=13,a='#fff',b='#ff2fa0',c=K,d=1): return C(x,y,r,a,ST)+spiral(x,y,r-2,b,3,2,0,d)+C(x,y,3.2,c)
def third(x,y,s=1): return P(f'M{x-11*s} {y}Q{x} {y-10*s} {x+11*s} {y}Q{x} {y+10*s} {x-11*s} {y}Z','#fff',ST)+C(x,y,5*s,'#00d5c8')+C(x,y,2.4*s,K)
def drips(x0,x1,y,c,seed=0):
    n=int((x1-x0)/9); s=''
    for i in range(n+1):
        h=6+((i*7+seed)%5)*4; s+=L(f'M{x0+i*9} {y}v{h}',K,9)
    for i in range(n+1):
        h=6+((i*7+seed)%5)*4; s+=L(f'M{x0+i*9} {y-4}v{h+4}',c,5.5)
    return s
RB=['#ff2f6d','#ff8a1f','#ffe52e','#33e08a','#22b8ff','#8a4bff']
def lion():
    s=''.join(C(120+48*math.cos(a*math.pi/8),72+43*math.sin(a*math.pi/8),15,RB[a%6],ST) for a in range(16))
    for i,c in enumerate(['#ff2f6d','#ff8a1f','#ffe52e','#33e08a','#22b8ff','#8a4bff']):
        r=52-i*4.3; pts=[(120+(r+2.6*math.sin(8*t+i))*math.cos(t),72+(r*.93+2.6*math.sin(8*t+i))*math.sin(t)) for t in [k*math.pi/48 for k in range(96)]]
        s+=P('M'+'L'.join(f'{a:.1f} {b:.1f}' for a,b in pts)+'Z',c)
    s+=L('M160 20 L147 44','#fff',5)+''.join(L(f'M{148+d} {40+d*.55}l-5 11','#fff',3) for d in(-6,-1,4,9))
    s+=E(120,80,30,29,'#ff9ad5',ST)+heye(107,73,12)+heye(133,73,12,d=-1)+E(120,95,17,12,'#ffe52e',ST)+P('M113 87h14l-7 8Z','#8a1fb0',ST)+P('M109 97Q120 110 131 97Z','#8a1fb0',ST)+third(120,56,.8)
    return s
def ele():
    g='#b14cff'
    s=''
    for k in(-1,1):
        cx=120+k*49
        s+=rings(cx,70,24,34,['#ff4fb8','#ff9a2e','#ffe52e','#2fe0b0','#2b7bff'])
    s+=E(120,72,32,34,g,ST)+third(120,51,.95)+heye(106,71,11,b='#00a7ff')+heye(134,71,11,b='#00a7ff',d=-1)
    s+=P('M136 90l13 9 -17 1Z','#fff',ST)
    path='M120 86 Q120 106 102 118 Q84 132 94 148'; s+=L(path,K,21)
    pts=[]
    def bez(p0,p1,p2,t): return tuple((1-t)**2*a+2*(1-t)*t*b+t*t*c for a,b,c in zip(p0,p1,p2))
    for t in range(15): pts.append(bez((120,86),(120,106),(102,118),t/14))
    for t in range(1,15): pts.append(bez((102,118),(84,132),(94,148),t/14))
    for i,(x,y) in enumerate(pts): s+=C(x,y,8,(['#ff4fb8','#ffe52e','#2fe0b0',g])[(i//3)%4])
    return s
def gir():
    y='#ffe52e';b='#ff3fa4'
    pts=[(121+9*math.sin((yy-62)/11),yy) for yy in range(62,130,2)]
    d='M'+'L'.join(f'{a:.1f} {c}' for a,c in pts); s=L(d,K,28)+L(d,y,23)
    for i,(a,c) in enumerate(pts):
        if i%6==2: s+=C(a-4+(i%4)*2,c,5.5,['#ff3fa4','#19c9d4','#8a4bff'][(i//6)%3])+C(a-4+(i%4)*2,c,2.3,'#fff')
    s+=L('M112 32V18M130 32V18',K,7)+L('M112 32V18M130 32V18',y,3)+C(112,15,6,'#19c9d4',ST)+C(130,15,6,'#19c9d4',ST)
    s+=P('M98 40l-18 -7 6 14ZM144 40l18 -7 -6 14Z',b,ST)+P('M96 44Q96 26 121 26Q146 26 146 44L142 66Q140 80 121 80Q102 80 100 66Z',y,ST)
    s+=E(121,70,19,12,'#ff9ad5',ST)+C(114,67,2.2,K)+C(128,67,2.2,K)+L('M112 75q9 4 17 -2',K,3)
    for x,dd in((108,1),(135,-1)): s+=rings(x,51,13,12,['#1a1030','#ff3fa4','#ff9a2e','#ffe52e','#19c9d4'],'')
    s+=L('M119 49h5',K,4)
    for i,c in enumerate(['#8a4bff','#19c9d4','#ff3fa4','#ff9a2e']): s+=P(f'M{94+i*2} 40Q{96+i*2} {19+i*4} 114 {23+i*4}Q128 {13+i*4} {146-i*2} {26+i*3}Q150 34 {146-i*2} 41Q138 {32} 132 38Q124 31 118 39Q110 32 {94+i*2} 40Z',c,ST if i==0 else '')
    return s
def hump(): return P('M128 150Q134 108 160 110Q184 114 178 158Z','#00c9b7',ST)+spiral(159,136,17,'#ffe52e',4,2.3)+P('M150 112Q152 96 164 96Q176 97 177 112Z','#ff2f6d',ST)+L('M145 113Q163 107 182 114',K,8)+L('M145 113Q163 107 182 114','#ffe52e',4)
def cam():
    c='#00c9b7'
    s=P('M108 126L108 86H132L134 126Z',c,ST)+P('M92 58l-13 5 11 9ZM148 58l13 5 -11 9Z','#ff2f6d',ST)+E(120,66,29,26,c,ST)
    for x,dd in((107,1),(133,-1)): s+=heye(x,64,11,'#ffe52e','#7a1fff',d=dd)+P(f'M{x-11.5} 63A11.5 11.5 0 0 1 {x+11.5} 63Z','#ff7ad9',ST)
    s+=E(122,89,27,17,'#ff9a2e',ST)+E(113,81,2.5,3.5,K)+E(130,81,2.5,3.5,K)+L('M102 92Q122 103 143 90',K,3)+R(114,96,8,10,'#fff',1,ST)+R(123,96,8,9,'#fff',1,ST)
    hat='M94 48Q96 18 120 18Q144 18 146 48Z'
    s+=f'<clipPath id="h"><path d="{hat}"/></clipPath><g clip-path="url(#h)">'+''.join(R(80,16+i*6,80,6,cc) for i,cc in enumerate(['#8a4bff','#ff2f6d','#ff9a2e','#ffe52e','#33e08a','#22b8ff']))+'</g>'+P(hat,'none',ST)+third(120,33,.85)
    return s+P('M82 54Q120 36 158 54L152 42Q120 28 88 42Z','#ff2f6d',ST)
def coil():
    s=''
    for y,rx,ry in((197,48,13),(184,38,11)):
        s+=E(120,y,rx,ry,'#101014',ST)+L(f'M{120-rx+7} {y+2}Q120 {y+ry+3} {120+rx-7} {y+2}','#ff2038',2.5)
    s+=limb('M160 194Q196 196 190 160Q186 140 178 128','#b7ff1f',11)
    b='M118 182Q86 162 112 142Q142 128 121 100'
    s+=L(b,'#ff2038',33)+L(b,K,29)+L(b,'#101014',25)
    s+=L('M104 173l14 -10M97 160l17 -4M106 145l13 11M117 137l12 9M125 124l9 5','#b7ff1f',2.5)
    return s+R(106,96,29,13,'#101014',5,'stroke="#ff2038" stroke-width="2.5"')+L('M186 140L170 92',K,10)+L('M186 140L170 92','#ff2038',6)+L('M186 140L170 92','#fff',2)
def snake():
    g='#b7ff1f'
    s=P('M84 74Q82 42 120 40Q158 42 156 74Q154 104 120 106Q86 104 84 74Z',g,ST)
    s+=''.join(P(f'M{x} {y}l7 -7 7 7 -7 7Z',c,ST) for x,y,c in((113,48,'#ff2038'),(97,54,'#101014'),(129,54,'#101014')))
    s+=P('M92 86Q120 100 148 86Q142 104 120 105Q98 104 92 86Z','#fff')+L('M94 87Q120 98 146 87',K,3)+C(114,82,2,K)+C(126,82,2,K)
    s+=L('M124 94v16q0 8 -7 8q-7 0 -6 -6M124 110q1 8 8 8',K,7)+L('M124 94v16q0 8 -7 8q-7 0 -6 -6M124 110q1 8 8 8','#ff2fa0',3.5)
    for x,dd in((103,1),(137,-1)): s+=E(x,69,13,10,'#101014',ST)+spiral(x,69,8.5,'#ff2038',2.5,2,0,dd)
    return s+L('M116 68h8',K,3.5)
def frog():
    g='#39f06a'
    s=''
    for x,dd in((97,1),(143,-1)): s+=C(x,48,21,g,ST)
    s+=E(120,82,45,29,g,ST)+''.join(rings(x,y,r,r*.8,['#ff4fd8','#ffe52e','#7a1fff']) for x,y,r in((84,73,6),(157,75,6),(120,62,6)))
    s+=C(97,47,17,'#fff',ST)+spiral(97,47,15,'#ff2fa0',4,2.6)+C(97,47,3.5,K)+C(143,47,17,'#ffe52e',ST)+spiral(143,47,15,'#2b4bff',4,2.6,0,-1)+C(143,47,3.5,K)
    s+=P('M82 82Q120 99 158 82Q153 109 120 110Q87 109 82 82Z','#5a0a6e',ST)
    t='M120 101Q122 122 134 128Q152 134 150 118Q146 106 137 113'
    return s+L(t,K,17)+L(t,'#ff4fa8',12)+L(t,'#ffb0dc',3)+C(114,74,2,K)+C(126,74,2,K)
def swirltee(cols):
    s='<clipPath id="t"><path d="M102 113 Q120 105 138 113 L134 157 L106 157Z"/></clipPath><g clip-path="url(#t)">'+C(120,134,40,cols[0])
    for i in range(12):
        a=i*math.pi/6; pts=[(120+r*math.cos(a+r/14),134+r*math.sin(a+r/14)) for r in range(0,42,3)]+[(120+r*math.cos(a+math.pi/6+r/14),134+r*math.sin(a+math.pi/6+r/14)) for r in range(39,-1,-3)]
        s+=P('M'+'L'.join(f'{x:.1f} {y:.1f}' for x,y in pts)+'Z',cols[i%len(cols)])
    return s+'</g>'+P('M102 113 Q120 105 138 113 L134 157 L106 157Z','none',ST)
def shirt(): return ''.join(rings(x,y,6,6,['#ffe52e','#ff2f6d','#fff']) for x,y in((109,119),(129,124),(112,136),(130,141),(117,151)))
def piano2(): return drips(78,164,172,'#ff4fb8',3)+piano().replace('#c23b3b','#ff4fb8')
Y,X=np.mgrid[0:240,0:240].astype(float)
def hexa(c): return np.array([int(c[i:i+2],16) for i in(1,3,5)],np.uint8)
PH=0;BO=0
def paint(idx,cols): return np.array([hexa(c) for c in cols])[np.floor(idx-PH*len(cols)+1e-6).astype(int)%len(cols)]
def pol(cx,cy): return np.hypot(X-cx,Y-cy),np.arctan2(Y-cy,X-cx)
def b_lion():
    r,t=pol(120,80); a=paint(t/(2*np.pi)*18+r/34+.5*np.sin(r/13),['#5a0fb8','#ff2fa0','#ff8a1f','#2a0a6e','#00b8d9','#ffe52e'])
    z=np.maximum(Y-164,0)+9; u=(X-120)/z*1.7+.5*np.sin(z/7); v=60/z*2.2
    f=paint((np.floor(u)+np.floor(v))%4,['#ff2fa0','#ffe52e','#00c9ff','#5a0fb8']); return np.where((Y>164)[...,None],f,a)
def b_ele():
    w=Y+10*np.sin(X/23)+6*np.sin(X/11+Y/30); a=paint(w/13,['#ff5a1f','#ff9a2e','#ffd42e','#ff4fa0','#c42bd6','#6a1fd0'])
    r,t=pol(186,66); a=np.where((r<42+3*np.sin(t*9))[...,None],paint(r/7,['#fff27a','#ff5a1f']),a)
    h=np.array([0]*240)
    for x0,x1,hh in((0,30,84),(30,58,112),(58,84,70),(150,176,82),(176,208,118),(208,240,92)): h[x0:x1]=hh
    xs=np.clip((X+7*np.sin(Y/12)).astype(int),0,239); m=(Y>206-h[xs])&(Y<240); win=(((xs%14)<6)&((Y%16)<8))
    a=np.where(m[...,None],np.where(win[...,None],hexa('#2fe0b0'),hexa('#3a0f78')),a); return a
def b_gir():
    r,t=pol(121,96); u=np.log(r+2)*5+t/np.pi*2-PH*4; v=t/(2*np.pi)*20+.7*np.sin(np.log(r+2)*4)
    q=(np.floor(u)+np.floor(v))%2; return np.where((q==0)[...,None],hexa('#07353f'),paint(u+PH*4,['#19c9d4','#ff9a2e','#ff3fa4','#19c9d4']))
def b_cam():
    f=sum(np.exp(-((X-x+8*np.sin(Y/17))**2+(Y-y)**2)/(2*s*s)) for x,y,s in((36,60,26),(205,46,30),(214,140,26),(24,158,24),(120,10,28),(120,190,40)))
    return paint(f*9+Y/60,['#0f3fd6','#00a7ff','#2ff0d0','#ffe52e','#ff9a2e','#ff4fa0','#a02bff'])
def b_snk():
    r,t=pol(120,96); q=r/15+t/(2*np.pi)*2+.35*np.sin(6*t)-PH*6; s=np.floor(q%2)
    a=np.where((s==0)[...,None],hexa('#08080b'),hexa('#e9e9ee')); k=np.floor(q/2)%3==1
    return np.where(((s==1)&k)[...,None],hexa('#ff2038'),a)
def b_frg():
    f=3*np.sin(X/26+np.sin(Y/19))+3*np.sin(Y/21+1.4*np.sin(X/33))+2*np.sin((X+Y)/29); return paint(f*1.35+20,['#ff2fd0','#7a1fff','#2b4bff','#00d5ff','#39f06a','#ffe52e','#ff7a1f'])
def rast(s): return Image.open(io.BytesIO(cairosvg.svg2png(f'<svg xmlns="http://www.w3.org/2000/svg" width="240" height="240" shape-rendering="crispEdges">{s}</svg>'.encode()))).convert('RGBA')
def F(z): return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',z)
CH={}
def psy(name,groove,bg,head,b,prop,acc,vals,beat,halo,back='',front=''):
    if name not in CH: CH[name]=np.array(rast(back+(body(*b) if b else '')+prop+head()+front))
    ch=np.roll(CH[name],BO,0); m=ch[...,3]>127
    a=bg().copy(); d=distance_transform_edt(~m)+1.8*np.sin(X/9)+1.8*np.sin(Y/8)
    n=len(halo); w=5.5; ring=(d<n*w)&~m
    a[ring]=paint(np.clip(d,0,n*w-.1)/w,halo)[ring]; a[m]=ch[...,:3][m]
    im=Image.fromarray(a.astype(np.uint8)); im.paste(rast(R(0,214,240,26,'#0e0b14')+''.join(R(2+i*48,216,44,22,LC[i] if v else '#2b2636',3) for i,v in enumerate(vals))+R(188,6,47,16,'#0e0b14',8)+''.join(C(196+i*10.5,14,4.2 if i==beat else 3,acc if i==beat else '#8d86a0') for i in range(4))),(0,0),rast(R(0,214,240,26,'#000')+R(188,6,47,16,'#000',8)))
    t=Image.new('RGBA',(200,44)); dd=ImageDraw.Draw(t); dd.fontmode='1'; dd.text((6,4),name,font=F(18),fill=acc,stroke_width=3,stroke_fill=K); dd.text((6,31),groove,font=F(9),fill='#fff',stroke_width=2,stroke_fill=K)
    tt=np.array(t); o=np.zeros_like(tt)
    for x in range(200):
        k=int(round(2.6*math.sin(x/9))); c=np.zeros_like(tt[:,x]); c[4:32]=tt[0:28,x]; o[:30,x]=np.roll(c,k,0)[:30]; o[29:,x]=np.where(tt[29:,x,3:]>0,tt[29:,x],o[29:,x])
    o=Image.fromarray(o); im.paste(o,(2,0),o)
    dr=ImageDraw.Draw(im); dr.fontmode='1'
    for i,lab in enumerate(('DRUM','BASS','CHRD','LEAD','CNDY')):
        v=vals[i]; dr.text((24+i*48,217),lab,font=F(9),fill=K if v else '#7d758c',anchor='ma'); q={.5:1,1:2,2:4}.get(v,0)
        for k in range(q): dr.rectangle((24+i*48-q*4+k*8,230,24+i*48-q*4+k*8+5,234),fill=K)
    return im
a=src.index("stand=["); exec(src[a:src.index("S=[")])
def cast(bt=None):
    global S
    B=(lambda d: d if bt is None else bt)
    S=[
    psy('LEROY','MIRROR LAKE 118',b_lion,lion,('#fff6e8','#fff6e8','#ff2fa0','#ff9ad5',[('M104 118 L84 134 L92 152',(94,154)),('M136 118 L176 122 L200 86',(202,80))],wide,1),swirltee(['#fff6e8','#ff8a1f','#fff6e8','#ff2fa0'])+C(120,136,6,'#ffe52e',ST),'#ffe52e',(1,0,0,0,0),B(0),['#fff27a','#ff8a1f','#ff2fa0','#5a0fb8'],back=limb('M106 154Q66 166 64 138','#ff9ad5',5)+C(64,134,9,'#22b8ff',ST)),
    psy('TUSK','FRONT PORCH 124',b_ele,ele,('#0fc9b0','#2b1a8a','#ffe52e','#b14cff',[('M104 118 L74 126 L60 116',(56,113)),('M136 118 L166 126 L180 116',(184,113))],stand),swirltee(['#0fc9b0','#ffe52e','#2b7bff'])+L('M108 110Q124 144 137 110',K,8)+L('M108 110Q124 144 137 110','#ffd42e',4.5)+C(124,133,6.5,'#ffd42e',ST)+piano2(),'#ffe52e',(1,1,0,0,0),B(1),['#2fe0b0','#2b7bff','#6a1fd0','#ff4fa0']),
    psy('STRETCH','BACK ROOM 114',b_gir,gir,('#2a1450','#ff5a1f','#ffe52e','#ffe52e',[('M104 118 L86 138 L104 151',(106,152)),('M136 118 L160 126 L176 116',(178,115))],kick),'','#ffe52e',(2,1,2,0,0),B(2),['#ff3fa4','#ff9a2e','#ffe52e','#07353f'],front=P('M101 112L112 108L118 128ZM139 112L130 108L124 128Z','#8a4bff',ST)+bass().replace('#e8503a','#ff3fa4')+C(106,152,7,'#ffe52e',ST)+C(178,115,7,'#ffe52e',ST)),
    psy('HUMPHREY','POOL RULES 127',b_cam,cam,('#8a4bff','#ff2f6d','#ffe52e','#00c9b7',[('M104 118 L82 126 L70 108',(68,106)),('M136 118 L160 132 L148 146',(145,147))],wide),shirt(),'#ff9a2e',(1,.5,2,1,0),B(3),['#fff27a','#ff4fa0','#a02bff','#0f3fd6'],back=hump(),front=drink()),
    psy('SSSVEN','CONCRETE 136',b_snk,snake,None,coil(),'#ff2038',(.5,.5,0,2,2),B(0),['#08080b','#b7ff1f','#08080b','#ff2038']),
    psy('SQUELCH','WET PAINT 128',b_frg,frog,('#7a1fff','#ff7a1f','#39f06a','#39f06a',[('M104 118 L80 114 L64 92',(62,88)),('M136 118 L160 114 L176 92',(178,88))],hop),swirltee(['#ff2fd0','#ffe52e','#00d5ff','#ff7a1f','#39f06a','#7a1fff']),'#39f06a',(1,2,1,2,2),B(1),['#ffe52e','#ff7a1f','#ff2fd0','#7a1fff'])]
    return S
if __name__=='__main__':
    z=2;g=16; W=Image.new('RGB',(3*480+4*g,2*480+3*g),'#1a1722')
    for i,mm in enumerate(cast()): W.paste(mm.resize((480,480),0),(g+(i%3)*(480+g),g+(i//3)*(480+g)))
    W.save('psy.png')

    fr=[]; N=48; Z=1; gg=8
    for f in range(N):
        PH=f/N; p=(f%6)/6; BO=[3,1,-2,-3,-2,1][f%6]
        W=Image.new('RGB',(3*240+4*gg,2*240+3*gg),'#1a1722')
        for i,mm in enumerate(cast((f//6)%4)): W.paste(mm,(gg+(i%3)*(240+gg),gg+(i//3)*(240+gg)))
        fr.append(W.quantize(128,dither=0))
    fr[0].save('psy.gif',save_all=True,append_images=fr[1:],duration=80,loop=0,optimize=False)
