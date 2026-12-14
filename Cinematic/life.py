"""Animation in three dimensions, in the camera's source scene. All changes are transient."""
import bpy,numpy as np,math,random,re
from mathutils import Vector as V, Quaternion as Q, Euler as E
from math import sin,cos,exp,tau,sqrt,pi
from pathlib import Path
def unit(x):return max(0,min(1,x))
def smooth(x):x=unit(x);return x*x*(3-2*x)
def mesh(name,points,faces,material,sc):
 m=bpy.data.meshes.new(name);m.from_pydata(points,[],faces);m.materials.append(material);m.update()
 o=bpy.data.objects.new(name,m);sc.collection.objects.link(o);return o
def surface(m):
 return next((n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None) if m.node_tree else None
def tint(name,col,glow=0.0):
 m=bpy.data.materials.new(name)
 if not m.node_tree:m.use_nodes=True
 n=surface(m);n.inputs[0].default_value=(*col,1)
 n.inputs['Roughness'].default_value=.58
 if glow:n.inputs['Emission Color'].default_value=(*col,1);n.inputs['Emission Strength'].default_value=glow
 return m
def petal(sc,scale=1):
 mat=tint('薄红 · 落英',(.985,.476,.57),.18);p=surface(mat)
 p.inputs['Subsurface Weight'].default_value=.065
 p.inputs['Subsurface Scale'].default_value=.001
 # Five rows of a cupped petal with a bifid edge.
 vs=[];fs=[]
 for j,w in enumerate([.0007,.0046,.0061,.0059,.0033]):
  for i in range(5):
   a=(i-2)*.5
   vs.append((a*w,(j-2)*.0042-(.0024*(1-abs(a)) if j==4 else 0),.0015*a*a+.0006*sin(.85*j)+.0007*(j-1)*a))
   if j and i:
    n=len(vs)-1;fs.append((n-6,n-5,n,n-1))
 o=mesh('桜の雫',vs,fs,mat,sc)
 for p in o.data.polygons:p.use_smooth=True
 o.scale=(scale,)*3;return o
def xyz(obj):
 ar=np.empty((len(obj.data.vertices),3),np.float32)
 obj.data.vertices.foreach_get('co',ar.ravel());return ar
def change(o,a):
 o.data.vertices.foreach_set('co',a.ravel());o.data.update()
def well(sc,shot):
 # Ballistic centre of the falling stream, in the local stone basin.
 b=V((-.158,.021,.767));axis=(b-V((-.863,.284,.834))).normalized()
 lip=b+axis*.017-V((0,0,.021));v=V((.288,-.108,-.148))
 dt=(v.z+sqrt(v.z**2+2*9.81*(lip.z-.426+.008)))/9.81
 dest=lip+v*dt-V((0,0,4.905*dt*dt))
 disk=sc.objects['湧水 · 波紋'];jet=sc.objects['筧 · 細流']
 a=xyz(disk);j=xyz(jet);c=j.copy()
 x=a[:,0].copy();y=a[:,1].copy();r=np.hypot(x-dest.x,y-dest.y)
 carrier=np.exp(-5.4*r)
 R=np.hypot(x-.083,y+.054)
 sm=math.sqrt
 ts=np.sqrt(np.maximum(.00001,(lip.z-c[:,2].copy())/4.905))
 wt=np.minimum(1,np.maximum(0,(lip.z-j[:,2].copy())*20))
 drops=[o for o in sc.objects if o.name.startswith('飛沫')]
 lp=sc.objects.get('山桜 · 花びら');orig=xyz(lp);floating=(orig[:,2]>.41)&(orig[:,2]<.45)&(np.hypot(orig[:,0],orig[:,1])<.326)
 pp=orig.copy();rp=np.hypot(orig[floating,0]-dest.x,orig[floating,1]-dest.y)
 gift=petal(sc,1.64);gift.parent=disk.parent
 final=shot.options.get('landing',False)
 def live(t,u):
  # Capillary / gravity waves moving outwards, not rotating a frozen reflection.
  st=t*.69 if not final else t*.46
  k=136*r-26.25*st-1.3
  a[:,2]=.426+carrier*(.00259*np.sin(k)+.00063*np.sin(k*1.63-1.88*st))+.00022*np.sin(x*61+y*62-4*st)+.00010*np.cos(y*121-x*86+6*st)-.004*np.exp(-(r/.012)**2)
  delay=max(0.,t-.35*shot.length)
  if final:a[:,2]+=.00205*smooth(delay*18)*np.exp(-((R-.18*delay)/.041)**2-1.58*delay)*np.cos(177*(R-.18*delay))
  change(disk,a)
  q=137*(ts-st);j[:,0]=c[:,0]+wt*(.00067*np.sin(q)+.00084*np.sin(.29*q))
  j[:,1]=c[:,1]+wt*(.00088*np.cos(q*.69)+.00062*np.cos(q*1.334))
  change(jet,j)
  for i,o in enumerate(drops):
   f=(.618*i+st*(4.15+.15*(i%8)))%1
   ang=4.6*i+1.08*int((.618*i+st*(4.15+.15*(i%8))))
   h=(.007+(i%7)*.0029)*4*f*(1-f)-.009
   o.location=(.017*(f-.5)*cos(ang),.022*(f-.5)*sin(ang),h)
  pp[floating,0]=orig[floating,0]+.005*sin(2*st)+.009*st*orig[floating,1]
  pp[floating,1]=orig[floating,1]-.009*st*orig[floating,0]
  pp[floating,2]=orig[floating,2]+.0017*np.sin(136*rp-26*st)-.0012*np.sin(136*rp-1.3)
  change(lp,pp)
  if final:
   f=unit(t/(shot.length*.35))
   gift.location=(.083+(.049+.116*sin(f*4.5))*(1-f)+.019*delay,-.054-.071*(1-f)+.022*sin(delay),.427+.224*(1-f)+.00073*cos(23*st))
   gift.rotation_euler=(.08+4.1*(1-f),.13-1.5*(1-f),.55+1.1*f-.34*delay)
  else:gift.location=(0,0,-5.)
 return live
def air(sc,shot,cam,mode):
 rng=random.Random(292+sum(ord(i)for i in shot.id));p=cam.matrix_world.translation.copy();m=cam.matrix_world.to_quaternion()
 outside=mode in ('sakura','autumn','white'); scale=shot.options.get('size',1.)
 if outside:
  o=petal(sc);mat=o.data.materials[0];num=shot.options.get('count',135)
  if mode!='sakura':
   color=(.91,.168,.035)if mode=='autumn'else(1.,.931,.91)
   surface(mat).inputs[0].default_value=(*color,1);surface(mat).inputs['Emission Color'].default_value=(*color,1)
 else:
  mat=tint('灯尘',(.98,.717,.347) if mode!='snow'else(.76,.88,1),2.5 if mode!='ember'else 7.5)
  o=mesh('mote',[(.0,0,.93),(1,0,0),(0,1,0),(-1,0,0),(0,-1,0),(0,0,-.93)],[(0,i+1,(i+1)%4+1) for i in range(4)]+[(5,(i+1)%4+1,i+1)for i in range(4)],mat,sc)
  num=shot.options.get('count',80)
 obj=[];wide=cam.data.sensor_width/cam.data.lens
 for i in range(num):
  if i:
   a=bpy.data.objects.new('風の跡',o.data);sc.collection.objects.link(a)
  else:a=o
  d=scale*(rng.uniform(1.,18.) if outside else rng.uniform(.58,4.6))
  center=p+m@V((rng.uniform(-.80,.8)*d*wide,rng.uniform(-.4,.41)*d*wide,-d))
  amp=scale*(rng.uniform(.62,1.76)if outside else rng.uniform(.00051,.00138))
  a.scale=(amp,)*3;a.visible_shadow=False
  obj.append((a,center,rng.uniform(0,tau),rng.uniform(.55,1.57)))
 def live(t,u):
  dt=t-shot.length*.49
  for o,p0,phase,vel in obj:
   q=phase+t*vel
   if outside:
    dp=V((.68*dt+.38*sin(2*q),.19*dt+.32*cos(1.87*q),-.68*dt*vel+.17*sin(3.05*q)))
    o.rotation_euler=(q*3.3,1.1*sin(q*1.4),q*2.7)
   elif mode=='snow':dp=V((dt*.13+.04*sin(q),.075*cos(q),-.36*dt*vel+.055*sin(q)))
   else:dp=V((.061*dt+.055*sin(q),.036*cos(q),.088*dt*vel+.027*sin(q)))
   o.location=p0+scale*dp
 return live,obj
class SceneMotion:
 def __init__(self,sc,shot,cam):
  self.work=[];self.objects=[];self.restore=[]
  o=shot.options;fx=o.get('fx','')
  self.scene=sc
  if fx=='well':self.work.append(well(sc,shot))
  if fx in ('sakura','dust','autumn','white','snow','ember'):
   func,obs=air(sc,shot,cam,fx);self.work.append(func);self.objects.extend(a[0] for a in obs)
  self.suns=[(a,a.rotation_euler.copy(),a.data.energy,tuple(a.data.color))for a in sc.objects if a.type=='LIGHT' and a.data.type=='SUN' and not a.hide_render]
  self.exposure=sc.view_settings.exposure
  if 'sun'in o:
   def move(t,u):
    phi,dx=o['sun']
    for light,base,energy,col in self.suns:
     light.rotation_euler=E((base.x+dx*(u-.5),base.y,base.z+phi*(u-.5)))
   self.work.append(move)
  if fx=='ember':
   ll=[(a.data,a.data.energy)for a in sc.objects if a.type=='LIGHT'and (a.matrix_world.translation-cam.location).length<6.1 and a.data.type!='SUN']
   def flicker(t,u):
    for i,(a,e)in enumerate(ll):a.energy=e*(1+.075*sin(t*12+i)+.045*sin(t*27.+.3*i)+.025*sin(i+5.1*t))
   self.work.append(flicker);self.restore.append(lambda:[setattr(a,'energy',e) for a,e in ll])
   if shot.id=='06':
    tongues=[]
    for obj in sc.objects:
     if obj.type!='MESH' or not any(ty in obj.name for ty in ('薄炎','内炎','火芯','跳ね火')):continue
     if obj.data.shape_keys or len(obj.data.vertices)>45000:continue
     vv=xyz(obj)
     if not len(vv):continue
     ix=re.findall(r'[0-9]+',obj.name)
     a=1.473*(int(ix[-1]) if ix else 1)
     ht=vv[:,2]-vv[:,2].min()
     tongues.append((obj,vv,ht,a))
     self.restore.append(lambda x=obj,y=vv:change(x,y))
    print('FIRE animated surfaces',len(tongues),flush=True)
    def dance(t,u):
     for ob,v,h,q in tongues:
      w=v.copy()
      if '跳ね火' in ob.name:
       w[:,2]+=((v[:,1]*6.9+.94*t)%1-.5)*.113
       w[:,0]+=.018*np.sin(v[:,2]*9.+5.*t)
      else:
       w[:,2]+=h*(.127*sin(t*11+q)+.106*sin(15.5*t+q*2.5+1.8)+.067*sin(5.9*t+q*.71))
       w[:,0]+=(np.sin(26*h-13.1*t+q)*.083+.13*sin(7.*t+q))*h
       w[:,1]+=.076*h*np.cos(14.*h-7.8*t+q)
      change(ob,w)
    self.work.append(dance)
  if 'gain'in o:
   def change_gain(t,u):sc.view_settings.exposure=self.exposure+o['gain']
   self.work.append(change_gain)
  if o.get('effect'):
   import elements
   elements.apply(self,sc,shot,cam)
 def update(self,t,u):
  for x in self.work:x(t,u)
 def close(self):
  for x in self.restore:x()
  for a,rot,e,c in self.suns:a.rotation_euler=rot;a.data.energy=e;a.data.color=c
  self.scene.view_settings.exposure=self.exposure
  if self.objects:bpy.data.batch_remove(ids=self.objects)
