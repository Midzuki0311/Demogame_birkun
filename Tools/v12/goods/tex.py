# invented labels for the goods in the shops: 8 kinds (columns) x 8 brands (rows)
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import random,math,glob,colorsys,numpy as np
R=random.Random(5); F=sorted(glob.glob('/usr/share/fonts/**/*.ttf',recursive=True)); B=next((f for f in F if 'FiraSans-Bold' in f or 'DejaVuSans-Bold.ttf' in f),F[0]); print(B)
S=2; C=256*S; A=Image.new('RGB',(8*C,8*C))
W=[('TONG','DON','SHARBAT','SUT','KRISP','ASAL','TOZA','CHOY'),('BAHOR','LOVIYA','OLMA','QAYMOQ','CHIPSI','MURABBO','OQ','QAND'),('OLTIN','NO‘XAT','LIMON','QATIQ','PIPAK','SOUS','KO‘PIK','KAKAO'),('YULDUZ','BALIQ','NAMAT','KEFIR','TARS','TUZLAMA','NUR','KOFE'),('SAHAR','MAKKA','ANOR','SHOKOL','TUXUM','ZIRA','GUL','VAFLI'),('LOLA','POMIDOR','O‘RIK','YAXNA','PISTA','XANTAL','SHABNAM','HOLVA'),('ZAR','GO‘SHT','GAZLI','BODOM','QOQI','MAYO','LAYM','PECHAK'),('NAVBAHOR','SABZA','SUV','AYRON','MEVA','PIYOZ','DENGIZ','NOVVOT')]
def hs(h,s,v): return tuple(int(255*c) for c in colorsys.hsv_to_rgb(h%1,s,v))
def text(d,t,cx,cy,w,h,col,stroke=None):
    z=int(h)
    while z>8:
        f=ImageFont.truetype(B,z); b=d.textbbox((0,0),t,font=f)
        if b[2]-b[0]<=w and b[3]-b[1]<=h: break
        z-=2
    d.text((cx-(b[0]+b[2])/2,cy-(b[1]+b[3])/2),t,font=f,fill=col,stroke_width=0 if not stroke else max(2,z//14),stroke_fill=stroke)
def pic(d,k,cx,cy,r,h):       # small picture of the contents
    if k in(0,): [d.ellipse([cx+math.cos(a)*r*.8*q-r*.26,cy+math.sin(a)*r*.5*q-r*.16,cx+math.cos(a)*r*.8*q+r*.26,cy+math.sin(a)*r*.5*q+r*.16],fill=hs(.09+R.uniform(-.02,.02),.7,R.uniform(.75,.95)),outline=hs(.07,.8,.5)) for q in(1,.6,.2) for a in[i*.9+q for i in range(7)]]
    elif k in(1,5,2): [ (d.ellipse([cx+x*r-r*.36,cy+y*r-r*.36,cx+x*r+r*.36,cy+y*r+r*.36],fill=hs(h,.85,.85),outline=hs(h,.9,.45),width=3),d.ellipse([cx+x*r-r*.2,cy+y*r-r*.25,cx+x*r-r*.02,cy+y*r-r*.08],fill=hs(h,.25,1))) for x,y in((-.5,.2),(.45,.25),(0,-.25))]; d.polygon([(cx,cy-r*.55),(cx+r*.35,cy-r*.95),(cx+r*.1,cy-r*.5)],fill=(40,130,50))
    elif k==3: d.polygon([(cx-r*.5,cy-r*.8),(cx+r*.5,cy-r*.8),(cx+r*.38,cy+r*.8),(cx-r*.38,cy+r*.8)],fill=(250,250,250),outline=(120,150,190)); d.polygon([(cx-r*.46,cy-r*.35),(cx+r*.46,cy-r*.35),(cx+r*.38,cy+r*.8),(cx-r*.38,cy+r*.8)],fill=(235,240,250))
    elif k==4: [d.ellipse([cx+x*r-r*.42,cy+y*r-r*.3,cx+x*r+r*.42,cy+y*r+r*.3],fill=(238,190,80),outline=(180,120,30),width=3) for x,y in((-.5,.3),(.4,.35),(-.1,-.2),(.6,-.3))]
    elif k==6: [d.ellipse([cx+x*r-q*r,cy+y*r-q*r,cx+x*r+q*r,cy+y*r+q*r],fill=(255,255,255),outline=(120,190,240),width=3) for x,y,q in((-.4,.2,.35),(.3,-.1,.45),(.5,.55,.2),(-.2,-.5,.2))]
    else: d.rounded_rectangle([cx-r*.7,cy-r*.35,cx+r*.7,cy+r*.45],r*.1,fill=hs(.06,.75,.35),outline=(30,15,10)); [d.line([cx-r*.7+i*r*.35,cy-r*.35,cx-r*.7+i*r*.35,cy+r*.45],fill=(35,18,10),width=4) for i in range(1,4)]
HU=[.0,.09,.14,.33,.47,.58,.72,.92]
for r in range(8):
    for k in range(8):
        im=Image.new('RGB',(C,C)); d=ImageDraw.Draw(im); h=HU[(r*3+k*5)%8]+R.uniform(-.02,.02); dark=hs(h,.85,R.uniform(.45,.75)); mid=hs(h,.7,.9); lite=hs(h,.12,.98); h2=HU[(r*3+k*5+3)%8]; acc=hs(h2,.8,.9); t=W[r][k]
        if k in(0,7,4):
            for y in range(C): q=y/C; d.line([(0,y),(C,y)],fill=tuple(int(a*(1-q)+b*q) for a,b in zip(mid,dark)))
            s=R.random()
            if s<.35: d.ellipse([-C*.2,C*.38,C*1.2,C*1.5],fill=lite)
            elif s<.7: d.polygon([(0,C*.55),(C,C*.35),(C,C),(0,C)],fill=lite)
            else: d.rectangle([0,C*.45,C,C*.86],fill=lite)
            d.rounded_rectangle([C*.06,C*.09,C*.94,C*.34],C*.05,fill=dark if R.random()<.6 else acc); text(d,t,C/2,C*.215,C*.8,C*.17,(255,255,255)); pic(d,k,C*.5,C*.65,C*.24,h2); text(d,R.choice(('400 g','250 g','1 kg','500 g')),C*.8,C*.93,C*.25,C*.05,(30,30,35))
            if k==4: [d.rectangle([0,y,C,y+C*.045],fill=tuple(int(c*.75) for c in mid)) for y in(0,C*.955)]
        elif k in(1,5):       # wraps around twice
            d.rectangle([0,0,C,C],fill=(195,197,200) if k==1 else (215,200,170))
            top=.12 if k==1 else .30; d.rectangle([0,C*top,C,C*(.94 if k==1 else .92)],fill=mid); d.rectangle([0,C*(top+.03),C,C*(top+.05)],fill=lite); d.rectangle([0,C*.86,C,C*.88],fill=lite)
            if k==5: d.rectangle([0,0,C,C*.16],fill=dark); d.rectangle([0,C*.16,C,C*.30],fill=hs(h2,.8,.55))
            for x in(.25,.75): text(d,t,C*x,C*(top+.15),C*.42,C*.13,(255,255,255),dark); pic(d,k,C*x,C*(.70 if k==5 else .62),C*.13,h2)
        elif k in(2,6):
            liq=hs(h2,.75,.85) if k==2 else mid
            if r==7 and k==2: liq=(190,215,230)
            d.rectangle([0,0,C,C],fill=liq); d.rectangle([0,0,C,C*.09],fill=acc if k==6 else dark); a,b=(.44,.80) if k==2 else (.36,.88); d.rectangle([0,C*a,C,C*b],fill=lite if R.random()<.5 else dark); w=lite if im.getpixel((5,int(C*(a+.02))))==dark else dark
            for x in(.25,.75): text(d,t,C*x,C*(a+.12),C*.44,C*.11,w); pic(d,k,C*x,C*(a+.26),C*.075,h2)
            for x in range(0,C,8*S): d.line([(x,C*b+4),(x,C)],fill=tuple(int(c*.9) for c in liq),width=2)
        else:
            d.rectangle([0,0,C,C],fill=(246,248,250)); d.rectangle([0,0,C,C*.16],fill=mid); d.polygon([(0,C*.72),(C*.5,C*.62),(C,C*.75),(C,C),(0,C)],fill=mid); text(d,t,C/2,C*.33,C*.84,C*.18,dark); pic(d,k,C/2,C*.56,C*.13,h2); text(d,'3,2%',C*.8,C*.9,C*.2,C*.07,(255,255,255)); text(d,'1 l',C*.18,C*.9,C*.2,C*.07,(255,255,255))
        A.paste(im,(k*C,r*C))
A=A.resize((2048,2048),Image.LANCZOS); A.save('T_GD_Pack.png'); A.resize((900,900)).save('/tmp/pack.jpg')
# cloth: muted colours, weave and patterns
n=128; K=Image.new('RGB',(8*n*2,8*n*2)); N=n*2; pal=['#e9e6df','#1b1d22','#2b3a55','#7a2430','#5d6b52','#b9a78c','#8d8f94','#3c2c26','#c9b8a6','#93313a','#1f4a4f','#d9cfc0','#4a5d7a','#6e4b36','#a7b3bd','#c98f4a','#f3f1ec','#2f2f33','#6b7f9c','#8a5a66','#3f5a45','#d3a7a0','#505762','#e0d3b0']
h2r=lambda s:tuple(int(s[i:i+2],16) for i in(1,3,5)); rng=np.random.default_rng(3)
for r in range(8):
    for c in range(8):
        a=np.array(h2r(R.choice(pal)),float); b=np.array(h2r(R.choice(pal)),float); y,x=np.mgrid[0:N,0:N]; im=np.ones((N,N,1))*a; k=R.random()
        if k<.12: im[(x//(N//16))%2==0]=b
        elif k<.22: im[(y//(N//10))%2==0]=b
        elif k<.36: m1=(x%(N//5)<N//12); m2=(y%(N//5)<N//12); im[m1]=.5*im[m1]+.5*b; im[m2]=.5*im[m2]+.5*b
        elif k<.42: im[((x%(N//8)-N//16)**2+(y%(N//8)-N//16)**2)<(N//30)**2]=b
        elif k<.60: im=np.ones((N,N,1))*np.array(h2r(R.choice(('#2f4a72','#1e2d47','#5f7fa6','#22262e')))); im+=((x+y)%4<2)[...,None]*14-7; im[x%(N//2)<4]=(190,140,70)
        im*=(1+.05*(((x//2+y//2)%2)*2-1))[...,None]; im+=rng.normal(0,5,(N,N,1)); K.paste(Image.fromarray(np.clip(im,0,255).astype(np.uint8)),(c*N,r*N))
K.save('T_GD_Cloth.png'); print(K.size)
# plain colours, 8 x 8
P=['#d8232a','#e8641b','#f2b20f','#7fb61e','#2f8f3a','#8a1f33','#f0d95a','#5c2d6e', '#f5f5f2','#d9d9d6','#a9abae','#5a5c60','#232427','#0c0d0f','#c8a06a','#6a4a30', '#f7c6cf','#e57ea0','#9ec9e8','#3e7fc1','#1d3f7a','#8bd0c0','#c9b6e4','#fbe7c0', '#b5651d','#8b5a2b','#e6c79c','#f2e3c9','#4b2a17','#a33b20','#d9a441','#6b8e23', '#c0c4c8','#d4af37','#b87333','#e5e4e2','#7b3f00','#2a5c4a','#5b1a24','#102a43', '#ff5a5f','#ffb400','#00a699','#484fd1','#fc642d','#2ec4b6','#e71d36','#011627', '#fdfdfd','#ececec','#e3dccf','#cbbfa9','#97876f','#6e6254','#45403a','#1d1b19', '#e0b0a0','#c88b76','#a86a55','#f3d9c9','#ddb892','#b08968','#7f5539','#fff3e0']
Q=Image.new('RGB',(512,512)); d=ImageDraw.Draw(Q); [d.rectangle([(i%8)*64,(i//8)*64,(i%8)*64+63,(i//8)*64+63],fill=c) for i,c in enumerate(P)]; Q.save('T_GD_Pal.png')
