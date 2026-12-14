"""Built-environment animation for the last four movements of the film."""
from elements import *
from lightclock import solstice
def addlight(bank,sc,x,w,c,rad,type='POINT'):
 li=bpy.data.lights.new('返照',type);li.color=c;li.energy=w
 if type=='AREA':li.shape='DISK';li.size=rad
 else:li.shadow_soft_size=rad
 ob=bpy.data.objects.new('返照',li);sc.collection.objects.link(ob);ob.location=x
 bank.objects.append(ob)
 return ob
def windowbar(bank,sc,cam):
 # High speed foreground rails outside the original relief. The mountain and light move separately.
 m=bpy.data.materials.get('W21F / HDR glass matrix');moved=[]
 if m and m.node_tree:
  nt=m.node_tree;N=nt.nodes;L=nt.links.new
  tx=next(n for n in N if n.type=='TEX_IMAGE')
  prev=tx.inputs[0].links[0].from_socket if tx.inputs[0].is_linked else None
  uv=newnode(N,'TexCoord');off=newnode(N,'VectorMath');off.operation='ADD'
  L(prev or uv.outputs['UV'],off.inputs[0]);L(off.outputs[0],tx.inputs[0])
  output_guard(bank,nt,[uv,off],[(prev,tx.inputs[0])] if prev else [])
  bank.work.append(lambda t,u,v=off.inputs[1]:setattr(v,'default_value',(-.015*t,0,0)))
 wood=tint('車窓 · 流過する影',(.046,.059,.071))
 for i in range(2):
  # Slender trackside uprights have the correct measured parallax in the foreground.
  x=2.75 if i==0 else 27.9
  w=.082 if i==0 else .145
  coords=[(a*w,b*.076,c*2.22) for a,b,c in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]]
  post=mesh('沿線',coords,[(0,1,2,3),(4,5,6,7),(0,4,5,1),(2,6,7,3),(1,5,6,2),(3,7,4,0)],wood,sc)
  post.visible_shadow=False;bank.objects.append(post)
  def setloc(t,u,i=i,post=post):post.location=(-4.91+19.1*(t-(.452+i*1.30)), -4.327,1.3)
  for f in range(0,round(24*3.6)):
   setloc((f-1)/24,0);post.keyframe_insert(data_path='location',frame=f)
  bank.work.append(setloc)
 rim=addlight(bank,sc,(-3,-3.49,2.21),12,(1.,.687,.431),1.5)
 def passby(t,u):
  rim.location.x=-5.4+6*u;rim.data.energy=16*(.81+.19*sin(t*7.6))
 bank.work.append(passby)
def ferry(bank,sc,shot,cam):
 current(bank,sc,'水の絹目|W12 · mirror|W12.*river',(.13,.089,0),.142,.012,1.03,.171)
 boat=next((o for o in sc.objects if o.name.endswith('W12_Ferry')),None)
 if not boat:return
 # Freeze only the source's long ferry animation, replacing it with the few seconds we see.
 if boat.animation_data:
  act=boat.animation_data.action
  if act:
   boat.animation_data.action=None
   bank.restore.append(lambda:setattr(boat.animation_data,'action',act))
 base=boat.matrix_world.copy();bank.restore.append(lambda:setattr(boat,'matrix_world',base))
 anchor=base.translation
 def move(t,u):
  rot=.008*sin(2.042*t+.33)
  advance=0 if shot.id=='37' else .75+1.64*t
  shift=V((.016*sin(t*2.1),advance,.022*sin(2.39*t)))
  spin=M.Rotation(rot,4,'Y')@M.Rotation(.0032*cos(2*t),4,'X')
  boat.matrix_world=M.Translation(shift+anchor)@spin@M.Translation(-anchor)@base
  # The dolly is parented to this motion mathematically in shoot.pose(), including its shutter samples.
 bank.work.append(move)
 print('FERRY anchor',boat.name,list(anchor),flush=True)
def mill(bank,sc,shot):
 parts=[o for o in sc.objects if o.name.startswith('水車') and ('掬板' in o.name or '鉄輪'in o.name) and o.type=='MESH']
 if parts:
  hub=centre(next((o for o in parts if '掬板'in o.name),parts[0]))
  group_rot(bank,parts,hub,'X',lambda t,u:.491*t)
  print('MILL',len(parts),list(hub),flush=True)
 current(bank,sc,'水と影|夕照と水面|16S [|] 湛水',(.18,-.29,0.),.18,.02)
def sea(bank,sc,cam):
 current(bank,sc,r'W16 · water',(.193,.165,.012),.154,.021,.54,.11)
 # Only move the free brass rings inside their fixed stone forks.
 anchor=V((17.,87.,45.))
 count=0
 for o in sc.objects:
  if o.type!='MESH' or '天衡' not in o.name:continue
  ma=o.matrix_world.copy();a=xyz(o)
  inv=ma.inverted_safe()
  local=inv@anchor
  if len(a)<40:continue
  v=a-np.array(tuple(local),dtype='f')[None,:];r=np.linalg.norm(v,axis=1)
  # Rigid component labels avoid tearing the fork brackets and dial hands.
  ok=((r>12.46)&(r<15.84))|(r<3.2)
  if ok.sum()<100:continue
  from array import array
  idx=np.empty(2*len(o.data.edges),'i');o.data.edges.foreach_get('vertices',idx);idx=idx.reshape(-1,2)
  while True:
   bad=idx[ok[idx[:,0]]^ok[idx[:,1]]]
   if not len(bad):break
   ok[bad.ravel()]=False
  if ok.sum()<100:continue
  init=a.copy();verts=v[ok].copy()
  count+=int(ok.sum())
  def rotate(t,u,o=o,a=a,init=init,ok=ok,v=verts,c=local.copy()):
   phi=.184*t
   a[ok]=v@np.array([[cos(phi),-sin(phi),0],[sin(phi),cos(phi),0],[0,0,1]],dtype='f').T+np.array(tuple(c),dtype='f')
   change(o,a)
  bank.work.append(rotate);bank.restore.append(lambda o=o,a=init:change(o,a))
 print('HEAVENLY ORBITS',count,flush=True)
def showers(bank,sc,cam):
 rng=random.Random(162)
 old=cam.matrix_world.translation;ori=cam.matrix_world.to_quaternion()
 mat=tint('雨玉',(.345,.418,.472),.286)
 v=[];faces=[]
 for i in range(1120):
  z=rng.uniform(.84,23.)
  p=old+ori@V((rng.uniform(-1.05,1.05)*z,rng.uniform(-.73,.73)*z,-z))
  r=rng.uniform(.00072,.00264);h=.036+rng.random()*.103
  w=V((r,0,0));k=len(v)
  v.extend([p-w,p+w,p+V((-.17*h,.0,h))])
  faces.append((k,k+1,k+2))
 ob=mesh('楼峡 · 细雨',v,faces,mat,sc);bank.objects.append(ob)
 ob.visible_shadow=False
 a=xyz(ob);state=a.copy();z=state[:,2].copy()
 def live(t,u):
  state[:,2]=(z-t*6.4+1.35)%14.-1.35;state[:,0]=a[:,0]-.17*(state[:,2]-z)
  change(ob,state)
 bank.work.append(live)
def spin_dial(bank,sc,cam):
 lights=[o for o in sc.objects if o.type=='LIGHT'and (o.matrix_world.translation-cam.matrix_world.translation).length<9]
 p=V((42.09,-34.2,2.084));ob=addlight(bank,sc,p,9,(1.,.632,.21),.48)
 def timehand(t,u):
  ob.location=p+V((-.36,.33*sin(3.*u-1.4),.33*cos(3.*u-1.4)))
  ob.data.energy=6.*(1.+2.1*smooth(u))
 bank.work.append(timehand)
def lightAxis(bank,sc,shot,cam):
 p=cam.matrix_world.translation;rot=cam.matrix_world.to_quaternion()
 color={'dream':(.381,.701,1.),'lotus':(1.,.611,.236),'backdoor':(1.,.741,.42),'circuit':(.59,.851,1.),'cinder':(1.,.167,.057)}[shot.options['effect']]
 amp=dict(lotus=531.,backdoor=42.,circuit=73.,dream=386.,cinder=441.)[shot.options['effect']]
 x=p+rot@V((0.,1.57,-6.8))
 lamp=addlight(bank,sc,x,amp,color,1.68)
 def go(t,u):
  f=smooth(u)
  lamp.location=x+rot@V((1.2*sin(3.22*f),-.17*cos(4.16*f),1.-8*f))
  lamp.data.energy=amp*(.067+.775*sin(pi*f)**2)
 bank.work.append(go)
def apply(bank,sc,shot,cam):
 effect=shot.options['effect']
 if effect in ('solstice','lastLight','sunset'):solstice(bank,sc,shot)
 elif effect in ('ferry','aboard'):ferry(bank,sc,shot,cam)
 elif effect=='orrerySea':sea(bank,sc,cam)
 elif effect=='express':windowbar(bank,sc,cam)
 elif effect=='circuit':
  raise ValueError('The mirror-channel set is not published in this edition.')
 elif effect in ('backdoor','lotus','dream','cinder'):
  lightAxis(bank,sc,shot,cam)
  current(bank,sc,'W17 .* water|W19 .* water|水鏡|水面.*波紋|回灯.*波',(.21,.11,0),.186,.015)
  if effect=='cinder':transport(bank,'W27.*(cinder|lava|magma|fall)',(.1,.23,-1.04))
 elif effect=='rain':
  current(bank,sc,'W15 water',(.052,.034,0.),.14,.015,1.25,.19);showers(bank,sc,cam)
 elif effect=='clock':spin_dial(bank,sc,cam)
 elif effect=='wheel':mill(bank,sc,shot)
 elif effect=='sunflower':
  # Wind at the very top of the stem has a longer period than that of the grass at ground level.
  key=cam.matrix_world.translation+cam.matrix_world.to_quaternion()@V((0,0,-.89))
  heads=[o for o in sc.objects if (o.location-key).length<.52 and o.type in ('MESH','EMPTY')and not o.parent and not o.hide_render]
  root=key-V((0,0,1.29))
  group_rot(bank,heads,root,'Y',lambda t,u:.013*sin(2.04*t-.27)+.0043*sin(5.18*t))
  print('SUNFLOWER',[(o.name)for o in heads[:5]],flush=True)
 elif effect=='onsen':
  current(bank,sc,r'^water$|^stream$|^foam$|湯気',(.13,.132,-.86),.212,.019,1.66,.132)
  transport(bank,'^steam$|湯気',(.057,.008,.235));transport(bank,'^stream$|^foam$',(.14,.124,-1.03))
 else:raise KeyError(effect)
