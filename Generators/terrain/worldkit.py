"""Shared metric coordinates and topology tools. Python 3.10+, standard library only."""
from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def load(name):
    return (json.loads((ROOT / name).read_text(encoding="utf-8-sig"),
                       parse_constant=lambda v: int(v)))


def save_json(path, data):
    path = Path(path)
    path.parent.mkdir(exist_ok=True, parents=True)
    temp = path.with_suffix(".part")
    temp.write_text(json.dumps(data, ensure_ascii=False, allow_nan=False, indent=2) + "\n",
                    encoding="utf-8")
    temp.replace(path)


WORLD = load("world.json")
STUDY = load("博丽神社_试景01.json")
GEO = load("地理草案.json")
SPAN = WORLD["grid"]["span_m"]
TOL = WORLD["tolerance"]


def tile_of(x, y):
    """East and north boundary points belong to the next cell, even below zero."""
    return math.floor(x/SPAN), math.floor(y/SPAN)


def origin(i, j):
    return (i*SPAN, j*SPAN, 0.0)


def sector_of(i, j):
    n = WORLD["grid"]["sector_tiles"]
    return i//n, j//n


def tile_id(i, j, domain="surface"):
    return f"{domain}/{i:+05d}_{j:+05d}"


def to_world(local, anchor, yaw_deg=0):
    x,y,z = local
    a,b,c = anchor
    t = math.radians(yaw_deg)
    return (a+x*math.cos(t)-y*math.sin(t), b+x*math.sin(t)+y*math.cos(t), c+z)


def to_local(point, anchor, yaw_deg=0):
    return to_world(tuple(p-a for p,a in zip(point,anchor)), (0,0,0), -yaw_deg)


def seed(*parts):
    """Stable 64-bit seed. Never use a salted Python hash or a global random stream."""
    payload = json.dumps([WORLD["grid"]["world_seed"],*parts],
                         separators=(",",":"),ensure_ascii=False,allow_nan=False)
    return int.from_bytes(hashlib.blake2b(payload.encode(),digest_size=8).digest(),"little")


def sample_key(namespace, x_cell, y_cell, slot=0, domain="surface"):
    return seed(domain, namespace, x_cell, y_cell, slot)


def unique_samples(i,j,namespace, pitch=8,domain="surface"):
    """Sample the same global candidate cells on both sides. Only the root's owner emits."""
    if pitch <= 0:
        raise ValueError("positive pitch needed")
    x0,y0,_=origin(i,j)
    for gx in range(math.floor(x0/pitch)-1, math.ceil((x0+SPAN)/pitch)+1):
        for gy in range(math.floor(y0/pitch)-1,math.ceil((y0+SPAN)/pitch)+1):
            key=sample_key(namespace,gx,gy,domain=domain)
            u,v=(key>>32)/2**32,(key&0xffffffff)/2**32
            x,y=(gx+u)*pitch,(gy+v)*pitch
            if tile_of(x,y)==(i,j):
                yield f"{key:016x}",x,y


def length(points):
    return math.fsum(math.dist(a,b) for a,b in zip(points,points[1:]))


def lake_lines(geo, positions):
    """Plan-view path over undulating ground. Rescale XY only, preserving surveyed Z."""
    params=geo["lake"]
    n=params["samples"]
    if n<32 or n%4 or not (0 < params["water_inset"] < 1):
        raise ValueError("湖岸采样数必须不少于 32 且为 4 的倍数。内缩系数需在 0 和 1 之间")
    cx,cy,z=positions[params["site"]]
    unit=[]
    for i in range(n):
        a=math.tau*i/n
        r=1+0.055*math.sin(3*a+.5)+0.036*math.cos(5*a+.6)+0.019*math.cos(9*a)
        unit.append((1.22*r*math.cos(a),.82*r*math.sin(a),
                     z+3.0+1.2*math.sin(2*a+.3)+.45*math.sin(7*a)))
    unit.append(unit[0])
    def loop(k):
        return [(cx+k*x,cy+k*y,h) for x,y,h in unit]
    lo,hi=0.,params["walk_m"]
    for _ in range(55):
        k=(lo+hi)/2
        if length(loop(k)) < params["walk_m"]:
            lo=k
        else:
            hi=k
    walk=loop((lo+hi)/2)
    water=[(cx+(x-cx)*params["water_inset"],cy+(y-cy)*params["water_inset"],z)
           for x,y,h in walk]
    return walk,water


def poly_inside(p, poly):
    x,y=p[:2]
    odd=False
    for a,b in zip(poly,poly[1:]):
        if (a[1]>y)!=(b[1]>y) and x < (b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]:
            odd=not odd
    return odd


def describe_path(kind,id_,name,points):
    run=[0.]
    climb=desc=0.
    for a,b in zip(points,points[1:]):
        ds=math.dist(a,b)
        run.append(run[-1]+ds)
        climb+=max(0,b[2]-a[2])
        desc+=max(0,a[2]-b[2])
    return dict(id=id_,name=name,kind=kind,points=[list(map(lambda x:round(x,5),p)) for p in points],
                chainage_m=[round(s,4) for s in run],
                distance_m=round(run[-1],4),ascent_m=round(climb,3),
                descent_m=round(desc,3),
                minutes={k:round(run[-1]/v/60,3) for k,v in
                    (("walk",WORLD["body"]["walk_speed_mps"]),("slow",WORLD["body"]["slow_walk_mps"]))}
                    if kind=="path" else None)


def layout(geo=GEO):
    coords={s["id"]:s["xyz"] for s in geo["sites"]}
    walk,water=lake_lines(geo,coords)
    coords.update(inlet=water[geo["lake"]["samples"]//4],lake_gate=walk[geo["lake"]["samples"]//2])
    def resolve(route):
        return [coords[p] if isinstance(p,str) else p for p in route["path"]]
    routes=[describe_path("path",r["id"],r["name"],resolve(r)) for r in geo["routes"]]
    routes.append(describe_path("path","loop","环湖步道",walk))
    river=geo["river"]
    routes.append(describe_path("water",river["id"],river["name"],resolve(river)))
    sites=[]
    for s in geo["sites"]:
        ij=tile_of(*s["xyz"][:2])
        sites.append({**s,"tile":tile_id(*ij),"ij":list(ij),
                      "offset_m":to_local(s["xyz"],origin(*ij))})
    return dict(version=geo["version"], state=geo["state"],extent_m=geo["extent_m"],
                sites=sites,zones=geo["zones"],routes=routes,
                waterline=[[round(f,5) for f in p] for p in water],
                island_radii=geo["lake"]["island_radii"])


def locate_on_route(route, distance_m):
    """Interpolate at 3D station. Use before clipping by grid so props never restart."""
    import bisect
    ss=route["chainage_m"]
    i=max(0,min(len(ss)-2,bisect.bisect_right(ss,distance_m)-1))
    t=max(0,min(1,(distance_m-ss[i])/(ss[i+1]-ss[i])))
    return tuple(a+(b-a)*t for a,b in zip(route["points"][i],route["points"][i+1]))


def angle_xy(a,b,anchor):
    av=[a[i]-anchor[i] for i in (0,1)]
    bv=[b[i]-anchor[i] for i in (0,1)]
    c=sum(x*y for x,y in zip(av,bv))/(math.hypot(*av)*math.hypot(*bv))
    return math.degrees(math.acos(min(1,max(-1,c))))
