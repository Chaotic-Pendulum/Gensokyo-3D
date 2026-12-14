"""Animate directional, sky, practical and reflected contributions in scene-linear light."""
import bpy,math
from mathutils import Vector as V
from life import smooth,unit,sin,cos,pi,math
def sky_anim(bank,sc,phase):
 source=sc.world
 world=source.copy();world.name='电影 · 流光';sc.world=world
 def restore():
  sc.world=source
  if not world.users:bpy.data.worlds.remove(world)
 bank.restore.append(restore)
 tree=world.node_tree;ns=tree.nodes;L=tree.links.new
 bg=next(x for x in ns if x.type=='BACKGROUND')
 obj=bg.inputs['Color'];raw=obj.links[0].from_socket if obj.is_linked else None
 sr=bg.inputs['Strength'];total=sr.default_value
 correction=ns.new('ShaderNodeMixRGB');correction.blend_type='MULTIPLY';correction.inputs[0].default_value=1.
 if raw:L(raw,correction.inputs[1])
 else:correction.inputs[1].default_value=tuple(obj.default_value)
 L(correction.outputs[0],obj);tint=correction.inputs[2]
 if phase=='stage':
  # Blend packed HDR skies from the two photographs of the same stage. Neither is a baked view of the scenery.
  sky=bpy.data.worlds.get('山气 · concert');mixed=None
  if sky:
   bg2=next(x for x in sky.node_tree.nodes if x.type=='BACKGROUND');tn=next(x for x in sky.node_tree.nodes if x.type=='TEX_ENVIRONMENT')
   if tn.image:
    coord=ns.new('ShaderNodeTexCoord');mp=ns.new('ShaderNodeMapping');img=ns.new('ShaderNodeTexEnvironment');img.image=tn.image
    src=next((n for n in sky.node_tree.nodes if n.type=='MAPPING'),None)
    if src:mp.inputs['Rotation'].default_value=src.inputs['Rotation'].default_value
    L(coord.outputs['Generated'],mp.inputs[0]);L(mp.outputs[0],img.inputs[0])
    second=ns.new('ShaderNodeBackground');L(img.outputs[0],second.inputs[0])
    second.inputs['Strength'].default_value=max(.004,bg2.inputs[1].default_value)
    out=next(x for x in ns if x.type=='OUTPUT_WORLD')
    mixed=ns.new('ShaderNodeMixShader')
    L(bg.outputs[0],mixed.inputs[1]);L(second.outputs[0],mixed.inputs[2]);L(mixed.outputs[0],out.inputs['Surface'])
    print('PAIR day strength',total,'night',second.inputs['Strength'].default_value,tn.image.name,flush=True)
  turn=next((q for q in ns if q.type=='MAPPING'),None)
  rot0=turn.inputs['Rotation'].default_value[2]if turn else 0.
  def stage(u):
   shade=smooth((u-.35)/.4)
   tint.default_value=(1.,1.-.39*shade,1.-.60*shade,1.)
   sr.default_value=total*(1.+.24*sin(u*1.4*pi)-.676*shade)
   if turn:turn.inputs['Rotation'].default_value[2]=rot0+u*1.16
   if mixed:mixed.inputs[0].default_value=smooth((u-.585)/.291)
   else:
    k=smooth((u-.54)/.43);tint.default_value=(1-.962*k,1.-.901*k,1.-.67*k,1.)
  return stage
 # Western colour temperature at the shrine, with a rose horizon and blue zenith.
 def dusk(u):
  pink=smooth((u-.14)/.6);late=smooth((u-.54)/.46)
  tint.default_value=(1.+.68*pink-1.294*late,1.-.208*pink-.402*late,1.-.434*pink+.368*late,1.)
  sr.default_value=total*max(.17,1.0-.355*pink-.462*late)
  for ramp in [v for v in ns if v.type=='VALTORGB']:
   vals=ramp.color_ramp.elements
   if not hasattr(dusk,'colors'):dusk.colors=[tuple(v.color)for v in vals]
   if len(vals)!=len(dusk.colors):continue
   for i,(e,x) in enumerate(zip(vals,dusk.colors)):
    a=1-i/max(1,len(vals)-1)
    e.color=(x[0]*(1.+pink*(1.64*a-.58)+late*.32),x[1]*(1.+pink*(.33*a-.21)),x[2]*(1.+.34*late+.28*(1.-a)*pink),1.)
 return dusk
def solstice(bank,sc,shot):
 stage=shot.project=='07'
 restore=bank.restore
 light=sky_anim(bank,sc,'stage'if stage else 'dusk')
 practical=[];emit=[]
 # Draw only lamps from the project's evening scene; the camera and all wood remain the morning originals.
 if stage:
  night=bpy.data.scenes.get('02 · 夏夜演奏')
  if night:
   for ob in [o for o in night.objects if o.type=='LIGHT'and o.data.type!='SUN' and o.name not in sc.objects]:
    dup=ob.copy();dup.data=ob.data.copy();sc.collection.objects.link(dup)
    practical.append((dup.data,dup.data.energy,smooth((ob.location[0]+20.)/15.)))
    bank.objects.append(dup)
  for m in bpy.data.materials:
   if not m.users or not m.node_tree or not any(name in m.name for name in ('灯纱','灯笼 · 朱','灯芯和纸','迟灯','火色')):continue
   for nd in m.node_tree.nodes:
    if nd.type not in ('BSDF_PRINCIPLED','EMISSION'):continue
    ctl=nd.inputs.get('Emission Strength') if nd.type=='BSDF_PRINCIPLED'else nd.inputs.get('Strength')
    if ctl and not ctl.is_linked and ctl.default_value>.01:
     e=ctl.default_value;emit.append((ctl,e))
     restore.append(lambda x=ctl,y=e:setattr(x,'default_value',y))
 print('SOLSTICE',shot.id,'practicals',len(practical),'emission',len(emit),'directions',len(bank.suns),flush=True)
 def sweep(t,u):
  if stage:
   a=u if shot.id=='45'else .922+.072*u
   light(a)
   for o,bas,power,col in bank.suns:
    if o.name!='晨日':continue
    d=smooth((a-.22)/.586)
    q=2.77*a
    alt=.364+.85*sin(a*pi*1.15)-.251*a
    v=V((cos(alt)*cos(q-.722),cos(alt)*sin(q-.722),sin(alt)))
    o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    o.data.color=(1,.764+.14*sin(a*pi*2)-.316*d,.496+.27*sin(a*pi*2)-.1*d)
    o.data.energy=power*(.99+.49*sin(1.28*pi*a))*(1-smooth((a-.477)/.296))
   for lamp,power,order in practical:
    lamp.energy=power*(.0002+.9998*smooth((a-.624-.124*order)/.08))
   for n,(nd,e)in enumerate(emit):
    nd.default_value=e*(.041+.959*smooth((a-.61-(n%7)*.018)/.07))
   sc.view_settings.exposure=bank.exposure+.33*smooth((a-.41)/.47)
  else:
   a=(.06+.715*smooth(u))if shot.id=='74'else (.775+.225*u)
   light(a)
   for o,bas,power,col in bank.suns:
    if o.name!='斜陽':continue
    alt=.132+.697*sin((.25+.68*a)*pi)-.172*a
    az=bas.z-.87+1.91*a
    o.rotation_euler=(pi*.5-alt,bas.y,az)
    o.data.color=(1.,.797-.483*a,.588-.458*a)
    o.data.energy=power*(1.-.854*smooth((a-.57)/.43))
   sc.view_settings.exposure=bank.exposure+.156*a
 bank.work.append(sweep)
