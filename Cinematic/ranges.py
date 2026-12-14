"""Bound a view down inside the basalt gorge. Never modify or simplify the packed world on disk."""
import bpy,math
from mathutils import Vector as V
from collections import Counter
def canyon(sc):
 # The stream camera moves only three metres along the shaded, 14 m deep crevice.
 # Keep the regional plane, immediate catchment, upstream details and sunlight.
 # The main waterfall and mountain-wide forest are filmed separately in 20/21.
 cam=sc.objects['g4_walk'];eye=cam.matrix_world.translation.copy()
 grid=[];hidden=[];world=0
 # Cache membership once; querying every object's users would scan every collection for every mesh.
 owners={}
 for col in bpy.data.collections:
  for item in col.objects:owners.setdefault(item.as_pointer(),[]).append(col.name)
 drops=[]
 for o in sc.objects:
  if o.hide_render or o.type in ('CAMERA','SPEAKER'):continue
  src=' '.join(owners.get(o.as_pointer(),[]))
  if o.type=='LIGHT'and o.data.type=='SUN':continue
  if o.type=='LIGHT':dis=(eye-o.matrix_world.translation).length
  else:
   if o.type=='EMPTY'and o.instance_type=='NONE':continue
   v=[o.matrix_world@V(c)for c in o.bound_box]
   dis=math.sqrt(sum(max(min(x[i]for x in v)-eye[i],eye[i]-max(x[i]for x in v),0.)**2 for i in range(3)))
  opaque=o.type=='MESH'
  nv=len(o.data.vertices)if opaque else 0
  remote_belt=('03 | 樹海' in src or '06 | 九天の滝'in src or 'TK4 'in src or 'NJ52 'in src or 'YA4 'in src)
  if remote_belt or (dis>229. and '02 | 八峰' not in src) or ('保存' in src and 'BE4 'not in src):
   hidden.append(o.name);drops.append(o);continue
  if opaque:grid.append([nv,o.name,len(o.data.polygons),src[:57],round(dis,1),[m.type for m in o.modifiers]])
  world+=nv
 for obj in drops:obj.hide_render=True
 grid.sort(reverse=True)
 return len(drops)
