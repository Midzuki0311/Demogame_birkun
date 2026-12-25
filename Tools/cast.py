U={'caucasian':.72,'asian':.28}; E='expression/units/caucasian/'
short=dict(n=11000,side=.011,top=.040,lift=.32,fwd=.8,mess=.10,w=.0014,grav=.1,lay=.016,segs=3)
CAST={
'Hero':dict(shape=dict(race={'caucasian':.75,'asian':.25},muscle=.6,weight=.45,height=.55,ideal=.6,det={'head/head-oval':.4,'chin/chin-bones-incr':.3,'eyebrows/eyebrows-trans-down':.2}),hair=dict(short,n=12000,top=.052,sw=.5,lift=.42,mess=.16,lay=.024),stubble=.35,hood=True),
'Friend_0':dict(shape=dict(race=U,muscle=.35,weight=1.,height=.44,ideal=0,det={'stomach/stomach-pregnant-incr':.45,'torso/measure-waist-circ-incr':.35,'head/head-round':.7,'head/head-fat-incr':.55,'cheek/*-cheek-volume-incr':.6,'neck/neck-double-incr':.5,'nose/nose-volume-incr':.3}),hair=dict(short,top=.042,part=.0,fwd=.9),stubble=.5,hood=True,off=.012),
'Friend_1':dict(shape=dict(race={'caucasian':.85,'asian':.15},muscle=.6,weight=.40,height=.72,ideal=.8,det={'head/head-rectangular':.35,'chin/chin-bones-incr':.55,'cheek/*-cheek-bones-incr':.5,'nose/nose-hump-incr':.15}),hair=dict(short,n=12500,top=.062,side=.013,lift=.35,quiff=.55,fwd=-.95,sw=.12,mess=.07,segs=4,lay=.034),stubble=.65),
'Friend_2':dict(girth=1.05,bth=1.35,bn=520,shape=dict(race=U,muscle=.82,weight=.70,height=.55,ideal=.4,det={'head/head-square':.5,'head/head-fat-incr':.2,'chin/chin-width-incr':.4,'neck/neck-scale-horiz-incr':.4}),hair=dict(short,n=16000,side=.007,top=.016,lift=.5,lay=.012),stubble=.95,sleeve='short'),
'Friend_3':dict(shape=dict(race={'caucasian':1.},muscle=.55,weight=.38,height=.76,ideal=.8,det={'head/head-oval':.5,'cheek/*-cheek-bones-incr':.35,'nose/nose-scale-horiz-decr':.3}),hair=dict(short,n=12500,top=.060,side=.017,part=-.035,sw=1.0,fwd=.25,quiff=.3,mess=.07,segs=4,lay=.028),stubble=.15,hood=True)}
def Z(age,w,m,h,sd,op=.6,**k):
    d={'head/head-fat-decr':.9,'cheek/*-cheek-volume-decr':1.1,'cheek/*-cheek-inner-decr':.8,'cheek/*-cheek-bones-incr':.8,'eyes/*-eye-push1-in':.5,'eyes/*-eye-bag-incr':.6,'eyes/*-eye-bag-out':.4,'eyebrows/eyebrows-trans-down':.5,'eyebrows/eyebrows-trans-forward':.6,'forehead/forehead-temple-decr':.8,
       E+'mouth-open':op,E+'mouth-retraction':.55,E+'mouth-upward-retraction':.75,E+'mouth-depression-retraction':.5,E+'eyebrows-@-down':.9,E+'eye-@-opened-up':.35,E+'nose-@-elevation':.8,E+'nose-compression':.6,E+'neck-platysma':1.,'mouth/mouth-upperlip-height-decr':.5}
    d.update(k.pop('det',{})); return dict(shape=dict(race=U,age=age,muscle=m,weight=w,height=h,ideal=.0,det=d),bruise=1.,stubble=.25,hair=dict(short,n=4200,top=.055,side=.035,mess=.28,lift=.3,patch=.20,seed=sd,curl=.5,lay=.016,segs=4),loose=1.2,bn=160,**k)
A='asym/'
CAST.update({
'Zombie_0':Z(.25,.12,.35,.5,1,.75,det={A+'asym-jaw-1-l':.8,A+'asym-eye-3-l':.7}),'Zombie_1':Z(.55,.20,.30,.45,2,.45,sleeve='short',det={A+'asym-mouth-1-r':1.,A+'asym-cheek-1-r':.8}),'Zombie_2':Z(.1,.75,.4,.5,3,.6,hood=True,det={'head/head-fat-decr':.2,A+'asym-brown-1-l':.9}),
'Zombie_3':Z(.8,.15,.25,.42,4,.9,det={A+'asym-jaw-2-r':1.,'nose/nose-scale-depth-decr':.6}),'Zombie_4':Z(.0,.30,.65,.62,5,.8,sleeve='short',det={A+'asym-eye-6-r':1.}),'Zombie_5':Z(.4,.10,.45,.60,6,.5,hood=True,det={A+'asym-temple-1-l':1.}),
'Ajina':Z(.65,.0,.35,.85,7,1.15,det={'head/head-scale-vert-incr':.9,'eyes/*-eye-scale-incr':.6,'chin/chin-height-incr':.8,'chin/chin-triangle':.8,'nose/nose-scale-depth-decr':1.,'nose/nose-volume-decr':1.,'neck/neck-scale-vert-incr':.7}),
'Dev':Z(.45,.8,1.,.6,8,.85,sleeve='short',det={'head/head-fat-decr':0,'cheek/*-cheek-volume-decr':0,'cheek/*-cheek-inner-decr':0,'head/head-square':1.,'forehead/forehead-nubian-incr':1.,'chin/chin-prognathism-incr':1.,'chin/chin-width-incr':1.,'neck/neck-scale-horiz-incr':1.,'eyebrows/eyebrows-trans-forward':1.2,'nose/nose-scale-horiz-incr':.8})})
CAST['Ajina']['hair']=dict(n=4200,side=.26,top=.34,mess=.10,lift=.12,segs=8,w=.0014,grav=1.9,fwd=-.15,sw=1.1,curl=.35,seed=7,lay=0,patch=.30); CAST['Dev']['hair']=dict(n=6000,side=.02,top=.03,mess=.3,lift=.4,seed=8,lay=.012)

_s=dict(short,n=13500,mess=.05,segs=4,lift=.30,w=.0013)
CAST['Hero'].update(ploose=.45,suit=True,tie=True,hood=False,stubble=.12,off=.014,hair=dict(_s,top=.062,side=.014,part=.052,sw=1.15,fwd=.05,quiff=.22,lay=.022))
CAST['Friend_0'].update(ploose=.45,suit=True,tie=False,hood=False,stubble=.45,off=.016,hair=dict(_s,n=15000,top=.040,side=.013,sw=.30,fwd=.55,quiff=.45,mess=.14,lay=.026))
CAST['Friend_3'].update(hood=False,crew=True,stubble=.15,off=.017,loose=1.35,ploose=1.3,poff=.011,hair=dict(_s,top=.066,side=.010,part=.045,sw=1.25,fwd=-.18,quiff=.30,lay=.024))
