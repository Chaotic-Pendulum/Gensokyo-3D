#pragma once
#include "regions.hpp"
#include "undergrowth.hpp"
namespace g {
struct ScreenLightData {
    Light sources[192];
    unsigned char tiles[18][32][16];
};
struct Display {
    HWND window=nullptr;
    Ptr<ID3D11Device> device;
    Ptr<ID3D11DeviceContext> cx;
    Ptr<IDXGISwapChain1> swap;
    Ptr<IDXGIAdapter1> adapter;
    Ptr<ID3D11RenderTargetView> outputView;
    Ptr<ID3D11Texture2D> output;
    Ptr<ID3D11Texture2D> ui;
    Ptr<ID3D11ShaderResourceView> uiSrv,albedoMaps,normalMaps,terrainMap,leafSprays,roadEdges;
    Ptr<ID3D11Buffer> viewBuf,lightBuf,probeBuf,filmBuf;
    Ptr<ID3D11ShaderResourceView> lookCube;
    Ptr<ID3D11RasterizerState> meshRaster,sunRaster;
    Ptr<ID3D11DepthStencilState> nearDepth,farDepth,offDepth,identicalDepth;
    Ptr<ID3D11BlendState> opaque;
    Ptr<ID3D11SamplerState> surfaceSampler,linearSampler,pointSampler,compareSampler;
    Ptr<ID3D11VertexShader> landVS,shadowVS,fullVS;
    Ptr<ID3D11InputLayout> layout;
    Ptr<ID3D11PixelShader> landPS,coveredPS,coveragePS,maskPS,aoPS,lightPS,volumetricPS,polishPS,measurePS,sheetPS,temporalPS,bloomPS,finalPS,passageSky,passageLand,passagePS,sprayPS;
    int width=0,height=0;
    u64 gpuBytes=0;
    string model;
    bool allowTearing=false,offscreen=false;
    unsigned visiblePresents=0,occludedPresents=0;
    bool occluded=false,benchmark=false;
    HANDLE latency=nullptr;
    void init(HWND h,int w,int hgt,bool test);
    void resize(int w,int h);
    void resources();
    void terrain();
    void maps();
    void updateUI(const vector<uint32_t>& pixels);
    bool present(bool sync);
    void snap(const fs::path& dest);
    ~Display(){if(cx){cx->ClearState();cx->Flush();}if(latency)CloseHandle(latency);}
};
struct GpuTimer {
    struct Frame{
        Ptr<ID3D11Query> disjoint,time[9];
        bool used=false;int points=0;
    };
    Frame frame[12];int cursor=0;
    float total=0;float regionMS[8]{};bool active=false;unsigned serial=0;
    void init(ID3D11Device* d);
    void begin(ID3D11DeviceContext* ctx);
    void mark(ID3D11DeviceContext* ctx);
    void end(ID3D11DeviceContext* ctx);
};
struct EyeMeter{
    struct Readback {Ptr<ID3D11Texture2D> readback;int serial=0;bool pending=false;};
    Readback ring[4];Target target;
    float ev=0,goal=0,brightness=0;
    int seq=0;bool enabled=true,initialized=false,lantern=false;
    void init(Display& d);
    void update(Display& d,float dt,bool cut,bool stationary);
    void queue(Display& d);
};
struct Renderer;
struct Pool{float z,size,x0,y0,x1,y1;};
struct PoolRenderer {
    vector<vector<Pool>> levels;
    bool enabled=true,active=false,drawing=false;
    float waterLevel=0.f;
    int w=0,h=0;
    Target diffuse,normals,depth,emission,ao,mist,hdr;
    RenderPlan reflectPlan;
    void read(const Navigation& n);
    void resize(ID3D11Device* device,int w,int h);
    void flip(Renderer& view);
    bool find(int zone,const Camera& camera,const Frustum& fr,float& z);
};
struct Renderer{
    PoolRenderer pools;EyeMeter eyeMeter;
    void waterReflection(const Camera& main,const Mat4& proj,const Frustum& fr);
    Display* d=nullptr;
    RegionStream storage;
    Understory undergrowth;
    Region* glade=nullptr;
    Navigation* nav=nullptr;
    int level=1,shadowSize=1536,follow=-1;
    Target colors,normals,emission,depth,liquidDepth,rawColor,trans,ao,mist,history[2],bloom,sun[4];
    ViewBlock constants{};ScreenLightData lamps{};
    int w=0,h=0,index=0;
    float scale=1;
    float exposureStops=0.f,indirectEnergy=1.f,skyWash=1.f,shaftGain=1.f;
    int daylight=0,earlyDepth=1,diagnostic=0;
    bool allowIndirect=true,allowBakedSun=true,allowHaze=true,allowPolish=true;
    Environment illumination{};int primary=-1;
    V4 directSun{};float weatherTransition=1.f,zoneOffset=0.f;
    bool first=true,reset=true;
    vector<int> participating;
    vector<uint32_t> pixels;
    atlas::State state;
    vector<atlas::Hit> hits;
    RenderPlan viewPlan,shadows,peerPlan;
    Target gateway,peerColor,peerDepth;
    int viewedDoor=-1,preferredDoor=-1;
    bool gateEnabled=true;
    int findDoor(const Camera& cam);
    float peerExposure=1,mainExposure=1;
    void prepareDoor(const Camera& cam,const Mat4& proj);
    Target& drawWorld(const Camera& camera,RenderPlan& plan,bool mirror);
    bool paintDoor(const Camera& cam,ID3D11ShaderResourceView* source);
    GpuTimer gpu;
    Mat4 prev{};V3 past{};V3 shadowPos[4]{};V3 shadowSun[4]{};
    unsigned lastPages[4]{};unsigned shadowAge[4]{};
    unsigned frame=0;
    float distanceBias=1,measuredBias=1;
    double cpuBuild=0,cpuDraw=0,simTime=0;
    unsigned nLamps=0;
    bool enableShadows=true,skipPost=false,autoBudget=true,solo=false;
    u64 shadowTriangles=0;
    int cascadeUpdates=0;
    void init(Display& display,Navigation& nav,int start,int profile,float sf);
    void size(float sf);
    void change(int profile,float sf);
    void enter(int k,bool direct);
    void select(V3 eye);
    void sky(float dt);
    void shadowPass(const Camera& camera);
    void lights(const Camera& camera);
    void render(Camera camera,float dt,bool freeze=false);
    void overlayUpdate();
    bool available(int k)const{return k>=0&&k<(int)storage.refs.size()&&storage.refs[k]->open;}
    bool loaded(int k)const{return available(k)&&storage.refs[k]->loadedPins>=storage.refs[k]->pinnedCount;}
};
}
