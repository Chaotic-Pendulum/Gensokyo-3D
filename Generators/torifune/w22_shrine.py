"""An open wooden sanctuary with a fixed altar in the airspace beneath the north pupil."""
from w22_mesh import *
RIT="04 天鸟船神社"

def rope(g,c,length,sag,r,count):
    def at(t):return add(c,(length*(t-.5),0,-4*t*(1-t)*sag))
    for j in range(3):
        pts=[]
        for i in range(181):
            t=i/180
            a=t*tau*length/(6*r)+j*tau/3
            pts.append(add(at(t),(0,.52*r*sin(a),.52*r*cos(a))))
        g.tube('straw' if j else 'cypress',pts,.511*r,7)
    for i in range(count):
        p=at((i+1)/(count+1))
        for j in range(3):
            b=add(p,((j-1)*.021,-.029,-r*.25))
            g.rod('straw',b,add(b,((j-1)*.021,-.023,-r*(2.9+.6*(j==1)))),.008,6,.024)
        for j in range(4):
            a=add(p,(r*(1-.48*j),-.063+.012*(j%2),-1.2*r*j))
            g.poly('paper',[add(a,mul(v,r)) for v in ((0,0,0),(-.87,-.054,-1.59),(.38,.043,-1.58),(1.26,.22,0))])

def lantern(g,x,y,z):
    g.box('cedar',(x,y,z+.042),(.437,.437,.098),.011)
    g.box('lantern',(x,y,z+.274),(.302,.302,.385),.013)
    for s in (-1,1):
        for t in (-1,1):
            g.box('iron',(x+s*.158,y+t*.158,z+.276),(.033,.033,.401),.004)
        g.box('brass',(x+s*.158,y,z+.276),(.019,.019,.397))
        g.box('brass',(x,y+s*.158,z+.276),(.019,.019,.397))
    for i,r in enumerate((.508,.459,.369,.273,.184,.086)):
        g.box('patina',(x,y,z+.483+.047*i),(r,r,.054),.009)
    g.oval('gold',(x,y,z+.79),(.045,.045,.066))

def gate(w):
    g=w.part(RIT,'01 藤之鸟居')
    for s in (-1,1):
        x=2.04*s
        for z,r,h,mat in [(0,.395,.105,'iron'),(.099,.32,.17,'brass'),(.245,.287,.44,'iron'),
                          (.664,.301,.046,'brass'),(.731,.285,.03,'brass'),(3.99,.271,.093,'oxide')]:
            g.rod(mat,(x,10,z),(x,10,z+h),r,40)
        g.rod('lacquer',(x,10,.55),(x,10,4.29),.272,40,.225)
        for i in range(8):
            a=tau*i/8
            b=point((x,10,.093),X,Y,.351*cos(a),.351*sin(a))
            g.rod('silver',b,add(b,(0,0,.04)),.022,6)
        g.box('oxide',(x-s*.33,10,3.781),(.114,.18,.172),.007)
        for j in (-1,1):
            g.box('gold',(x,10+.285*j,.48),(.067,.015,.234),.006)
            g.box('amber',(x,10+.296*j,.48),(.022,.012,.177))
        g.box('brass',(s*3.226,10,4.371),(.076,.416,.191),.01)
        g.hoop('gold',(0,10+s*.166,3.99),.095,.007,32,6)
        for k in (-1,1):
            g.bar('gold',(0,10+s*.167,3.942),(.072*k,10+s*.167,4.032),.013)
        for y in (10.07,12.62):
            x=s*2.88
            g.box('iron',(x,y,.341),(.23,.23,.682),.016)
            g.box('brass',(x,y,.645),(.272,.272,.08),.008)
            lantern(g,x,y,.681)
    for z,l,h,d,m in [(3.62,5.58,.206,.175,'lacquer'),(4.221,6.02,.164,.315,'lacquer'),
                       (4.369,6.5,.198,.399,'cedar'),(4.487,6.57,.061,.44,'iron'),
                       (3.974,.377,.648,.295,'brass'),(3.974,.323,.573,.318,'iron')]:
        g.box(m,(0,10,z),(l,d,h),.013)
    rope(g,(0,9.857,3.423),4.16,.289,.076,5)

def shrine(w):
    gate(w)
    g=w.part(RIT,'02 祈航殿 · 柱与缘')
    panel=w.part(RIT,'03 格扇与窗')
    roof=w.part(RIT,'04 铜葺与千木')
    altar=w.part(RIT,'05 神座与供具')
    for s in (-1,1):
        x=s*3.49
        for z,h in [(1.34,1.08),(3.32,.7)]:
            g.box('plaster',(x,18.965,z),(.14,5.05,h))
        for i,y in enumerate((16.5,18.12,19.74,21.36)):
            g.box('cedar',(x,y,2.212),(.191,.188,2.824),.011)
            if i==3:continue
            panel.box('paper',(x,y+.81,2.43),(.024,1.62,1.16))
            for j in range(1,9):panel.box('cedar',(x,y+j*.18,2.43),(.091,.023,1.16))
            for j in range(6):panel.box('cypress',(x,y+.81,1.877+j*.22),(.1,1.62,.023))
        for z in (.91,1.837,3.01,3.372,3.568):
            g.box('cedar',(x,18.967,z),(.205,5.108,.122),.008)
        for x in (1.24,2.47):g.box('cedar',(x*s,16.5,2.197),(.143,.21,2.795),.009)
        g.box('plaster',(s*2.399,16.532,2.043),(2.31,.1,2.48))
        # Sliding leaves parked outside the jambs.
        x=1.898*s
        panel.box('paper',(x,16.35,1.972),(1.216,.051,2.303))
        for j in (-1,1):panel.box('cedar',(x+j*.575,16.35,1.972),(.073,.089,2.314),.007)
        for j in range(8):panel.box('cypress',(x+(j-3.5)*.131,16.35,1.972),(.019,.079,2.26))
        for j in range(11):panel.box('cedar',(x,16.35,.858+j*.221),(1.211,.088,.036))
        panel.box('brass',(x-.514*s,16.295,1.784),(.061,.027,.205),.008)
        g.box('cedar',(s*2.91,15.216,2.19),(.207,.209,2.78),.016)
        g.box('cedar',(s*2.91,18.58,3.51),(.235,7.95,.25),.018)
        g.box('brass',(s*2.91,15.216,1.017),(.224,.226,.43),.009)
        for x in [s*.914,s*2.946]:g.box('cedar',(x,21.331,2.18),(.167,.176,2.79),.008)
        # Standing seams, eave returns and crossed finials.
        a=(0,18.21,5.345);b=(0,18.21+s*4.017,3.49)
        roof.bar('cedar',a,b,8.245,.142)
        roof.bar('copper',add(a,(0,0,.111)),add(b,(0,0,.111)),8.35,.112)
        for j in range(-16,17):
            off=(j*.255,0,.186)
            roof.bar('patina',add(a,off),add(b,off),.031,.052,.007)
            if not j%2:roof.bar('cypress',add(a,(off[0],0,-.14)),add(b,(off[0],0,-.14)),.081,.178,.006)
        roof.bar('oxide',(-4.218,b[1],3.53),(4.218,b[1],3.53),.18,.199,.018)
        x=s*3.501
        roof.poly('plaster',[(x,14.225,3.48),(x,22.198,3.48),(x,18.21,5.347)])
        for j in (-1,1):
            roof.bar('cypress',(x,18.21+j*3.418,3.65),(x,18.21-j*1.09,5.994),.127,.124,.011)
    for y in (16.12,21.377):g.box('cedar',(0,y,3.53),(7.89,.29,.243),.016)
    for z in (3.163,3.291):g.box('cedar',(0,16.43,z),(7.164,.26,.119),.008)
    g.box('plaster',(0,16.525,3.402),(7.05,.126,.4))
    g.box('plaster',(0,21.404,2.217),(7.298,.14,2.834))
    roof.box('iron',(0,18.21,5.535),(8.753,.42,.3),.031)
    for x in (-2.7,-1.35,0,1.35,2.7):
        roof.rod('cedar',(x,17.534,5.796),(x,18.9,5.796),.117,16)
        for y in (17.527,18.85):roof.rod('brass',(x,y,5.796),(x,y+.063,5.796),.122,16)
    rope(g,(0,16.041,3.323),5.94,.177,.059,7)
    # A mirror on a wooden cradle, offering dishes, foliage and lamp pairs.
    for x in (-1.17,1.17):
        altar.box('cedar',(x,20.612,1.21),(.14,.571,.82),.016)
        altar.box('cypress',(x,20.612,.858),(.341,.735,.116),.008)
    altar.box('cypress',(0,20.614,1.62),(2.86,.812,.126),.012)
    altar.box('cedar',(0,20.779,1.817),(1.081,.431,.274),.023)
    altar.rod('brass',(0,20.735,2.324),(0,20.961,2.324),.369,64)
    altar.rod('mirror',(0,20.718,2.324),(0,20.751,2.324),.327,64)
    altar.hoop('gold',(0,20.704,2.324),.341,.02,72)
    for x in (-.716,0,.716):
        altar.rod('china',(x,20.345,1.683),(x,20.345,1.752),.068,24,.116)
        altar.hoop('silver',(x,20.345,1.751),.113,.009,28,6,X,Y)
        altar.oval('pearl',(x,20.345,1.747),(.093,.093,.066))
    for s in (-1,1):
        x=s*1.124
        altar.oval('china',(x,20.76,1.832),(.112,.112,.18),24,12)
        altar.rod('china',(x,20.76,1.909),(x,20.76,2.035),.062,20,.071)
        for j in range(4):
            a=(x,20.76,2);b=(x+.139*(j-1.5),20.78+.12*sin(j),2.388+.135*sin(j))
            altar.rod('twig',a,b,.008,6,.004)
            for k in range(7):
                p=lerp(a,b,.34+k*.11)
                v=norm(((-1)**k,.21*sin(k),.75))
                altar.oval('lime',add(p,mul(v,.05)),(.027,.008,.058),6,4,frame(v))
        for i in range(2):
            x=s*(2.12+.63*i)
            altar.box('cedar',(x,20.454,1.284),(.148,.143,.968),.011)
            lantern(altar,x,20.454,1.727)
    altar.box('cedar',(0,20.73,.857),(3.812,1.201,.114),.01)
