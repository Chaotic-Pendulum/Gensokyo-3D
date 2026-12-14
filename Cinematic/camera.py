"""Pose and focus rig from the 24 fps shot list."""
import bpy, math
from math import pi,sin,cos
from mathutils import Vector as V,Quaternion as Q,Matrix as M,Euler as E
from cut import shots,tc,leads
from life import SceneMotion,smooth,unit
def pose(shot,origin,q,nominal,u):
    opt=shot.options
    curve=opt.get('ease',.29)
    x=u*(1-curve)+smooth(u)*curve
    if 'ramp' in opt:x=(1-math.exp(-opt['ramp']*u))/(1-math.exp(-opt['ramp']))
    phase=x-opt.get('center',.5)
    dx,dy,dz,radius=shot.movement
    side=q@V((1,0,0));front=q@V((0,0,-1))
    up=q@V((0,1,0))
    v=origin+side*(phase*dx)+front*(phase*dy)+V((0,0,dz*phase))
    fixed=origin+front*radius
    direction=(fixed-v).normalized()
    rot=q
    if radius>0:
        rot=front.rotation_difference(direction)@q
        rot=q.slerp(rot,opt.get('lock',.89))
    else:radius=nominal
    if 'roll'in opt:
        a,b=opt['roll'];rot=rot@Q((0,0,1),math.radians(a+(b-a)*x))
    if 'tilt'in opt:rot=rot@Q((1,0,0),math.radians(opt['tilt']))
    if 'pitch'in opt:rot=rot@Q((1,0,0),math.radians(opt['pitch']*phase))
    if 'turn'in opt:rot=rot@Q((0,1,0),math.radians(opt['turn']*phase))
    if shot.id=='38':
        seconds=u*(shot.frames-1)/24.
        v+=V((.016*sin(seconds*2.1),.75+1.64*seconds,.022*sin(2.39*seconds)))
        rot=Q((0,1,0),.00432*sin(2.042*seconds+.33))@rot
    focus=nominal
    if 'focus'in opt:
        a,b=opt['focus'];x2=smooth((u-.14)/.74);focus=1/((1-x2)/a+x2/b)
    return v,rot,max(.064,focus-phase*dy)
def rig(s,shot,blur):
    o=shot.options
    src=s.objects.get(shot.camera)
    if not src:raise ValueError(f'camera {s.name} {shot.camera}')
    assert src.type=='CAMERA'
    bpy.context.view_layer.update()
    m=src.matrix_world.copy()
    c=bpy.data.objects.new('Travelling · '+shot.id,src.data.copy());s.collection.objects.link(c);c.data.animation_data_clear()
    c.rotation_mode='QUATERNION';c.matrix_world=m;c.data.sensor_fit='HORIZONTAL'
    if 'focal'in o:c.data.lens=o['focal']
    if 'zoom'in o:c.data.lens*=o['zoom']
    if 'shift'in o:c.data.shift_y+=o['shift']
    if 'shiftx'in o:c.data.shift_x+=o['shiftx']
    if 'focus'in o or 'ap'in o:
        c.data.dof.use_dof=True;c.data.dof.focus_object=None
    if 'ap'in o:c.data.dof.aperture_fstop=o['ap']
    org=m.translation.copy();q=m.to_quaternion()
    dist=c.data.dof.focus_distance
    s.camera=c
    if not c.data.dof.use_dof:dist=max(shot.movement[3],10)
    if 'axis'in o:org=V(o['axis'][0]);q=(V(o['axis'][1])-org).to_track_quat('-Z','Y')
    if not all(math.isfinite(p) for p in [*org,*q]):raise RuntimeError('lens not finite')
    if blur:
        s.render.use_motion_blur=True;s.render.motion_blur_shutter=o.get('shutter',.425)
        for i in range(-1-leads.get(shot.id,0),shot.frames+1):
            pos,r,fd=pose(shot,org,q,dist,i/(shot.frames-1))
            c.location=pos;c.rotation_quaternion=r
            c.keyframe_insert(data_path='location',frame=i+1);c.keyframe_insert(data_path='rotation_quaternion',frame=i+1)
    else:s.render.use_motion_blur=False
    c.matrix_world=m
    def apply(i,u):
        pos,r,fd=pose(shot,org,q,dist,u)
        if blur:s.frame_set(i+1)
        c.location=pos;c.rotation_quaternion=r
        if c.data.dof.use_dof:c.data.dof.focus_distance=fd
        return [round(x,7)for x in [*pos,*r,c.data.lens,fd]]
    return c,apply
