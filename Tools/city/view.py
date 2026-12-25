import pickle,numpy as np,cv2,sys
from shapely.geometry import *
Z=pickle.load(open('zones.pkl','rb')); 
def draw(b,k,f,extra=None):
    X0,Y0,X1,Y1=b; W,H=int((X1-X0)*k),int((Y1-Y0)*k); im=np.full((H,W,3),(200,0,200),np.uint8)
    px=lambda c:(np.array([[(p[0]-X0)*k,H-(p[1]-Y0)*k] for p in c])*16).round().astype(np.int32)
    for n,c in(('park',(90,170,110)),('pave',(165,175,185)),('lawn',(50,120,60)),('edge',(230,230,230)),('road',(55,55,55)),('kerb',(200,210,215)),('line',(255,255,255)),('wat',(200,150,60)),('bu',(90,140,200))):
        g=Z[n].intersection(box(*b))
        for q in getattr(g,'geoms',[g]):
            if q.geom_type=='Polygon' and q.area>.02: cv2.fillPoly(im,[px(q.exterior.coords)]+[px(i.coords) for i in q.interiors],c,cv2.LINE_AA,4)
    if extra: extra(im,px)
    cv2.imwrite(f,im)
if __name__=='__main__': draw((-600,-450,400,550),1.5,'z1.jpg'); draw((-20,-190,180,10),7,'z2.jpg')
