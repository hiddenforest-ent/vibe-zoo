# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
import cairosvg, math, io
from PIL import Image, ImageDraw, ImageFont
def R(x,y,w,h,f,r=0,e=''): return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{f}" {e}/>'
def C(x,y,r,f,e=''): return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{f}" {e}/>'
def P(d,f='none',e=''): return f'<path d="{d}" fill="{f}" {e}/>'
def L(d,c,w,e=''): return P(d,'none',f'stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {e}')
K='#14101c'
LC=['#ff6b5e','#ffb02e','#4fd18b','#54b8ff','#d58bff']
def limb(d,c,w): return L(d,K,w+5)+L(d,c,w)
def body(top,leg,shoe,skin,arms,legs,flare=0):
    s=''
    for d,(fx,fy) in legs:
        s+=limb(d,leg,13)
        if flare: s+=P(f'M{fx-7} {fy-20} L{fx+7} {fy-20} L{fx+14} {fy} L{fx-14} {fy}Z',leg,f'stroke="{K}" stroke-width="2.5"')
        s+=R(fx-13,fy-3,26,11,shoe,5,f'stroke="{K}" stroke-width="2.5"')
    s+=P('M101 112 Q120 104 139 112 L135 158 L105 158Z',top,f'stroke="{K}" stroke-width="2.5"')
    for d,(hx,hy) in arms: s+=limb(d,top,10)+C(hx,hy,7,skin,f'stroke="{K}" stroke-width="2.5"')
    return s
ST=f'stroke="{K}" stroke-width="3"'

def E(x,y,rx,ry,f,e=''): return f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" fill="{f}" {e}/>'
def eye(x,y,r=9,dx=2,dy=1,lid=0,col='#fff',p=4.5):
    s=E(x,y,r,r*1.15,'#fff',ST)+C(x+dx,y+dy,p,K)+C(x+dx-1.5,y+dy-2,1.6,'#fff')
    if lid: s+=P(f'M{x-r} {y} A{r} {r*1.15} 0 0 1 {x+r} {y} Z',col,ST)
    return s
def shades(x,y,w,h,g,c='#15131c'): return R(x-g/2-w,y,w,h,c,3,ST)+R(x+g/2,y,w,h,c,3,ST)+L(f'M{x-g/2} {y+3}H{x+g/2}',K,3)+L(f'M{x-g/2-w+4} {y+4}l5 0M{x+g/2+4} {y+4}l5 0','#fff',2)
def lion():
    m=''.join(C(120+46*math.cos(a*math.pi/8),72+41*math.sin(a*math.pi/8),14,'#c4561d',ST) for a in range(16))+E(120,72,49,44,'#c4561d')
    m+=''.join(L(f'M{x} {y}q4 -5 8 0','#8f3a10',2.5) for x,y in((84,50),(104,36),(128,34),(148,50),(78,78),(154,80),(92,102),(142,104)))
    m+=L('M158 22 L146 44','#ffd84d',5)+''.join(L(f'M{147+d} {40+d*.55}l-5 11','#ffd84d',3) for d in(-6,-1,4,9))
    return m+E(120,80,30,29,'#f6b13c',ST)+eye(108,72)+eye(132,72)+E(120,95,17,12,'#ffe6b0',ST)+P('M113 86h14l-7 8Z','#7a2f1a',ST)+L('M110 98Q120 107 130 98',K,3)
def piano():
    return R(72,152,96,14,'#fff',3,ST)+''.join(R(80+i*10,152,5,8,K) for i in range(9))+R(72,164,96,8,'#c23b3b',2,ST)+L('M84 173L78 206M156 173L162 206',K,5)
def ele():
    g='#93a3bd'; 
    s=P('M96 58Q62 34 52 66Q46 104 84 104Q98 100 98 84Z',g,ST)+P('M144 58Q178 34 188 66Q194 104 156 104Q142 100 142 84Z',g,ST)
    s+=P('M90 62Q68 52 64 70Q62 92 86 94Z','#e9a3b4')+P('M150 62Q172 52 176 70Q178 92 154 94Z','#e9a3b4')
    s+=E(120,72,32,34,g,ST)+L('M112 40q-2 -8 4 -10M122 38q2 -8 8 -7',K,3)+eye(107,68,9,2,4)+eye(133,68,9,-2,4)
    s+=P('M108 92l-9 12 14 -4ZM132 92l9 12 -14 -4Z','#fff',ST)
    return s+limb('M120 84 Q120 106 102 118 Q84 132 94 148',g,15)+L('M114 96l12 2M108 107l10 7M95 118l9 8M87 134l11 2','#6d7d98',2.5)
def gir():
    y='#ffcf4a';b='#b5651d'
    s=P('M106 128L110 62H132L136 128Z',y,ST)+''.join(R(x,yy,w,8,b,3) for x,yy,w in((112,76,8),(124,86,8),(111,98,9),(123,108,9),(110,118,8)))
    s+=L('M112 32V18M130 32V18',K,7)+L('M112 32V18M130 32V18',y,3)+C(112,16,5,b,ST)+C(130,16,5,b,ST)
    s+=P('M98 40l-18 -7 6 14ZM144 40l18 -7 -6 14Z',y,ST)+P('M96 44Q96 26 121 26Q146 26 146 44L142 66Q140 80 121 80Q102 80 100 66Z',y,ST)
    s+=E(121,69,19,12,'#ffe9ae',ST)+C(114,66,2.2,K)+C(128,66,2.2,K)+L('M112 74q9 3 17 -2',K,3)
    return s+shades(121,44,20,14,5,'#1f8f98')+P('M94 40Q96 20 114 24Q128 14 146 26Q150 34 146 42Q138 30 132 37Q124 30 118 38Q110 31 94 40Z','#5b2d18',ST)
def hump(): return P('M128 150Q134 108 160 110Q184 114 178 158Z','#d79a55',ST)+P('M150 112Q152 96 164 96Q176 97 177 112Z','#ff7a45',ST)+L('M145 113Q163 107 182 114',K,7)+L('M145 113Q163 107 182 114','#ff7a45',3)
def cam():
    c='#dda35f'
    s=P('M108 126L108 86H132L134 126Z',c,ST)+P('M92 58l-13 5 11 9ZM148 58l13 5 -11 9Z',c,ST)+E(120,66,29,26,c,ST)
    s+=eye(108,62,9,2,3,1,'#b97c3e')+eye(132,62,9,2,3,1,'#b97c3e')
    s+=E(122,88,27,17,'#f0c58c',ST)+E(113,80,2.5,3.5,K)+E(130,80,2.5,3.5,K)+L('M102 91Q122 102 143 89',K,3)+R(114,95,8,10,'#fff',1,ST)+R(123,95,8,9,'#fff',1,ST)
    s+=P('M94 48Q96 20 120 20Q144 20 146 48Z','#ff7a45',ST)+P('M82 54Q120 36 158 54L152 42Q120 28 88 42Z','#ff7a45',ST)
    return s
def coil():
    g='#58c46b'
    s=E(120,196,46,13,'#23232c',ST)+E(120,184,37,11,'#2e2e39',ST)+limb('M160 194Q196 196 190 160Q186 140 178 128',g,11)
    s+=limb('M118 182Q86 162 112 142Q142 128 121 100','#23232c',25)+L('M100 163l14 -9M116 141l14 9M121 122l15 -2','#3f3f4d',3)
    return s+R(107,96,28,13,'#2e2e39',5,ST)+L('M186 140L170 92',K,9)+L('M186 140L170 92','#ff2d3d',5)
def snake():
    g='#58c46b'
    s=''
    s+=P('M84 74Q82 42 120 40Q158 42 156 74Q154 104 120 106Q86 104 84 74Z',g,ST)+P('M92 86Q120 100 148 86Q142 104 120 105Q98 104 92 86Z','#c7efb0')
    s+=L('M94 87Q120 98 146 87',K,3)+C(114,80,2,K)+C(126,80,2,K)+''.join(P(f'M{x} {y}l6 -6 6 6 -6 6Z','#3a9a50') for x,y in((114,50),(100,56),(128,56)))
    s+=L('M124 94v14M124 108l-6 7M124 108l6 7',K,6.5)+L('M124 94v14M124 108l-6 7M124 108l6 7','#ff5b7a',3)
    return s+E(104,70,11,8,'#15131c',ST)+E(136,70,11,8,'#15131c',ST)+L('M115 69h10',K,3)+L('M99 67h5M131 67h5','#fff',2)
def frog():
    g='#8fdc3c'
    s=C(98,50,18,g,ST)+C(142,50,18,g,ST)+E(120,82,44,29,g,ST)+E(98,50,14,14,'#fff',ST)+E(142,50,14,14,'#fff',ST)
    s+=C(100,51,8,K)+C(97,48,2.6,'#fff')+C(140,52,4,K)
    s+=P('M84 80Q120 98 156 80Q152 106 120 108Q88 106 84 80Z','#7a2140',ST)+P('M102 98Q120 86 138 98Q130 107 120 107Q110 107 102 98Z','#ff7aa0')
    return s+C(114,72,2,K)+C(126,72,2,K)+E(84,76,6,4,'#ffb35c')+E(156,76,6,4,'#ffb35c')
def grad(i,a,b): return f'<linearGradient id="{i}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{a}"/><stop offset="1" stop-color="{b}"/></linearGradient>'+R(0,0,240,240,f'url(#{i})')
def bgdisco():
    s=grad('g','#2a1052','#7a1f7d')
    for x,c in((20,'#ff5fb0'),(70,'#ffd84d'),(170,'#5fd8ff'),(225,'#b07bff')): s+=P(f'M120 0 L{x-22} 170 L{x+22} 170Z',c,'opacity=".22"')
    cs=['#ff5fb0','#ffd84d','#5fd8ff','#b07bff','#ff9a3d']
    ys=[164,176,192,212]
    for r in range(3):
        for c in range(8):
            f=lambda y,k:120+(k-4)*(26+ (y-164)*.55)
            a,b=ys[r],ys[r+1]
            s+=P(f'M{f(a,c)} {a}L{f(a,c+1)} {a}L{f(b,c+1)} {b}L{f(b,c)} {b}Z',cs[(r*2+c)%5],'stroke="#2a1052" stroke-width="2"')
    return s
def bghouse():
    s=grad('g','#ff9d5c','#ffd9a0')+C(182,82,24,'#fff1c2')
    for x,h,w in((0,60,34),(32,84,26),(60,48,30),(150,56,28),(176,78,30),(206,64,36)):
        s+=R(x,170-h,w,h,'#a4506a')
        for j in range(3): s+=R(x+6,176-h+j*14,5,6,'#ffd884')+R(x+17,176-h+j*14,5,6,'#ffd884')
    return s+R(0,166,240,50,'#6e3450')+R(0,166,240,5,'#8b4664')
def bgindie():
    s=grad('g','#0f4c55','#1c7a75')
    for x in range(0,240,30): s+=R(x,0,2,170,'#0c4048')
    for x in(6,184): s+=R(x,104,50,64,'#1d1a26',4,ST)+R(x+5,120,40,42,'#4a4258')+''.join(C(x+10+i*10,112,2.5,'#f0b429') for i in range(4))
    return s+R(0,166,240,50,'#7a3f35')+''.join(R(0,166+i*12,240,2,'#5e2f29') for i in range(4))
def bgwoof():
    s=grad('g','#38c6e8','#b7f0e4')+C(46,48,20,'#fff2a8')
    s+=R(0,140,240,28,'#1f9ec9')+''.join(R(x,146+(x//30%2)*8,16,2,'#9be8f5') for x in range(4,240,30))
    s+=L('M212 168 Q206 120 200 92','#8a5a3c',8)+''.join(L(f'M200 92 Q{x} {y-12} {x} {y}','#1f8a5b',7) for x,y in((168,104),(176,84),(226,84),(236,106),(204,66)))
    return s+R(0,166,240,50,'#f7d58a')
def bgtech():
    s=grad('g','#0a0b10','#2a2c36')
    for x in(24,72,168,216): s+=R(x-7,0,14,168,'#1b1d25')
    s+=P('M0 0 L0 20 L240 120 L240 60Z','#ffffff','opacity=".10"')+P('M240 0 L240 14 L0 130 L0 74Z','#ff2d3d','opacity=".16"')
    return s+R(0,166,240,50,'#15161c')+''.join(R(x,166,2,50,'#2c2e38') for x in range(0,240,40))
def bgacid():
    s=grad('g','#5a2bd6','#ff7ac8')
    for i,c in enumerate(('#ffe14d','#ff9a3d','#ff5fb0')): s+=C(120,176,104-i*22,c)
    return s+P('M0 172 Q60 150 120 170 T240 166 V216 H0Z','#2f9e58')+P('M0 190 Q70 176 130 190 T240 186 V216 H0Z','#237d47')

def bass(): return '<g transform="rotate(-14 120 150)">'+R(130,146,66,7,'#8a5a3c',0,ST)+P('M88 138 Q104 132 114 142 Q128 134 136 146 Q130 164 114 158 Q98 168 88 158 Q82 148 88 138Z','#e8503a',ST)+'</g>'
def dye(): return '<clipPath id="t"><path d="M102 113 Q120 105 138 113 L134 157 L106 157Z"/></clipPath><g clip-path="url(#t)">'+''.join(C(120,134,r,c) for r,c in((34,'#5a2bd6'),(26,'#2bb6ff'),(19,'#ffe14d'),(12,'#ff9a3d'),(6,'#ff3f8e')))+'</g>'
def shirt(): return ''.join(C(x,y,4,'#ffe14d')+C(x,y,1.6,'#fff') for x,y in((110,122),(127,128),(113,140),(130,146),(118,152)))
def drink(): return P('M58 88h20l-4 20h-12Z','#7fe8ff',ST)+P('M56 86Q68 70 82 84Z','#ff5fb0',ST)+L('M69 78V92',K,2)
def scr(name,groove,bg,head,b,prop,acc,vals,beat,back='',front=''):
    s=bg()+'<ellipse cx="120" cy="207" rx="48" ry="6" fill="#000" opacity=".35"/>'+back+(body(*b) if b else '')+prop+head()+front
    s+=R(0,214,240,26,'#0e0b14')
    for i,v in enumerate(vals):
        x=2+i*48; s+=R(x,216,44,22,LC[i] if v else '#2b2636',3)
    for i in range(4): s+=C(196+i*11,14,4 if i==beat else 3,acc if i==beat else '#ffffff','' if i==beat else 'opacity=".45"')
    png=cairosvg.svg2png(f'<svg xmlns="http://www.w3.org/2000/svg" width="240" height="240" shape-rendering="crispEdges">{s}</svg>'.encode())
    im=Image.open(io.BytesIO(png)).convert('RGB'); d=ImageDraw.Draw(im); d.fontmode='1'
    F=lambda z:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',z)
    d.text((8,5),name,font=F(17),fill='#fff',stroke_width=2,stroke_fill=K)
    d.text((8,26),groove,font=F(10),fill=acc,stroke_width=2,stroke_fill=K)
    for i,t in enumerate(('DRUM','BASS','CHRD','LEAD','CNDY')):
        v=vals[i]; d.text((24+i*48,217),t,font=F(9),fill=K if v else '#7d758c',anchor='ma')
        n={.5:1,1:2,2:4}.get(v,0)
        for k in range(n): d.rectangle((24+i*48-n*4+k*8,230,24+i*48-n*4+k*8+5,234),fill=K)
    return im
stand=[('M112 156 L104 178 L102 198',(100,200)),('M128 156 L136 178 L139 198',(141,200))]
wide=[('M112 156 L98 176 L90 198',(88,200)),('M128 156 L146 172 L150 198',(152,200))]
kick=[('M112 156 L108 178 L108 198',(106,200)),('M128 156 L150 164 L164 184',(168,187))]
hop=[('M112 154 L84 166 L98 194',(92,199)),('M128 154 L156 166 L142 194',(148,199))]
S=[
scr('LEROY','MIRROR LAKE  118',bgdisco,lion,('#fff6e8','#fff6e8','#ff4fa3','#f6b13c',[('M104 118 L84 134 L92 152',(94,154)),('M136 118 L176 122 L200 86',(202,80))],wide,1),P('M111 108L120 134L129 108Z','#f6b13c')+C(120,137,5,'#ffd84d',ST),'#ffd84d',(1,0,0,0,0),0,back=limb('M106 154Q66 166 64 138','#f6b13c',5)+C(64,134,8,'#c4561d',ST)),
scr('TUSK','FRONT PORCH  124',bghouse,ele,('#3b5fc0','#2a2340','#fff','#93a3bd',[('M104 118 L74 126 L60 116',(56,113)),('M136 118 L166 126 L180 116',(184,113))],stand),L('M108 110Q124 144 137 110',K,8)+L('M108 110Q124 144 137 110','#ffd84d',4.5)+C(124,133,6.5,'#ffd84d',ST)+piano(),'#ffd84d',(1,1,0,0,0),1),
scr('STRETCH','BACK ROOM  114',bgindie,gir,('#1d1a26','#3f6fa8','#f0f0f0','#ffcf4a',[('M104 118 L86 138 L104 151',(106,152)),('M136 118 L160 126 L176 116',(178,115))],kick),'','#f0b429',(2,1,2,0,0),2,front=P('M101 112L112 108L118 128ZM139 112L130 108L124 128Z','#3a3548',ST)+bass()+C(106,152,7,'#ffcf4a',ST)+C(178,115,7,'#ffcf4a',ST)),
scr('HUMPHREY','POOL RULES  127',bgwoof,cam,('#ff5fb0','#36b3a8','#fff','#dda35f',[('M104 118 L82 126 L70 108',(68,106)),('M136 118 L160 132 L148 146',(145,147))],wide),shirt(),'#ff7a45',(1,.5,2,1,0),3,back=hump(),front=drink()),
scr('SSSVEN','CONCRETE  136',bgtech,snake,None,coil(),'#ff2d3d',(.5,.5,0,2,2),0),
scr('SQUELCH','WET PAINT  128',bgacid,frog,('#5a2bd6','#2b4fd0','#8fdc3c','#8fdc3c',[('M104 118 L80 114 L64 92',(62,88)),('M136 118 L160 114 L176 92',(178,88))],hop),dye(),'#b6f23a',(1,2,1,2,2),1)]
z=2;g=16
W=Image.new('RGB',(3*480+4*g,2*480+3*g),'#1a1722')
for i,m in enumerate(S): W.paste(m.resize((480,480),0),(g+(i%3)*(480+g),g+(i//3)*(480+g)))
W.save('animals.png'); print(W.size)
