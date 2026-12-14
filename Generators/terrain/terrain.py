"""Metric relief study, not production terrain. Each surface shares world-space samples.
The macro layout is an editable set of control points, not an authoritative map.
"""
from math import sin, cos, exp, atan2, hypot, sqrt, radians, floor, tau, fsum
from functools import lru_cache
from worldkit import WORLD, GEO, SPAN, layout, origin

DATA=layout()
SITES={s["id"]:s["xyz"] for s in DATA["sites"]}
CX,CY,WATER=SITES["mist"]
IX,IY,IZ=SITES["scarlet"]
RX,RY=DATA["island_radii"]
INSET=GEO["lake"]["water_inset"]
LAKE_SCALE=(DATA["waterline"][0][0]-CX)/(1.22*(1+.055*sin(.5)+.036*cos(.6)+.019))
SAMPLES=WORLD["grid"]["lod_spacing_m"]
CONTROL=list(dict.fromkeys(tuple(x) for x in list(SITES.values())+
    [p for r in DATA["routes"] if r["id"]!="loop" for p in r["points"]]))
def clip(t): return min(1,max(0,t))
def smooth(t):
    t=clip(t)
    return t*t*(3-2*t)
def mix(a,b,t):return a+(b-a)*t
def bell(x,y,cx,cy,rx,ry):return exp(-(((x-cx)/rx)**2+((y-cy)/ry)**2))

def fields(x,y):
    """Small fields with softened terrace shoulders."""
    q=(x+45*sin(y/330))/64
    t=q-floor(q)
    return 1.75*sin(y/168+x/260)+1.4*cos(x/362)+.38*(smooth(6*(t-.42))-t)

def ridge(x,y):
    """Folded spurs, with an incised, curving valley."""
    a=x+185*sin(y/462)+36*cos(y/159+x/245)
    b=y+103*sin(x/361)
    r=abs(sin(a/246)*cos(b/402)+.45*sin((a+b)/165))
    r2=abs(cos(a/61+.4*sin(b/76))*sin(b/119))
    cut=exp(-((x+4030-95*sin(y/325)) / 92)**2)
    return (r-.45)*104+(r2-.45)*19-64*cut+6*sin(a/26+b/63)

def forest(x,y):
    """Rolling humid forest floor, periodic bowls and small-scale drainage."""
    g=x+28*cos(y/103)+34*sin(y/195)
    return 8.6*cos(g/137)*sin(y/183)+2.1*sin(y/38+g/63)-3.6*exp(-14*sin(g/177)**2)

def bamboo(x,y):
    """A weakly tilted bed, with a directionally correlated ripple."""
    u=.75*x-.66*y
    v=.66*x+.75*y
    return 5.3*sin(u/310)+1.1*cos(v/76+.35*sin(u/87))+.21*sin(u/17)

def boundary(x,y):
    """East spur and the level shrine apron, with relief outside the retaining edge."""
    u=x+90*cos(y/160)
    return 13*cos(u/126)+20*sin(y/320+x/750)+3*sin(x/34)*cos(y/53)

def lake(x,y,ground):
    """Flatten to the same shore, then carve the bed and raise a near-shore island."""
    u=(x-CX)/1.22
    v=(y-CY)/.82
    a=atan2(v,u)
    radius=LAKE_SCALE*(1+.055*sin(3*a+.5)+.036*cos(5*a+.6)+.019*cos(9*a))
    d=hypot(u,v)-radius
    if d>185:return ground
    if d<0:
        bed=WATER-18*(1-exp(d/111))
        island=hypot((x-IX)/RX,(y-IY)/RY)
        if island<1.35:
            hill=IZ-(IZ-WATER)*smooth((island-.55)/.45)
            return mix(hill,bed,smooth((island-1)/.35))
        return bed
    ring_height=3+1.2*sin(2*a+.3)+.45*sin(7*a)
    shore=radius*(1/INSET-1)
    dry=WATER+ring_height*min(1,d/shore)+max(0,d-shore)*.024
    return mix(dry,ground,smooth((d-shore)/(185-shore)))

# Zones never select discrete height maps at tile borders. Vary the DETAIL only.
def weights(x,y):
    return (
        .63,
        1.9*bell(x,y,-3050,5510,2100,2130)+1.6*bell(x,y,-4000,2400,680,1060),
        1.38*bell(x,y,-3360,-335,1920,1600),
        1.3*bell(x,y,1900,-3900,1470,1550),
        1.6*bell(x,y,5010,470,1130,3060)
    )

@lru_cache(maxsize=131072)
def height(x,y):
    """An interpolated control surface for seam tests, site massing and the index map."""
    numerator=denominator=0.
    nearest=1e20
    for ax,ay,az in CONTROL:
        dx=x-ax
        dy=y-ay
        d2=dx*dx+dy*dy
        # Some markers refer to a water surface instead of the terrain below it.
        d2=max(d2,1e-15)
        if d2<nearest: nearest=d2
        # Steepen influence falloff beyond 1 km so the peak doesn't lift the village.
        w=1/(d2*(1+d2/1000000))
        numerator+=az*w
        denominator+=w
    base=numerator/denominator
    w=weights(x,y)
    detail=sum(v*fn(x,y) for v,fn in zip(w,(fields,ridge,forest,bamboo,boundary)) if v>.000001)
    raw=base+detail/sum(w)*smooth(sqrt(nearest)/285)
    if abs(x-CX)<1050 and abs(y-CY)<800:
        raw=lake(x,y,raw)
    sx,sy,sz=SITES["hakurei"]
    edge=max(abs(x-sx)-18,abs(y-sy-1)-19)
    if edge<23:raw=mix(sz,raw,smooth(edge/23))
    # The ridge and river are only a massing study. Never use this as a surveyed bed.
    return raw

def normal(x,y):
    d=WORLD['grid']['normal_step_m']
    v=(height(x-d,y)-height(x+d,y),height(x,y-d)-height(x,y+d),2*d)
    norm=sqrt(sum(c*c for c in v))
    return tuple(c/norm for c in v)

def edge_vertices(i,j,side,spacing,neighbor_spacing=None):
    """Emit edge positions in world space, oriented south→north or west→east.
    Matching flow: collapse the fine boundary to the coarser knots. The interior
    mesh must triangulate its last strip to these knots, using stitch_strip().
    """
    if side not in ('E','W','N','S'):raise ValueError("unknown side")
    pitch=max(spacing,neighbor_spacing or spacing)
    if spacing not in SAMPLES or pitch not in SAMPLES or (neighbor_spacing is not None and neighbor_spacing not in SAMPLES):
        raise ValueError("unsupported grid")
    x0,y0,_=origin(i,j)
    for n in range(round(SPAN/pitch)+1):
        x=x0+(SPAN if side=='E' else 0 if side=='W' else n*pitch)
        y=y0+(SPAN if side=='N' else 0 if side=='S' else n*pitch)
        yield (x,y,height(x,y)),normal(x,y)

def stitch_strip(inner,outer):
    """Zipper two parallel index chains ordered in the same direction.
    For the positive normal, outer is on the left when moving along inner.
    """
    i=j=0
    ni,nj=len(inner)-1,len(outer)-1
    if ni<=0 or nj<=0:raise ValueError('two nonempty edge spans required')
    while i<ni or j<nj:
        if j==nj or (i<ni and (i+1)*nj <= (j+1)*ni):
            yield inner[i],inner[i+1],outer[j]
            i+=1
        else:
            yield inner[i],outer[j+1],outer[j]
            j+=1
