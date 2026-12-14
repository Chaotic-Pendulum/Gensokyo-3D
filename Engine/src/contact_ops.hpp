#pragma once
#include "core.hpp"
#include "contact_format.hpp"
namespace g {
// Only the triangle index is mapped. Touching a 3-D neighbourhood brings
// the corresponding pages into memory, and leaves all other rooms alone.
class ContactMap {
    HANDLE file=INVALID_HANDLE_VALUE,mapping=nullptr;
    const unsigned char* bytes=nullptr;
    const ContactNode* nodes=nullptr;
    const ContactTriangle* tris=nullptr;
    u32 nodeCount=0,faceCount=0;
public:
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
        nodeCount=h.nodes;faceCount=h.faces;
        nodes=reinterpret_cast<const ContactNode*>(bytes+sizeof(ContactHeader));
        tris=reinterpret_cast<const ContactTriangle*>(nodes+h.nodes);
    }
    template<class Callback>void visit(V3 low,V3 high,Callback consume)const{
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
                if(!consume(vertex(0),vertex(1),vertex(2)))return;
            }
        }
    }
};
// A small upright body. Fields are in metres, with Z up. Centre and edge
// samples span narrow thresholds. On a ledge, crossing a large drop requires
// a deliberate return to free flight.
struct OnFoot {
    static constexpr float height=1.76f,eyeHeight=1.625f,radius=.185f,rise=.293f,drop=.53f;
    vector<unique_ptr<ContactMap>> owned;
    vector<const ContactMap*> active;
    V3 feet{};
    bool engaged=false;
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
    static bool overlap(V3 a,V3 b,V3 c,V3 p,float width){
        V3 lower=p+V3{-width,-width,rise+.009f},upper=p+V3{width,width,height};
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
    bool blocked(V3 foot,float width=radius)const{
        bool touched=false;
        for(auto* layer:active){
            layer->visit(foot+V3{-width,-width,rise+.009f},foot+V3{width,width,height},
                [&](V3 a,V3 b,V3 c){
                    if(overlap(a,b,c,foot,width))touched=true;
                    return !touched;
                });
            if(touched)break;
        }
        return touched;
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
    bool step(V3 delta){
        V3 goal=feet+delta;
        float z=support(goal,rise,drop);
        // An eye ray directly above an expansion joint may miss both boards.
        // Test opposing points inside the footprint before accepting the
        // lower face of a bevel or treating the join as the edge of a cliff.
        V3 trial{goal.x,goal.y,z};
        bool grounded=z> -2000.f;
        if(!grounded||z<feet.z-.037f||blocked(trial)){
            auto along=unit(delta,{1,0,0});auto across=V3{-along.y,along.x,0};
            float highest=z;
            for(auto d:{along*.105f,across*.105f,(along+across)*.082f,(along-across)*.082f}){
                float a=support(goal+d,rise,drop),b=support(goal-d,rise,drop);
                if(a< -2000.f||b< -2000.f||abs(a-b)>rise)continue;
                highest=max(highest,max(a,b));
            }
            if(highest< -2000.f)return false;
            z=highest;
            if(blocked({goal.x,goal.y,z}))return false;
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
};
}
