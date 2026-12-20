#pragma once
#include "core.hpp"
#include "contact_format.hpp"
#include "map_repairs.hpp"
#include "ground_patches.hpp"
namespace g {
// Only the triangle index is mapped. Touching a 3-D neighbourhood brings
// the corresponding pages into memory, and leaves all other rooms alone.
class ContactMap {
    HANDLE file=INVALID_HANDLE_VALUE,mapping=nullptr;
    const unsigned char* bytes=nullptr;
    const ContactNode* nodes=nullptr;
    const ContactTriangle* tris=nullptr;
    u32 nodeCount=0,faceCount=0;
    repairs::GroundPatches ground;
public:
    repairs::Site site=repairs::Other;
    ContactMap()=default;ContactMap(const ContactMap&)=delete;
    ContactMap& operator=(const ContactMap&)=delete;
    ~ContactMap(){
        if(bytes)UnmapViewOfFile(bytes);
        if(mapping)CloseHandle(mapping);
        if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
    }
    void read(const fs::path& where,u64 archiveBytes){
        file=CreateFileW(where.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        check(file!=INVALID_HANDLE_VALUE,"missing walk data");
        LARGE_INTEGER extent{};check(GetFileSizeEx(file,&extent)&&extent.QuadPart>40,"empty walk data");
        mapping=CreateFileMappingW(file,nullptr,PAGE_READONLY,0,0,nullptr);
        check(mapping!=nullptr,"walk map");
        bytes=(const unsigned char*)MapViewOfFile(mapping,FILE_MAP_READ,0,0,0);
        check(bytes!=nullptr,"walk address space");
        auto& h=*reinterpret_cast<const ContactHeader*>(bytes);
        check(!memcmp(h.magic,"GSKFLR01",8)&&h.version==1&&h.archiveBytes==archiveBytes&&
            h.extent==u64(extent.QuadPart)&&h.extent==sizeof(ContactHeader)+h.nodes*sizeof(ContactNode)+
            h.faces*sizeof(ContactTriangle)&&h.nodes>0&&h.faces>0,"out of date walk map");
        site=repairs::identify(where.stem().string(),archiveBytes);
        ground.load(dataDir/(where.stem().string()+".wld"),archiveBytes);
        nodeCount=h.nodes;faceCount=h.faces;
        nodes=reinterpret_cast<const ContactNode*>(bytes+sizeof(ContactHeader));
        tris=reinterpret_cast<const ContactTriangle*>(nodes+h.nodes);
    }
    template<class Callback>void visit(V3 low,V3 high,Callback consume)const{
        if(!ground.visit(low,high,consume))return;
        if(site==repairs::Temple){
            for(auto& d:repairs::pads){
                if(high.z<d.z||low.z>d.z||high.x<d.x0||low.x>d.x1||high.y<d.y0||low.y>d.y1)continue;
                V3 a{d.x0,d.y0,d.z},b{d.x1,d.y0,d.z},c{d.x1,d.y1,d.z},e{d.x0,d.y1,d.z};
                if(!consume(a,b,c)||!consume(a,c,e))return;
            }
        }
        for(u32 j=0;j<nodeCount;){
            const ContactNode& q=nodes[j];
            const V3 a=q.minimum,b=q.maximum;
            if(high.x<a.x||high.y<a.y||high.z<a.z||low.x>b.x||low.y>b.y||low.z>b.z){
                if(!q.count){check(q.link>j&&q.link<=nodeCount,"invalid walk branch");j=q.link;}
                else ++j;
                continue;
            }
            ++j;if(!q.count)continue;
            check(q.count<=16&&u64(q.link)+q.count<=faceCount,"invalid walk range");
            V3 scale=(b-a)*(1.f/65535);
            for(u32 i=q.link;i<q.link+q.count;++i){
                auto& triangle=tris[i];
                auto vertex=[&](int n){
                    const u16* r=triangle.xyz[n];
                    return a+V3{float(r[0]),float(r[1]),float(r[2])}*scale;
                };
                auto x=vertex(0),y=vertex(1),z=vertex(2);
                if(site==repairs::Canal && repairs::sedge(x,y,z))continue;
                if(site==repairs::Hall){
                    for(auto v:{&x,&y,&z})if(repairs::post(*v))v->z-=.48f;
                }
                if(site==repairs::Village){
                    repairs::cap(x);repairs::cap(y);repairs::cap(z);
                }
                if(!consume(x,y,z))return;
            }
        }
    }
};
// A small upright body. Fields are in metres, with Z up. Centre and edge
// samples span narrow thresholds. On a ledge, crossing a large drop requires
// a deliberate return to free flight.
struct OnFoot {
    static constexpr float height=1.76f,eyeHeight=1.625f,radius=.185f,walkRadius=.31f,rise=.293f,drop=.53f;
    vector<unique_ptr<ContactMap>> owned;
    vector<const ContactMap*> active;
    V3 feet{};
    bool engaged=false,interactive=false;
    float glance=0;
    fs::path archive;
    void add(size_t i,const string& code){
        if(i>=owned.size())owned.resize(i+1);
        if(!owned[i]){
            auto layer=make_unique<ContactMap>();
            auto dir=archive.empty()?dataDir/"ground":archive;
            layer->read(dir/(code+".bvh"),fs::file_size(dataDir/(code+".wld")));
            owned[i]=std::move(layer);
        }
        active.push_back(owned[i].get());
    }
    void clear(){active.clear();}
    // Sweep the leading end of a flying body. Never treat a tree canopy,
    // a road or a floor under a village roof as the roof itself.
    bool roofSweep(V3 start,V3& goal,V3& speed)const{
        V3 delta=goal-start;
        if(len2(delta)<1.e-10f)return false;
        float hit=2;
        V3 normal{};
        for(auto layer:active){
            const bool village=layer->site==repairs::Village;
            if(!village && layer->site!=repairs::Hall)continue;
            V3 l=lo(start,goal)-V3{.01f,.01f,1.46f},h=hi(start,goal)+V3{.01f,.01f,.01f};
            if(village?(l.z>14||h.z<1.50f||l.x>110||h.x<-110||l.y>61||h.y<-61):
                (l.z>33||h.z<12||l.x>22||h.x<-22||l.y>145||h.y<107))continue;
            layer->visit(l,h,[&](V3 a,V3 b,V3 c){
                V3 e=b-a,f=c-a,n=cross(e,f);
                float nn=len2(n),den=dot(delta,n);
                if(nn<1.e-12f||n.z*n.z<.04f*nn||fabsf(den)<1.e-8f)return true;
                // The sign of den*n.z is independent of triangle winding.
                V3 p=start-V3{0,0,den*n.z<0.f?1.45f:0.f};
                float t=dot(a-p,n)/den;
                if(t<0||t>1||t>=hit)return true;
                V3 q=p+delta*t;
                float u=dot(cross(q-a,f),n)/nn,v=dot(cross(e,q-a),n)/nn;
                if(u<-.0002f||v<-.0002f||u+v>1.0002f)return true;
                if(village){
                    bool onDeck=false;
                    for(const auto& roof:repairs::roofs){
                        float along=roof.axis?q.x:q.y,side=roof.axis?q.y:q.x;
                        if(along<roof.a-.12f||along>roof.b+.12f||
                           side<roof.left-.12f||side>roof.right+.12f)continue;
                        float dz=q.z-roof.height(side);
                        if(dz>=-.24f&&dz<=.34f){onDeck=true;break;}
                    }
                    if(!onDeck)return true;
                }else if(q.z<12||q.z>33||fabsf(q.x)>22||q.y<107||q.y>145)return true;
                hit=t;normal=unit(n);
                return true;
            });
        }
        if(hit>1)return false;
        goal=start+delta*max(0.f,hit-.012f/len(delta));
        speed-=normal*dot(speed,normal);
        return true;
    }
    static float groundZ(V3 a,V3 b,V3 c,float x,float y){
        V3 e=b-a,f=c-a,n=cross(e,f);
        if(abs(n.z)<.000001f||n.z*n.z<len2(n)*.459f)return -1.e9f;
        float dx=x-a.x,dy=y-a.y;
        float s=(dx*f.y-dy*f.x)/n.z;
        float t=(e.x*dy-e.y*dx)/n.z;
        if(s<-.00018f||t<-.00018f||s+t>1.00018f)return -1.e9f;
        return a.z+e.z*s+f.z*t;
    }
    float support(V3 p,float maxUp,float maxDown)const{
        float upper=p.z+maxUp,lower=p.z-maxDown;
        float floor=-1.e9f;const float margin=.002f;
        for(auto* layer:active){
            layer->visit({p.x-margin,p.y-margin,lower},{p.x+margin,p.y+margin,upper},
                [&](V3 a,V3 b,V3 c){
                    if(max({a.z,b.z,c.z})<floor)return true;
                    float z=groundZ(a,b,c,p.x,p.y);
                    if(z>floor&&z<=upper&&z>=lower)floor=z;
                    return true;
                });
        }
        return floor;
    }
    // Sutherland-Hodgman clipping keeps only the part of a triangle inside the
    // body's height interval. This avoids an apparent wall at every stair lip.
    static int plane(const V3* input,int count,V3* out,float level,float sign){
        int total=0;
        V3 prev=input[count-1];
        bool was=(prev.z-level)*sign>=0;
        for(int j=0;j<count;++j){
            V3 cur=input[j];
            bool hit=(cur.z-level)*sign>=0;
            if(was!=hit)out[total++]=lerp(prev,cur,(level-prev.z)/(cur.z-prev.z));
            if(hit)out[total++]=cur;
            was=hit;prev=cur;
        }
        return total;
    }
    static bool overlapBand(V3 a,V3 b,V3 c,V3 p,float width,float zLow,float zHigh=height){
        V3 lower=p+V3{-width,-width,zLow},upper=p+V3{width,width,zHigh};
        V3 mn=lo(lo(a,b),c),mx=hi(hi(a,b),c);
        if(mn.x>=upper.x||mx.x<=lower.x||mn.y>=upper.y||mx.y<=lower.y||mn.z>=upper.z||mx.z<=lower.z)return false;
        V3 original[3]={a,b,c},temp[5],poly[7];
        int n=plane(original,3,temp,lower.z,1.f);if(!n)return false;
        n=plane(temp,n,poly,upper.z,-1.f);if(!n)return false;
        bool above=false,below=false;
        V3 v=poly[n-1]-p;v.z=0;
        for(int i=0;i<n;i++){
            V3 w=poly[i]-p;w.z=0;
            V3 delta=w-v;
            float t=sat(-dot(v,delta)/max(1.e-10f,len2(delta)));
            if(len2(v+delta*t)<width*width)return true;
            float area=v.x*w.y-v.y*w.x;
            above|=area>1.e-8f;below|=area< -1.e-8f;v=w;
        }
        return above!=below;
    }
    static bool overlap(V3 a,V3 b,V3 c,V3 p,float width){
        return overlapBand(a,b,c,p,width,rise+.009f,height);
    }
    bool blockedBand(V3 foot,float width,float zLow,float zHigh=height)const{
        bool touched=false;
        for(auto* layer:active){
            layer->visit(foot+V3{-width,-width,zLow},foot+V3{width,width,zHigh},
                [&](V3 a,V3 b,V3 c){
                    if(overlapBand(a,b,c,foot,width,zLow,zHigh))touched=true;
                    return !touched;
                });
            if(touched)break;
        }
        return touched;
    }
    bool blocked(V3 foot,float width=radius)const{
        return blockedBand(foot,width,rise+.009f,height);
    }
    float footprintSupport(V3 p,float maxUp,float maxDown)const{
        float best=support(p,maxUp,maxDown);
        static constexpr float offs[8][2]={
            {.11f,0},{-.11f,0},{0,.11f},{0,-.11f},
            {.08f,.08f},{.08f,-.08f},{-.08f,.08f},{-.08f,-.08f}
        };
        for(auto& o:offs){
            float z=support({p.x+o[0],p.y+o[1],p.z},maxUp,maxDown);
            if(z>best)best=z;
        }
        return best;
    }
    float lowestSupport(V3 p,float minUp,float maxUp)const{
        float lower=p.z+minUp,upper=p.z+maxUp;
        float floor=1.e9f;const float margin=.002f;
        for(auto* layer:active){
            layer->visit({p.x-margin,p.y-margin,lower},{p.x+margin,p.y+margin,upper},
                [&](V3 a,V3 b,V3 c){
                    if(min({a.z,b.z,c.z})>floor)return true;
                    float z=groundZ(a,b,c,p.x,p.y);
                    if(z>-1.e8f&&z<floor&&z<=upper&&z>=lower)floor=z;
                    return true;
                });
        }
        return floor<1.e8f?floor:-1.e9f;
    }
    bool bodyBlocked(V3 pos,V3 along)const{
        if(!interactive||blocked(feet,walkRadius))return blocked(pos,radius);
        if(!blocked(pos,walkRadius))return false;
        if(blocked(pos,radius))return true;
        V3 probe=pos+along*.18f;
        float pz=support(probe,rise,drop);
        if(pz< -2000.f)return true;
        return blocked({probe.x,probe.y,pz},radius);
    }
    bool land(V3 camera,float limit=128.f){
        V3 origin=camera-V3{0,0,eyeHeight};
        for(int j=0;j<25;j++){
            V3 test=origin;
            if(j){
                float a=float((j-1)%8)*pi/4.f;
                float r=.28f+.39f*((j-1)/8);test+=V3{cosf(a)*r,sinf(a)*r,0};
            }
            float z=support(test,.54f,limit);
            if(z< -2000.f)continue;
            test.z=z;if(blocked(test))continue;
            feet=test;engaged=true;glance=0;return true;
        }
        return false;
    }
    bool landInteractive(V3 camera){
        V3 origin=camera-V3{0,0,eyeHeight};
        static constexpr float radii[9]={.32f,.72f,1.25f,1.95f,2.90f,4.20f,6.00f,9.20f,13.80f};
        auto sample=[&](int j){
            V3 test=origin;
            if(j){
                int ring=(j-1)/8;
                float a=float((j-1)%8)*pi/4.f+(ring&1?pi/8.f:0.f);
                test+=V3{cosf(a)*radii[ring],sinf(a)*radii[ring],0};
            }
            return test;
        };
        for(float r:{walkRadius,radius}){
            int limitJ=(r==walkRadius)?73:49;
            for(int j=0;j<limitJ;j++){
                V3 test=sample(j);
                float z=support(test,1.35f,450.f);
                if(z< -2000.f)continue;
                test.z=z;if(blocked(test,r))continue;
                feet=test;engaged=true;glance=0;return true;
            }
        }
        // Rescue when free-flight camera dipped below terrain: search upward for the lowest clear surface.
        for(float r:{walkRadius,radius}){
            for(int j=0;j<73;j++){
                V3 test=sample(j);
                float curMin=.45f;
                for(int layerTry=0;layerTry<4;++layerTry){
                    float z=lowestSupport(test,curMin,240.f);
                    if(z< -2000.f)break;
                    if(!blocked({test.x,test.y,z},r)){
                        feet={test.x,test.y,z};engaged=true;glance=0;return true;
                    }
                    curMin=(z-test.z)+.45f;
                    if(curMin>=239.f)break;
                }
            }
        }
        return false;
    }
    bool step(V3 delta){
        V3 goal=feet+delta;
        auto along=unit(delta,{1,0,0});
        float z=support(goal,rise,drop);
        // An eye ray directly above an expansion joint may miss both boards.
        // Test opposing points inside the footprint before accepting the
        // lower face of a bevel or treating the join as the edge of a cliff.
        V3 trial{goal.x,goal.y,z};
        bool grounded=z> -2000.f;
        if(!grounded||z<feet.z-.037f||bodyBlocked(trial,along)){
            auto across=V3{-along.y,along.x,0};
            float highest=z;
            for(auto d:{along*.105f,across*.105f,(along+across)*.082f,(along-across)*.082f}){
                float a=support(goal+d,rise,drop),b=support(goal-d,rise,drop);
                if(a< -2000.f||b< -2000.f||abs(a-b)>rise)continue;
                highest=max(highest,max(a,b));
            }
            if(highest< -2000.f)return false;
            z=highest;
            if(bodyBlocked({goal.x,goal.y,z},along))return false;
        }
        goal.z=z;
        feet=goal;return true;
    }
    float move(V3 delta){
        delta.z=0;
        float length=len(delta);if(length<.00005f)return 0.f;
        int n=clamp(int(ceilf(length/.069f)),1,12);
        V3 tick=delta/float(n);auto initial=feet;
        for(int i=0;i<n;i++){
            if(step(tick))continue;
            V3 x{tick.x,0,0},y{0,tick.y,0};
            if(abs(tick.y)>abs(tick.x))swap(x,y);
            if(len2(x)>.000002f&&step(x))continue;
            if(len2(y)>.000002f&&step(y))continue;
            break;
        }
        float distance=len(feet-initial);
        glance=fmodf(glance+distance*4.22f,2*pi);
        return distance;
    }
    float moveAir(V3 delta){
        delta.z=0;
        float length=len(delta);if(length<.00005f)return 0.f;
        float r=(interactive&&!blockedBand(feet,walkRadius,.04f))?walkRadius:radius;
        int n=clamp(int(ceilf(length/.045f)),1,20);
        V3 tick=delta/float(n);auto initial=feet;
        auto tryAir=[&](V3 d){
            V3 cand=feet+d;
            // Reject moving over absolute void (outside the world mesh) so jumping never drops beneath the map.
            if(footprintSupport(cand,rise+.2f,220.f)<-2000.f)return false;
            // Full-body check down to +3 cm above soles prevents tunneling through steep (>47 deg) grass banks.
            if(!blockedBand(cand,r,.03f)){
                float gz=footprintSupport(cand,rise*.5f,.02f);
                if(gz>cand.z)cand.z=gz;
                feet=cand;return true;
            }
            // If shins touched a walkable uphill slope or boulder lip, step smoothly onto it.
            float gz=footprintSupport(cand,rise+.06f,.04f);
            if(gz>cand.z&&gz<=cand.z+rise+.06f&&!blockedBand({cand.x,cand.y,gz},r,.06f)){
                cand.z=gz;feet=cand;return true;
            }
            return false;
        };
        for(int i=0;i<n;i++){
            if(tryAir(tick))continue;
            V3 x{tick.x,0,0},y{0,tick.y,0};
            if(abs(tick.y)>abs(tick.x))swap(x,y);
            if(len2(x)>.000002f&&tryAir(x))continue;
            if(len2(y)>.000002f&&tryAir(y))continue;
            break;
        }
        float distance=len(feet-initial);
        glance=fmodf(glance+distance*4.22f,2*pi);
        return distance;
    }
};
}
