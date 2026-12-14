"""Strangler architecture, leaf prototypes, shade and edge planting."""
from w22_mesh import *
from w22_plan import decks
ROOT="06 侵入回水器的母树"
TREES="07 次生林"
BED="08 暗渠植床"
TINY="09 近物与闪蝶"
def leaf(g,m,p,angle,L,W,rise,droop,n=5,vein=False,curl=.14):
    v=(cos(angle),sin(angle),0); h=(-v[1],v[0],0)
    rows=[];mid=[]
    for j in range(n+1):
        t=j/n
        q=point(p,v,Z,L*t,L*(rise*t-droop*t*t))
        w=W*(.032+.968*sin(pi*t)**.81)*(.85+.25*t)
        t1=curl*sin(6*t+angle)+.084*sin(20*t)
        rows.append([point(q,h,Z,-w,w*(.18-t1)),q,point(q,h,Z,w,w*(.18+t1))])
        mid.append(add(q,(0,0,.002)))
    # Order so that the upper surface points up.
    g.strip(m,[r[::-1] for r in rows])
    if vein:g.tube('vein',mid,[W*(.048-.041*j/n) for j in range(n+1)],5)
    return mid

def types(w):
    rng=Random(151)
    # A twig fans out into five leaf files. All instance origins are growth nodes.
    for i in range(5):
        g=w.prototype('crown'+str(i))
        for j in range(5):
            a=tau*(j+rng.random()*.47)/5
            p=mul(Z,rng.uniform(.06,.39))
            q=point(p,(cos(a),sin(a),0),Z,rng.uniform(.43,.82),rng.uniform(.017,.31))
            g.rod('twig',O,q,.016,6,.004)
            for k in range(9):
                t=.19+k*.1
                leaf(g,rng.choice([('fern','jade','bay'),('lime','bay','jade'),('fern','bay','lime'),('deep','jade','bay'),('bay','fern','lime')][i]),
                     mul(q,t),a+(-1)**k*rng.uniform(.56,1.21),rng.uniform(.231,.48),rng.uniform(.068,.145),rng.uniform(.12,.65),rng.uniform(.31,.79),3)
    for i in range(4):
        g=w.prototype('nest'+str(i))
        for j in range(16):
            t=(j+.5)/16
            leaf(g,rng.choice(['jade','bay','fern','lime'] if j>6 else ['deep','jade','bay']),
                 O,2.4*j+i,rng.uniform(.6,.98)*(1-.81*t),rng.uniform(.058,.122),.69+3.78*t**1.65,.71+.78*t,9,True,.354)
        for j in range(5):
            a=j*2.4
            g.rod('ochre',O,(.045*cos(a),.045*sin(a),.412),.009,5,.004)
    for i in range(3):
        g=w.prototype('fern'+str(i))
        for j in range(6):
            a=tau*(j+rng.random()*.45)/6
            mid=leaf(g,'bay',O,a,rng.uniform(.38,.74),.008,rng.uniform(.84,1.95),.902,12)
            for k,p in enumerate(mid[1:-1]):
                for s in (-1,1):
                    leaf(g,('fern','lime','jade')[i],p,a+s*(1.23-k*.033),.021+.126*sin((k+2)*pi/13),.023,.31,.392,3)
    for i in range(3):
        g=w.prototype('reed'+str(i))
        for j in range(19):
            angle=rng.random()*tau
            leaf(g,rng.choice(['vein','bay','fern','reed']),O,angle,rng.uniform(.072,.487),rng.uniform(.009,.029),rng.uniform(1.19,3.1),1.12,4)
    for i in range(3):
        g=w.prototype('bloom'+str(i))
        for j in range(7):
            leaf(g,'jade' if j%2 else 'bay',O,j*2.4,.274+rng.random()*.39,.106,1.87,.935,6,True)
        for j in range(3):
            a=j*2.094+i
            q=(.291*cos(a),.291*sin(a),.914+rng.random()*.347)
            g.rod('fern',O,q,.011,6)
            for k in range(9):
                t=.734+k*.03
                p=mul(q,t)
                leaf(g,('coral','pearl','ochre')[i] if k<7 else 'pollen',p,a+pi*k,.175-.011*k,.052-.003*k,.33,.144,4)
    for i in range(3):
        g=w.prototype('ivy'+str(i))
        for k in range(7):
            leaf(g,('bay','lime','jade')[i],O,k*2.4+i,.121+.044*sin(k),.061,.24,-.21*sin(k),4)

def trunk(g,P,m='bark',n=18,div=5,groove=.118,flat=1):
    path=smooth(P,div)
    g.tube(m,[q[:3] for q in path],[max(.003,q[3]) for q in path],n,groove,flat,phase=P[0][0]*6)
    return path

def fig(w):
    g=w.part(ROOT,'01 绞榕与悬跨根')
    bark=w.part(ROOT,'02 纵脊与共生根')
    crown=w.part(ROOT,'03 树梢与受力分岔')
    vines=w.part(ROOT,'04 垂帘与缠藤')
    rng=Random(22082)
    # Roots go OVER the upper flange and tuck in at the foot of the cylindrical filter.
    paths=[
      [(-5.12,3.12,3.46,1.76),(-5.16,3.02,5.63,1.56),(-4.45,3.46,7.39,1.22),(-5.29,3.13,10.16,1.04),(-5.1,2.48,12.09,.72),(-3.21,2.25,14.58,.36),(-2.81,4.67,16.14,.073)],
      [(-4.86,2.86,7.72,.95),(-4.34,2.25,5.74,.91),(-3.75,1.48,4.02,.74),(-3.04,1.02,3.56,.56),(-2.798,.753,2.64,.51),(-2.47,.29,1.85,.39),(-2.19,.04,1.11,.31),(-2.32,-.65,.41,.241),(-2.12,-1.84,.04,.18),(-1.86,-3.24,-.35,.078)],
      [(-4.95,2.65,6.583,.827),(-5.239,2.07,4.67,.693),(-5.57,1.393,4.3,.549),(-6.5,1.01,3.637,.542),(-7.184,.768,3.01,.423),(-7.81,.34,1.326,.398),(-7.299,-.61,.315,.28),(-8.12,-2.263,-.011,.23),(-9.68,-3.15,-.66,.103)],
      [(-5.94,3.06,5.78,.82),(-6.6,3.333,4.139,.931),(-7.658,3.637,2.09,.823),(-8.15,3.96,.51,.66),(-10.28,3.51,-.67,.36)],
      [(-5.833,4,5.67,.76),(-6.33,4.83,4.59,.84),(-6.56,5.84,4.05,.69),(-5.75,6.08,2.28,.59),(-5.37,6.41,.43,.45),(-6.66,7.48,-.62,.23)],
      [(-4.34,3.82,6.96,.524),(-3.91,4.93,4.214,.78),(-3.42,5.76,3.62,.65),(-2.907,6.14,1.02,.58),(-2.53,6.94,.238,.38),(-2.731,7.93,-.48,.21)],
      [(-5.476,2.56,10.58,.935),(-3.78,1.381,8.613,.776),(-2.36,.565,8.02,.653),(-.57,-.89,7.32,.545),(1.68,-1.82,6.83,.446),(3.04,-2.913,5.307,.438),(3.64,-3.164,2.81,.384),(3.26,-4.156,1.04,.342),(3.81,-5.407,.281,.241),(4.6,-6.443,-.54,.086)],
      [(-5.46,2.89,11.51,.65),(-7.9,1.891,10.92,.73),(-9.32,.527,10.516,.482),(-10.88,-2.931,11.72,.347),(-10.4,-5.12,11.82,.077)],
      [(-4.97,3.141,8.32,.64),(-4.04,5.33,9.27,.576),(-2.91,7.03,10.27,.27),(-3.34,10.21,12.131,.095)],
      [(-2.902,.87,2.93,.266),(-3.73,.714,2.882,.177),(-4.09,.793,2.423,.146),(-4.229,.626,1.619,.098),(-4.73,.505,.471,.128),(-4.92,.09,-.442,.036)],
      [(-3.18,.941,3.51,.294),(-2.53,1.263,3.163,.306),(-2.169,1.837,1.83,.251),(-2.405,2.83,.39,.227),(-1.955,3.549,.008,.166),(-2.29,4.832,-.37,.061)],
      [(-2.18,.021,1.12,.19),(-2.873,-.461,.69,.162),(-3.084,-1.45,.354,.135),(-3.98,-1.796,.193,.11),(-4.43,-2.692,-.573,.06)],
      [(3.659,-3.167,2.973,.243),(4.173,-2.948,1.431,.231),(4.234,-2.193,.481,.193),(4.79,-1.143,.216,.151),(4.63,.63,-.53,.049)],
      [(3.282,-4.073,1.146,.246),(2.76,-4.396,.472,.214),(2.42,-4.91,.138,.182),(2.14,-6.625,-.422,.054)]]
    for idx,P in enumerate(paths):
        path=trunk(g,P,'bark' if idx%3 else 'root',30 if idx<7 else 18,7,.143)
        # A transported frame along the centreline keeps the raised strands in contact on curves.
        normals=[]
        for i,q in enumerate(path):
            d=norm(sub(path[min(i+1,len(path)-1)],path[max(0,i-1)]))
            if not normals or abs(dot(v,d))>.989:v=frame(d)[0]
            else:v=norm(sub(v,mul(d,dot(v,d))))
            normals.append((v,cross(d,v)))
        for j in range(8 if idx<7 else 4):
            ps=[];rs=[]
            for i,(q,(v,b)) in enumerate(zip(path,normals)):
                a=j*.774+.35*sin(.147*i+idx)+i*.011
                r=q[3]*(.872+.103*sin(i*.18+j))
                ps.append(point(q[:3],v,b,r*cos(a),r*sin(a)))
                rs.append(max(.006,q[3]*(.105+.074*cos(j+idx))*(.29+.71*sin(i*pi/(len(path)-1)))))
            bark.tube(rng.choice(['root','bark','twig','root']),ps,rs,9,.055)
            if j%2==0:
                for i in range(4,len(ps)-2,rng.randint(6,11)):
                    p=ps[i]
                    if p[2]<.06:continue
                    w.plant('ivy'+str(rng.randrange(3)),p,rng.uniform(.94,2.28),rng.random()*tau,rng.uniform(-1.1,1.1))
                    bark.oval('moss',p,(rs[i]*1.36+.027,rs[i]+.045,rs[i]*1.29+.059),8,5)
        if idx in (0,6,7,8):
            for i in range(6,len(path),4):
                p=path[i][:3]
                if p[2]<7:continue
                a=rng.random()*tau
                q=add(p,(rng.uniform(1.25,3.07)*cos(a),rng.uniform(1.45,3.28)*sin(a),rng.uniform(.55,1.963)))
                if abs(q[0])>11:q=(q[0]*.81,q[1],min(11.85,q[2]))
                q=(*q[:2],min(q[2],16.12-.029*q[0]*q[0]))
                branch(crown,w,p,q,rng,1.3)
    # Aerial curtains stop above the walking lane; a small number become woody props.
    for pathid in (6,7,8):
        path=smooth(paths[pathid],10)
        for j in range(29):
            i=rng.randrange(5,int(len(path)*.59))
            x,y,z,r=path[i]
            L=min(rng.uniform(.62,6.52),z-(5.81 if abs(x)<2.1 else .07))
            if L<.43:continue
            for k in range(rng.randint(1,4)):
                l=L*rng.uniform(.57,1)
                a=rng.random()*tau
                pts=[(x+.11*sin(a+(.72*t)),y+.087*cos(a-.37*t),z-l*t/12) for t in range(13)]
                vines.tube('twig' if j%2 else 'root',pts,[.022*(1-.073*t) for t in range(13)],6)
                if k==0 and j%4==1:
                    for q in pts[::2]:w.plant('ivy'+str(j%3),q,1.3,a)
    # Tributaries, small roots spanning the grating only; none climb through the walking surface.
    for j in range(63):
        x,y,z,r=rng.choice([rng.choice(p[-3:]) for p in [paths[1],paths[9],paths[10],paths[11],paths[12]]])
        q=(min(-1.724,x+rng.uniform(-1.3,1.25)) if x<0 else max(2,x+rng.uniform(-.86,.78)),y+rng.uniform(-2.28,1.337),-.43)
        b=lerp((x,y,z),q,.55)
        mid=add(b,(rng.uniform(-.086,.072),.074,.08))
        trunk(bark,[(x,y,z,.061),(*mid,.03),(*q,.009)],'root' if j%2 else 'twig',7,4)
    for x,y,z,s in [(-3.235,.863,3.521,1.01),(-2.74,.681,2.46,.65),(-4.03,.744,2.512,.396),
                    (-5.63,1.09,4.55,1.29),(-6.91,.623,3.01,.88),(3.54,-3.12,3.01,1.32),
                    (-2.248,-.54,.447,.47),(-2.18,-1.67,.138,.285),(-4.883,2.016,5.67,1.265)]:
        w.plant('nest1',(x,y,z),s,rng.random()*tau,.41)

def branch(g,w,p,q,rng,s):
    mid=add(lerp(p,q,.57),(rng.uniform(-.23,.24),rng.uniform(-.14,.23),-.142))
    trunk(g,[(*p,.107*s),(*mid,.065*s),(*q,.016*s)],'twig',8,3,.06)
    w.plant('crown'+str(rng.randrange(5)),q,s,rng.random()*tau,rng.uniform(-.48,.48))
    for j in (-1,1):
        r=lerp(q,mid,.26)
        b=add(r,(j*rng.uniform(.55,1.25)*s,rng.uniform(-.91,.89)*s,rng.uniform(-.46,.75)))
        g.rod('twig',r,b,.039*s,7,.009*s)
        w.plant('crown'+str(rng.randrange(5)),b,s*rng.uniform(.71,1.05),rng.random()*tau,rng.uniform(-.61,.61))


def ground(x,y):
    # Keep a shallow depression below every built surface, including the hidden return.
    u=max(0,min(1,(abs(x)-3.25)*.48))
    if -10<y<9 and x>1.5:u*=max(0,min(1,(x-8.41)*.66))
    if 8<=y<=22 and abs(x)<4.45:u=0
    if y<-17 and abs(x)<5:u=0
    return -.407+.03*sin(2.9*x+1.27*y)+.034*cos(y*2.57-.86*x)+u*(.73+.492*sin(.73*x+.61*y)+.316*cos(y*1.033-x*.73)+.099*cos(2.21*x-1.43*y))
def bed(w):
    earth=w.part(BED,'01 多层植床')
    rng=Random(1551)
    geo=[]
    # Four separate tiles leave an actual trench in the soil. Their shared edges have the same samples.
    Xs=[-15.71,-3.02,-1.51,15.71];Ys=[-23.99,-15.045,8.045,29.98]
    for i in range(3):
        for j in range(3):
            if (i,j)==(1,1):continue
            x1,x2=Xs[i:i+2];y1,y2=Ys[j:j+2]
            nx=round((x2-x1)/.31);ny=round((y2-y1)/.31)
            rows=[]
            for b in range(ny+1):
                y=y1+(y2-y1)*b/ny
                row=[]
                for a in range(nx+1):
                    x=x1+(x2-x1)*a/nx
                    row.append((x,y,ground(x,y)))
                rows.append(row)
                if b and b<ny:geo+=row[1:-1]
            earth.strip('loam',rows)
    rocks=w.part(BED,'02 塌边与附苔')
    for p in rng.sample(geo,416):
        x,y,z=p
        if blocked(x,y,.44) or abs(x)>14.43 or not -23.23<y<29.22:continue
        r=rng.uniform(.11,.72)
        rocks.oval('moss' if rng.random()<.48 else 'stone',p,(r*.87,r*.654,r*rng.uniform(.42,.98)),8,5)
    rng.shuffle(geo)
    n=0
    for x,y,z in geo:
        if blocked(x,y,.122) or abs(x)>14.12 or y>28.73 or y<-22.72:continue
        if abs(x+5.08)<2.39 and .82<y<5.98:continue
        d=min([max(a-x,x-b,c-y,y-d) for _,a,b,c,d,_ in decks()])
        # Cleared edge, then a dense belt, then loose groups of tall colonies.
        if d>1.29 and rng.random()>.43+.24*sin(x*.93+y*.41):continue
        k=rng.choices(['nest','fern','reed','bloom'],[31,18,40,11])[0]
        size=min(.62+d*.61,rng.uniform(.56,1.79))
        if d<.44:
            size*=.79
            if k=='bloom':size=min(.71,size)
        if k=='bloom' and d>1.4:size*=.77
        w.plant(k+str(rng.randrange(3)),(x,y,z-.024),size,rng.random()*tau)
        n+=1
        if n>=1720:break
    # Rail-side, pipe-side and landing pockets are authored independently from the broad planting.
    for x,y,s in [(-1.86,-11.06,.89),(-2.07,-9.537,1.48),(-2.22,-7.602,1.05),
                  (-2.21,-5.186,1.07),(-3.44,-2.58,.67),(-3.61,-.38,.54),(-1.922,3.681,.968),
                  (2.128,-10.023,1.06),(2.731,-5.231,.78),(2.18,1.71,1.36),(2.137,4.163,1.166),
                  (4.26,9.81,1.664),(-4.16,10.2,1.522),(5.16,-1,1.21)]:
        z=-.231 if -3<x<-1.55 and y>-15 else ground(x,y)-.02
        w.plant('nest3',(x,y,z),s,1)
        w.plant('bloom0',(x+.115,y+.158,z-.019),s*.885,2)
        for i in range(5):
            w.plant('reed'+str(i%3),(x+rng.uniform(-.23,.23),y+rng.uniform(-.33,.33),z-.018),s*rng.uniform(.44,.97),i)
    # Curled litter on the plates and against the brass curb.
    litter=w.part(TINY,'01 旧叶与散籽','trim')
    for j in range(482):
        y=rng.uniform(-17.7,12.68)
        x=rng.choice([-1,1])*(.72+.568*rng.random()**.44)
        if y>8:x*=1.93
        p=(x,y,.002)
        a=rng.uniform(0,tau);L=rng.uniform(.047,.168)
        leaf(litter,rng.choice(['straw','reed','cypress','cedar','bay']),p,a,L,L*.27,.22,.2,5,curl=.06)
        if j%3==0:litter.rod('twig',p,add(p,(-.022*cos(a),-.022*sin(a),.004)),.0016,5)
        if j%8==0:litter.oval('ochre',(x+.022,y+.027,.012),(.011,.007,.012),7,4)

def blocked(x,y,pad):
    return any(a-pad<x<b+pad and c-pad<y<d+pad for _,a,b,c,d,_ in decks())

def forest(w):
    g=w.part(TREES,'01 林冠骨架')
    prop=w.part(TREES,'02 板根与榕柱')
    rng=Random(121510)
    # Preserve the caustic corridor on the high sunward side.
    loc=[(-6.39,-9,8.7),(-9.47,-4.78,9.21),(-4.08,-15.76,10.8),(-6.87,10.17,11.86),
         (-8.377,13.22,8.92),(5.633,12.68,7.02),(4.664,1.706,4.967),
         (5.53,-12.553,11.409),(9.78,-5.12,7.821),(8.68,5.131,6.366),
         (-3.73,25.1,5.41),(4.68,24.91,6.47),(-6.603,21.174,7.949)]
    for i in range(46):
        x=rng.choice([-1,1])*rng.uniform(6.41,13.84);y=rng.uniform(-22.64,27.9)
        if blocked(x,y,1.09) or (x>0 and -2<y<12):continue
        if min(dist((x,y),p[:2]) for p in loc)<2.47:continue
        if any(dist((x,y),p)<2.31 for p in ((11.7,10.1),(-10.8,17),(-11,-12),(11,-12))):continue
        loc.append((x,y,min(14-abs(x)*.49,rng.uniform(5.81,11.608))))
    for i,(x,y,H) in enumerate(loc):
        z=ground(x,y)-.27;r=H*rng.uniform(.026,.059)
        a=rng.random()*tau
        tip=(x*.915,y+.92*sin(a),H)
        P=[(x,y,z,r*1.54),(x-.25*cos(a),y-.25*sin(a),z+1.67,r),
           (x+.411*cos(a),y+.39*sin(a),H*.63,r*.765),(*tip,r*.132)]
        trunkpath=trunk(g,P,'root' if i%3==0 else 'bark',12,5,.084)
        for j in range(6):
            t=a+tau*j/6
            p=point((x,y,0),X,Y,1.625*cos(t),1.625*sin(t))
            if blocked(*p[:2],.17):continue
            q=(*p[:2],ground(*p[:2])-.24)
            b=point((x,y,z+.55),X,Y,.83*cos(t),.82*sin(t))
            trunk(prop,[(*P[1][:3],r*.699),(*b,r*.56),(*q,.037)],'bark',9,3,.114)
        for k in range(11):
            t=a+k*2.4
            p=trunkpath[rng.randint(8,15)][:3]
            L=rng.uniform(1.38,3.054)
            u=x+L*cos(t);v=y+L*sin(t)
            if abs(u)>12.75:u=x*.824
            if (y>7 or y< -14) and abs(u)<4.76:u=x
            if H<6.4 and abs(u)<3.47:u=x
            q=(u,max(-21.32,min(27.41,v)),min(H+1.13,p[2]+rng.uniform(.93,3.036)))
            branch(g,w,p,q,rng,rng.uniform(.82,1.43) if H>6.4 else .776)
        w.plant('nest2',P[2][:3],.932,a,.38)
        w.plant('crown3',tip,1.27,a)
    leaves=w.part(TREES,'03 鸟居蔓帘')
    for s in (-1,1):
        # Vines rooted outside the plinth climb over the edge and spiral up the posts.
        for j in range(4):
            pts=smooth([(s*4.1,10.64+j*.17,-.49),(s*3.73,10.246+.12*j,.276),
                        (s*3.457,10.31+.121*j,.562),(s*3.27,10.31+j*.122,.18),
                        (s*2.42,10+.082*j,.097)],4)
            for i in range(52):
                a=tau*i/23+.28*j
                pts.append((s*(2.04+(.325-.0015*i)*cos(a)),10+.286*sin(a),.151+.08*i))
            pts+=smooth([pts[-1],(s*2.56,10.11,4.55),(s*(2.99+.11*j),9.79,4.478),
                         (s*(2.92+.12*j),9.68,3.78-.328*j)],5)[1:]
            leaves.tube('twig',pts,.024 if j else .044,7)
            for i in range(2,len(pts),3):
                w.plant('ivy'+str((i+j)%3),pts[i],rng.uniform(.71,1.441),rng.random()*tau,.4)
        # upper crosspiece, deliberately asymmetric
        for j in range(9 if s<0 else 4):
            x=s*(2.2-j*.144)
            pts=smooth([(2.141*s,10,4.21),(x,10.1,4.54),(x,9.756,4.44),
                        (x+.046,9.758,4.13-.456*rng.random())],5)
            leaves.tube('twig',pts,.014,6)
            for p in pts[5::2]:w.plant('ivy1',p,.82,rng.random()*tau)

def morphos(w):
    g=w.part(TINY,'02 靛色闪蝶')
    for c,L,a,h in [((-2.682,-.41,1.72),.095,.39,.54),((-2.851,-.338,2.126),.082,.91,.19),
                    ((-2.15,-.28,1.942),.076,.3,.97),((.62,2.86,1.694),.105,.29,.7),
                    ((1.71,4.29,2.156),.091,-.75,.51),((1.46,4.21,1.533),.089,.68,.842),
                    ((-1.24,8.55,1.88),.085,1.14,.59),((1.52,-5.693,1.275),.081,-.57,.47)]:
        u=(cos(a),sin(a),0);v=norm((-sin(a),cos(a),.62));n=cross(u,v)
        g.oval('rubber',c,(L*.046,L*.314,L*.064),10,5,(u,v,n))
        for s in (-1,1):
            g.rod('iron',add(c,mul(v,L*.26)),point(c,u,v,L*.131*s,L*.519),.001,6)
            d=point(O,u,n,cos(h)*s,sin(h))
            for t,b in [(1,.22),(-1,-.18)]:
                p=point(c,d,v,.044*L,b*L*.55)
                edge=[(.016,-.08),(.68,-.27),(.875,-.18),(1.01,.391),(.827,.548),(.45,.473),(.015,.113)]
                def pos(x,y,k=1):return point(p,d,v,L*x*k*(1 if t>0 else .734),L*y*t*k)
                center=pos(.46,.142)
                for j,(x,y) in enumerate(edge):
                    x1,y1=edge[(j+1)%len(edge)]
                    q=pos(x,y);r=pos(x1,y1)
                    A=lerp(center,q,.823);B=lerp(center,r,.823)
                    g.poly('rubber',[A,q,r,B])
                    g.poly('morpho' if j%3 else 'iceblue',[center,A,B])
                    g.rod('iron',p,A,.00051,4)
                    if j in (2,3,4):g.oval('pearl',lerp(q,A),(.0024,.0024,.0024),6,4)
