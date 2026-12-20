#pragma once
#include "core.hpp"
#include "map_repairs.hpp"
#include "photographic.hpp"
namespace g {
struct Portal{string id;wstring title;int src=-1,dest=-1;V3 entry,exit;float angle=0;V3 heading;float width=1.8f;int reverse=-1;string mate;};
inline V3 pivot(V3 value,float angle){
    float a=sinf(angle),b=cosf(angle);
    return {value.x*b+value.y*a,-value.x*a+value.y*b,value.z};
}
inline float departure(const Portal& door){return atan2f(door.heading.x,door.heading.y);}
inline Camera through(const Portal& door,Camera camera){
    auto angle=door.angle-departure(door);
    camera.p=door.exit+pivot(camera.p-door.entry,angle);
    camera.yaw+=angle;
    return camera;
}
inline Camera threshold(const Portal& door,float offset=2.55f){
    Camera c;c.p=door.entry-door.heading*offset;c.yaw=departure(door);c.pitch=0.f;return c;
}
struct Seam{int a,b;V3 p;V3 axis{};float width=3.f;};
struct Path3{
    vector<V3> points;vector<float> length;
    vector<int> areas;vector<float> thresholds;
    int atZone(float d)const{return areas.empty()?-1:areas.at(size_t(upper_bound(thresholds.begin(),thresholds.end(),d)-thresholds.begin()));}
    V3 at(float d)const{
    if(d<=0)return points[0];if(d>=length.back())return points.back();
    int i=int(upper_bound(length.begin(),length.end(),d)-length.begin())-1;
    return lerp(points[i],points[i+1],(d-length[i])/max(.0001f,length[i+1]-length[i]));
}};
struct Navigation {
    vector<atlas::Site> sites;
    vector<Camera> starts;
    vector<vector<pair<string,Camera>>> views,moments;
    const Camera& primaryView(int k)const{return moments[k].empty()?starts[k]:moments[k].front().second;}
    vector<atlas::Road> roads;
    vector<Path3> tracks;
    vector<Portal> gates;
    vector<vector<int>> adjacency;
    vector<int> routeTo(int origin,int goal)const;
    vector<Seam> seams;
    vector<vector<V3>> probes;
    int index(const string& code)const{
        for(int i=0;i<int(sites.size());++i)if(sites[i].id==code)return i;
        return -1;
    }
    void read();
    int closest(int cur,V3 p)const;
    int crossed(int cur,V3 before,V3 after)const;
    float range(int zone,V3 p)const;
    const Portal* nearest(int zone,V3 p,float& d)const;
};
struct MeshPage {
    Ptr<ID3D11Buffer> vb,ib;
    uint64_t age=0;
    bool queued=false,pinned=false;
};
struct BoundItem{V3 center;float radius;V3 half;u32 shape;};
struct Cell{
    V3 c,h;u32 first,n;float extent;
};
struct Region{
    repairs::Site repair=repairs::Other;
    int index=-1;
    string name;
    ifstream file;
    MaterialFile material;
    Irradiance indirect;
    Ptr<ID3D11Buffer> identity;
    vector<Light> lights;
    Ptr<ID3D11ShaderResourceView> shades,openness;
    V4 volumeBox[3]{};
    vector<StreamPage> pages;
    vector<MeshPage> resident;
    vector<Shape> shapes;
    vector<Item> items;
    vector<BoundItem> cull;
    vector<u32> distant;
    Ptr<ID3D11ShaderResourceView> transforms;
    Ptr<ID3D11ShaderResourceView> canopyTexture;
    vector<Lod> canopies,branches,sprays,clusters;
    vector<unsigned> twigFlags;
    void loadCrowns(ID3D11Device* dev);
    vector<Cell> grid;
    size_t requested=0;bool open=false,prefetched=false;
    unsigned int pinnedCount=0,loadedPins=0;
    void load(ID3D11Device* dev,const string& code,int i);
    void buildGrid();
};
struct Ticket{Region* region;unsigned page;};
struct Ready{Ticket work;MeshPage result;};
class RegionStream{
    ID3D11Device* dev=nullptr;
    thread loader;mutex lock;condition_variable condition;
    deque<Ticket> urgent,normal;
    deque<Ready> returned;
    atomic<bool> stopping{false};
    string error;
    void loop();
public:
    uint64_t budget=9000ull<<20,resident=0,stamp=1;
    unsigned completed=0,totalRequests=0,changes=0;
    vector<unique_ptr<Region>> refs;
    vector<Ticket> toSubmit,toSubmitCoarse;
    std::function<void(float)> progress;
    void init(ID3D11Device* d,const Navigation& nav,u64 byteLimit,int first);
    void prefetch(Region& z);
    void request(Region& z,unsigned i,bool coarse=false);
    void submit();
    void pump();
    bool settled()const{return completed==totalRequests;}
    void stop();
    ~RegionStream(){stop();}
};
struct DrawPacket{
    Region* z=nullptr;u32 page=0,first=0;Lod area{};unsigned n=0,flags=0;
};
struct RenderPlan{
    vector<DrawPacket> packets;
    vector<u32> stream;
    u64 triangles=0,shapes=0,instances=0,deferred=0,missing=0;
    float drawDist=4800.f,heightF=735.f,density=1.f,clipFloor=-1.e8f;
    int kind=-1;
    bool enableCrowns=true,cinema=false;
    void clear(){packets.clear();stream.clear();triangles=shapes=instances=deferred=missing=0;}
    void visit(Region& z,RegionStream& loader,const Frustum& fr,V3 eye,float quality,float farMeters);
    void horizon(Region& source,RegionStream& loader,const Frustum& fr,V3 eye);
    void upload(ID3D11Device* device,ID3D11DeviceContext* ctx);
    void execute(ID3D11DeviceContext* c,int pass);
    Ptr<ID3D11Buffer> bufferInstances;
    unsigned capacity=0;
};
}
