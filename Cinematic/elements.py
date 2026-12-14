"""Small clocks for specific places. No overlays or projected stills."""
from life import *
from mathutils import Matrix as M
import functools
def newnode(nodes,kind):
 return nodes.new('ShaderNode'+kind)
def output_guard(layer,tree,new_nodes,connections):
 def reset():
  for nd in reversed(new_nodes):tree.nodes.remove(nd)
  for a,b in connections:tree.links.new(a,b)
 layer.restore.append(reset)
def current(bank,scene,match,vector=(.13,.035,.0),strength=.08,length=.018,scale=1.,breath=.04):
 # Drive the first and secondary normals at different phase velocities. This leaves contact foam/shore tint fixed.
 names=[]
 for m in bpy.data.materials:
  if not m.users or not m.node_tree or not re.search(match,m.name,re.I):continue
  nt=m.node_tree;nodes=nt.nodes;L=nt.links.new
  bs=[n for n in nodes if (n.type in ('BSDF_PRINCIPLED','BSDF_GLASS','BSDF_GLOSSY','BSDF_ANISOTROPIC'))and n.inputs.get('Normal')]
  if not bs:continue
  names.append(m.name);extra=[];rest=[]
  def mk(kind):
   a=newnode(nodes,kind);extra.append(a);return a
  g=mk('NewGeometry')
  a=mk('VectorMath');a.operation='MULTIPLY';a.inputs[1].default_value=(2.75*scale,6.8*scale,.86*scale)
  L(g.outputs['Position'],a.inputs[0])
  v=mk('VectorMath');v.operation='ADD';L(a.outputs[0],v.inputs[0])
  n=mk('TexNoise');n.noise_dimensions='4D';n.inputs['Scale'].default_value=1.64;n.inputs['Detail'].default_value=3.05
  n.inputs['Roughness'].default_value=.59;n.inputs['Distortion'].default_value=.201;L(v.outputs[0],n.inputs['Vector'])
  for node in bs:
   b=mk('Bump');b.inputs['Distance'].default_value=length;b.inputs['Strength'].default_value=strength;L(n.outputs['Fac'],b.inputs['Height'])
   inlet=node.inputs['Normal']
   if inlet.is_linked:
    src=inlet.links[0].from_socket;rest.append((src,inlet));L(src,b.inputs['Normal'])
   L(b.outputs[0],inlet)
  def stream(t,u,a=v.inputs[1],w=n.inputs['W']):
   a.default_value=(-vector[0]*t*scale*2.75,-vector[1]*t*scale*6.8,-vector[2]*t*scale*.86)
   w.default_value=.315+t*breath
  bank.work.append(stream)
  output_guard(bank,nt,extra,rest)
 print('SURFACES',names[:16],flush=True)
def current_time(bank,new_node,L):
 # World position minus the coordinates of an unrotated reference translates with the reference.
 # Reuse a single reference in all water shaders so changing time never edits material inputs or recompiles a tree.
 if not hasattr(bank,'clock'):
  ref=bpy.data.objects.new('秒針 · 位相',None);ref.empty_display_size=.05
  bank.scene.collection.objects.link(ref);bank.clock=ref;bank.objects.append(ref)
  bank.work.append(lambda t,u:setattr(ref,'location',(0.,0.,8*t)))
 tex=new_node('TexCoord');tex.object=bank.clock
 xyz=new_node('NewGeometry');delta=new_node('VectorMath');delta.operation='SUBTRACT'
 L(xyz.outputs['Position'],delta.inputs[0]);L(tex.outputs['Object'],delta.inputs[1])
 split=new_node('SeparateXYZ');L(delta.outputs[0],split.inputs[0])
 step=new_node('Math');step.operation='MULTIPLY'
 L(split.outputs[2],step.inputs[0]);step.inputs[1].default_value=.125
 return step.outputs[0]
def transport(bank,pattern,speed=(0,0,0),fall=False):
 # For the white water use an analytic time-of-flight coordinate. Its derivative increases towards the plunge pool.
 moved=[]
 for m in bpy.data.materials:
  if not m.users or not m.node_tree or not re.search(pattern,m.name,re.I):continue
  nt=m.node_tree;L=nt.links.new
  new=[];rest=[]
  def mk(s):
   n=newnode(nt.nodes,s);new.append(n);return n
  def scalar(op,a,b):
   n=mk('Math');n.operation=op
   for k,y in enumerate((a,b)):
    if isinstance(y,(int,float)):n.inputs[k].default_value=y
    else:L(y,n.inputs[k])
   return n.outputs[0]
  for tx in [q for q in nt.nodes if q.type=='TEX_NOISE']:
   if not tx.inputs['Vector'].is_linked:continue
   ps=tx.inputs['Vector'].links[0].from_socket
   inlet=tx.inputs['Vector'];rest.append((ps,inlet))
   if fall:
    # Feed a common, continuous phase into the original anisotropic spray shader.
    g=mk('NewGeometry');c=mk('SeparateXYZ');L(g.outputs['Position'],c.inputs[0])
    d=scalar('MAXIMUM',scalar('SUBTRACT',845.,c.outputs[2]),2.2)
    flight=scalar('MULTIPLY',scalar('SQRT',d,0),.45152364)
    # z at the emission time, accelerated droplet sheets. Flow in time, not a repeated UV tile.
    clock=current_time(bank,mk,L)
    offset=scalar('MULTIPLY',scalar('SUBTRACT',clock,flight),6.65)
    combine=mk('CombineXYZ')
    orig=mk('SeparateXYZ');L(ps,orig.inputs[0]);L(orig.outputs[0],combine.inputs[0]);L(orig.outputs[1],combine.inputs[1]);L(offset,combine.inputs[2]);L(combine.outputs[0],inlet)
   else:
    q=mk('VectorMath');q.operation='ADD';L(ps,q.inputs[0]);L(q.outputs[0],inlet)
    clock=current_time(bank,mk,L)
    line=mk('VectorMath');line.operation='SCALE';line.inputs[0].default_value=tuple(-a for a in speed)
    L(clock,line.inputs['Scale']);L(line.outputs[0],q.inputs[1])
  if rest:
   moved.append(m.name);output_guard(bank,nt,new,rest)
 print('ADVECTION',moved[:21],flush=True)
def keymove(bank,item,fn):
 base=item.matrix_world.copy()
 def go(t,u):item.matrix_world=fn(t,u)@base
 bank.work.append(go);bank.restore.append(lambda:setattr(item,'matrix_world',base))
def centre(o):return o.matrix_world@(sum((V(c)for c in o.bound_box),V())/8.)
def group_rot(bank,things,central,axis,f):
 data=[(o,o.matrix_world.copy())for o in things]
 pre=M.Translation(central);post=M.Translation(-V(central))
 def move(t,u):
  q=pre@M.Rotation(f(t,u),4,axis)@post
  for ob,ma in data:ob.matrix_world=q@ma
 bank.work.append(move);bank.restore.append(lambda:[setattr(ob,'matrix_world',ma)for ob,ma in data])
def torrent(bank,sc,shot):
 transport(bank,'^散水|^水膜|^飛沫',fall=True)
 transport(bank,'^水煙|逆光の飛沫|白い縁|滝霧',(.029,.018,.068))
 transport(bank,'峰雲|稜線.*雲間',(.018,.004,.002))
 transport(bank,'溢水|雪代|瀑壺',(.24,-1.65,.0))
 # Advect the spray plumes, curl each outer lip separately and disturb the lower filaments.
 jets=[];clouds=[]
 for o in sc.objects:
  name=o.name
  if o.type!='MESH':continue
  if name.startswith(('薄い水膜','自由落下')) and shot.id=='20':
   ar=xyz(o)
   if len(ar)<30 or max(ar[:,2])<700 or np.ptp(ar[:,2])<140:continue
   age=np.sqrt(np.maximum(842.5-ar[:,2],.1)/4.905)
   x=ar[:,0];amt=np.minimum(1.,age*.146)**1.73
   jets.append((o,ar,age,amt,x*.158+ar[:,1]*.15+5.3*len(jets)))
   bank.restore.append(lambda o=o,ar=ar:change(o,ar))
  if name.startswith(('水煙 |','逆光の飛沫','白い縁','滝霧','峰雲 |')):
   clouds.append(o);j=len(clouds)
   wide=name.startswith('峰雲')
   keymove(bank,o,lambda t,u,j=j,a=wide: M.Translation((42*t,6*t,9*sin(1.11*t))if a else (1.15*t+2*sin(1.3*t+j),.58*t,t*1.74+1.15*sin(j+t*1.6))))
 def waves(t,u):
  for o,ar,age,scale,phase in jets:
   w=ar.copy();v=age-t
   w[:,0]+=scale*(2.21*np.sin(v*3.82+phase)+.57*np.cos(v*6.73-phase*.454))
   w[:,1]+=scale*(.92*np.sin(v*5.08+phase*.7)+1.32*np.cos(3.71*v-phase))
   w[:,2]+=scale*.94*np.cos(v*4.9+phase)
   change(o,w)
 if jets:bank.work.append(waves)
 print('FALL',len(jets),'spray',len(clouds),flush=True)
def orrery(bank,sc):
 planets=[o for o in sc.objects if '黄道帯' in o.name]
 if not planets:return
 center=centre(planets[0])
 move=[o for o in sc.objects if o.type=='MESH' and any(x in o.name for x in ['遊環','星度','遊星','緯線','経線','地球','黄道帯'])and(centre(o)-center).length<.366]
 group_rot(bank,move,center,V((.315,.161,1)).normalized(),lambda t,u:.472*t)
 print('ORBIT',len(move),list(center),flush=True)
def apply(bank,sc,shot,cam):
 effect=shot.options['effect']
 if effect=='canal':
  current(bank,sc,r'柳川.*反波|柳橋.*川面|柳橋.*水面',(.31,-.028,0),.196,.021)
 elif effect=='rill':
  current(bank,sc,'GF4 自由水面|雪代 .*浅瀬|G4 薄い飛水|G4 白花|逆光の飛沫',(.53,-1.94,0),.29,.067,1.21,.14)
  transport(bank,'GF4 自由水面|雪代 .*浅瀬|G4 白花|GF4 渓の飛沫',(.1,-1.67,0))
 elif effect=='ripple':
  current(bank,sc,r'水鏡|\bwater$|[ ·|]water$|春汛 .*水面|池春水|月影 .*水膜|引水|水と影|夕照と水面|水光 · 瀬|湧き水|湛水|縁の薄流|16 [|｜].*碧|freshwater',(.129,.07,0),.201,.011,.94,.121)
 elif effect=='lake':
  current(bank,sc,'雾之湖.*水|雾之湖.*透',(-.31,.18,0),.126,.04,.32,.096)
  transport(bank,'雾之湖.*风切|雾之湖.*透水',(.13,.06,.0))
  transport(bank,'水面低雾|昼雾.*远岸',(.018,.002,.001))
 elif effect=='torrent':torrent(bank,sc,shot)
 elif effect=='orrery':orrery(bank,sc)
 elif effect=='incense':
  transport(bank,'水煙|香煙|香炉|沈香|香烟|白檀',(.064,.023,.266))
 else:
  import farfx
  farfx.apply(bank,sc,shot,cam)
