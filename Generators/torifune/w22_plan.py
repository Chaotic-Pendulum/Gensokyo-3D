"""Torifune, section 151. All coordinates here are sole positions in metres."""
from math import dist, ceil
import json

GATE = (0,10,0)
EYE = 1.60
# Patches are (key, xmin, xmax, ymin, ymax, walking level).
def decks():
    yield ("spine",-1.55,1.55,-18,8,0)
    yield ("court",-3.58,3.58,8,13,0)
    yield ("south",1.55,8.15,-9,-7,0)
    yield ("north",1.55,8.15,6,8,0)
    yield ("loft",5.85,8.15,-5.08,4.08,.96)
    for i in range(6):
        yield ("treadS",5.85,8.15,-7+.32*i,-7+.32*(i+1),round(.16*(i+1),4))
        yield ("treadN",5.85,8.15,6-.32*(i+1),6-.32*i,round(.16*(i+1),4))
    for i in range(5):
        yield ("woodstep",-1.75,1.75,13+.34*i,13+.34*(i+1),round(.16*(i+1),4))
    yield ("veranda",-3.65,3.65,14.7,16.5,.8)
    yield ("hall",-3.65,3.65,16.5,21.5,.8)
    yield ("station",-4.6,4.6,-23.65,-18,0)

def level(x,y):
    z=[p[-1] for p in decks() if p[1]-1e-7<=x<=p[2]+1e-7 and p[3]-1e-7<=y<=p[4]+1e-7]
    if not z:
        raise ValueError(('unfloored',x,y))
    return max(z)

def routes():
    forest=[(0,10.8,0),GATE,(0,9.1,0),(0,7,0),(0,0,0),(0,-8,0),(0,-12,0)]
    sample=[(0,-12,0),(0,-16.45,0),(0,-18,0),(0,-19.4,0),(0,-21.1,0),(1.65,-21.1,0)]
    worship=[GATE,(0,12.83,0)]+[(0,round(13+.34*(i+.5),3),round(.16*(i+1),3)) for i in range(5)]
    worship += [(0,15.6,.8),(0,16.5,.8),(0,18.6,.8),(0,19.25,.8)]
    east=[(0,-8,0),(7,-8,0),(7,-7.16,0)]
    east += [(7,round(-6.84+.32*i,3),round(.16*(i+1),3)) for i in range(6)]
    east += [(7,-3.1,.96),(7,1.1,.96),(7,3.9,.96)]
    east += [(7,round(4.24+.32*i,3),round(.16*(6-i),3)) for i in range(6)]
    east += [(7,6.16,0),(7,7,0),(0,7,0)]
    ways=dict(forest=forest,loft=east,shrine=worship,lab=sample,
              drum=[(0,-1.6,0),(-.91,-1.6,0)],lookback=[(0,18.6,.8),(-.65,18.6,.8)],
              dawn=[(0,-12,0),(.76,-12,0)])
    def room(key,cn,path,entry,note):
        return dict(id='W22_'+key,name=cn,status='built',floor=1,entry=entry,outside=path[0],
                    inside=path[-1],route=path,return_route=path[::-1],note=note)
    buildings=[
        dict(id="W22_bay",name="鸟船 · 密林舱",rooms=[
            room('forest','封闭生态试验林',forest,GATE,'从天鸟船神社前场跨梦境门槛进入共享生态舱。'),
            room('lab','南端巡测室',sample,(0,-18,0),'双扇滑门，两侧观察窗。去程起点为室外钢桥。')]),
        dict(id="W22_ame",name="天鸟船神社 · 舱内社",rooms=[
            room("shrine","祈航殿",worship,(0,16.5,.8),'五级木阶，敞开格扇，后部为同室祭台。')])]
    ways.update({'back_'+k:p[::-1] for k,p in list(ways.items())})
    return json.loads(json.dumps((ways,buildings)))

# eye, point of interest, focal length, focus plane, f number
SHOTS={
    'w22_green':((.76,-12,1.6),(-.54,5.5,5.22),22.4,15.8,5.6),
    'w22_root':((-.91,-1.6,1.60),(-3.37,1.27,1.77),37,2.62,5.6),
    'w22_altar':((-.65,18.6,2.4),(.13,11.4,2.48),26,6.7,5.6),
    'w22_watch':((1.65,-21.1,1.6),(-.39,-18.32,1.28),23.5,3.24,4.5)
}
SUN=(.748,.51,1.0)
def samples(path,step=.075):
    yield tuple(path[0])
    for a,b in zip(path,path[1:]):
        n=max(1,ceil(dist(a[:2],b[:2])/step))
        for i in range(1,n+1):
            x,y=(a[j]+(b[j]-a[j])*i/n for j in [0,1])
            yield x,y,level(x,y)
