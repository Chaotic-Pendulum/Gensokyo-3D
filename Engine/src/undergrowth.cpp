#include "renderer.hpp"
namespace g {
namespace {
constexpr float spacing=24.f;
constexpr int cells=42;
constexpr float pitch=spacing/cells;
constexpr int radius=3;
u32 stir(u32 x){
    x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;
}
struct Dice {
    u32 key;
    float one(){key=stir(key+0x9e3779b9u);return float(key>>8)*(1.f/16777216.f);}
    float range(float lo,float hi){return lo+(hi-lo)*one();}
    int pick(int begin,int end){return begin+int(one()*(end-begin+1));}
};
float mixNoise(float x,float y,u32 salt){
    int u=int(floorf(x)),v=int(floorf(y));
    auto a=[&](int i,int j){return float(stir(u32(i)*0x45d9f3bu+u32(j)*0x56e63b5u+salt)>>8)*(1.f/16777216.f);};
    float s=ease(x-u),t=ease(y-v);
    return (a(u,v)*(1-s)+a(u+1,v)*s)*(1-t)+(a(u,v+1)*(1-s)+a(u+1,v+1)*s)*t;
}
}
void Understory::init(){
    if(!enabled)return;
    if(!fs::exists(dataDir/"habitat.bin")||!fs::exists(dataDir/"plants.tsv")||!fs::exists(dataDir/"ground/00.bvh")){
        enabled=false;return;
    }
    ifstream index(dataDir/"plants.tsv");
    int id;Label p;
    while(index>>id>>p.kind>>p.center.x>>p.center.y>>p.center.z>>p.half.x>>p.half.y>>p.half.z){
        check(id==int(prototypes.size()),"species order");
        prototypes.push_back(p);
    }
    check(prototypes.size()==84&&prototypes[36].kind=="shrub"&&prototypes[71].kind=="saffron","nursery record");
    ifstream habitat(dataDir/"habitat.bin",ios::binary);
    u32 meta[4];g::read(habitat,meta,4);
    check(meta[0]==0x314d4248u&&meta[1]==8192&&meta[2]==8192&&meta[3]==2,"habitat raster");
    mask.resize(size_t(8192)*8192);g::read(habitat,mask.data(),mask.size());
    land.read(dataDir/"ground/00.bvh",fs::file_size(dataDir/"00.wld"));
    mountain.read(dataDir/"ground/04.bvh",fs::file_size(dataDir/"04.wld"));
    shore.read(dataDir/"ground/03.bvh",fs::file_size(dataDir/"03.wld"));
    worker=thread([this]{run();});
}
void Understory::finish(){
    if(!worker.joinable())return;
    {lock_guard<mutex> l(lock);stop=true;}
    cv.notify_all();worker.join();
}
void Understory::populate(int a,int b,Patch& patch){
    patch.x=a;patch.y=b;
    struct Seed {float x,y,z;V3 normal;u32 hash;unsigned allowed;};
    Seed list[cells*cells];
    const float left=a*spacing,lower=b*spacing;
    auto fertile=[&](float x,float y){
        int i=int(floorf((x+8192.f)*.5f)),j=int(floorf((y+6656.f)*.5f));
        if(i<1||i>=8191||j<1||j>=8191)return 1u;
        int k=j*8192+i;
        return unsigned(mask[k]&mask[k+1]&mask[k-1]&mask[k+8192]&mask[k-8192]);
    };
    int count=0;unsigned allowed=0;
    for(int j=0;j<cells;j++)for(int i=0;i<cells;i++){
        Seed& q=list[j*cells+i];
        Dice d{stir(u32(a*cells+i)*0xe743af31u+u32(b*cells+j)*0x82590d0du)};
        q.x=left+(i+d.range(.027f,.973f))*pitch;
        q.y=lower+(j+d.range(.027f,.973f))*pitch;
        q.z=-400.f;q.hash=d.key;
        q.allowed=fertile(q.x,q.y);count+=q.allowed!=0;allowed|=q.allowed;
    }
    if(!count)return;
    auto sampleSurface=[&](const ContactMap& surface,unsigned zone){
    if(!(allowed&zone))return;
    surface.visit({left,lower,-260.f},{left+spacing,lower+spacing,1770.f},
        [&](V3 v0,V3 v1,V3 v2){
            V3 u=v1-v0,v=v2-v0,n=cross(u,v);
            if(abs(n.z)<.00002f||n.z*n.z<len2(n)*.105f)return true;
            V3 low=lo(lo(v0,v1),v2),high=hi(hi(v0,v1),v2);
            int x0=max(0,int(floorf((low.x-left)/pitch))),x1=min(cells-1,int(floorf((high.x-left)/pitch)));
            int y0=max(0,int(floorf((low.y-lower)/pitch))),y1=min(cells-1,int(floorf((high.y-lower)/pitch)));
            float inv=1.f/n.z;
            V3 up=unit(n.z<0?-n:n);
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                auto& q=list[y*cells+x];if(q.allowed!=zone)continue;
                float tx=q.x-v0.x,ty=q.y-v0.y;
                float s=(tx*v.y-ty*v.x)*inv,t=(ty*u.x-tx*u.y)*inv;
                if(s<-.00015f||t<-.00015f||s+t>1.00015f)continue;
                float z=v0.z+s*u.z+t*v.z;
                if(z>q.z){q.z=z;q.normal=up;}
            }
            return true;
        });
    };
    sampleSurface(land,1);sampleSurface(mountain,2);sampleSurface(shore,4);
    patch.plants.reserve(size_t(count)*3/4);
    for(auto& q:list){
        if(!q.allowed||q.z< -40.f||q.z>1740.f)continue;
        Dice d{q.hash};
        float med=mixNoise(q.x*.039f,q.y*.038f,135);
        float small=mixNoise(q.x*.31f,q.y*.328f,55);
        float shade=mixNoise(q.x*.089f,q.y*.099f,724);
        float green=sat(.45f*med+.34f*small+.39f*shade-.08f);
        float alpine=ease((q.z-900.f)*.00134f);
        float steep=1.f-ease((q.normal.z-.53f)*2.7f);
        float density=sat(.31f+green*1.02f-.47f*alpine-.187f*steep);
        if(d.one()>density)continue;
        float sample=d.one();int index;float h=1.f,depth=.016f,lean=.42f;
        if(sample<.017f+.105f*steep+.034f*alpine+(q.allowed==2?.057f:0.f)){
            index=d.pick(77,82);h=.14f+d.one()*d.range(.14f,.62f)+steep*d.one()*.64f;
            if(d.one()<.045f)h*=2.5f;
            depth=.22f;lean=.89f;
        }else if(sample<.070f+.13f*steep){
            index=d.pick(36,43);h=(.34f+.8f*d.one())*(.75f+.55f*green);depth=.064f;lean=.30f;
        }else if(sample<.105f&&med>.46f){
            index=d.pick(65,68);h=d.range(.48f,.89f);depth=.10f;
        }else if(sample<.155f&&shade<.58f){
            index=d.pick(59,64);h=d.range(.56f,1.f);
        }else if(sample<.163f&&small>.48f){
            index=med>.56f?76:75;h=d.range(.61f,.94f);
        }else if(sample<.344f){
            index=d.pick(32,35);h=d.range(.86f,2.32f);lean=.57f;
        }else if(sample<.55f){
            index=d.pick(47,54);h=d.range(.81f,2.04f);
        }else if(sample<.77f){
            index=d.pick(44,46);h=d.range(1.01f,1.99f);
        }else{
            index=d.pick(55,58);h=d.range(.54f,.98f);
        }
        if(index<=76)h*=.49f+.73f*green;
        auto& species=prototypes[index];
        V3 up=unit(lerp(V3{0,0,1},q.normal,lean));
        V3 side=unit(cross({0,1,0},up)),back=unit(cross(up,side));
        float theta=d.one()*2*pi;
        V3 X=(side*cosf(theta)+back*sinf(theta))*(h*d.range(.87f,1.187f));
        V3 Y=unit(cross(up,X))*(h*d.range(.88f,1.17f));
        V3 Z=up*h;
        Affine m{V4{X.x,Y.x,Z.x,q.x},V4{X.y,Y.y,Z.y,q.y},V4{X.z,Y.z,Z.z,q.z-depth*h-.013f}};
        patch.plants.push_back({u32(index),m.point(species.center),m.half(species.half),m});
    }
}
void Understory::grow(int a,int b,View& result){
    result.x=a;result.y=b;
    auto& transforms=result.transforms;
    transforms.reserve(67000);result.cull.reserve(67000);
    for(auto it=cache.begin();it!=cache.end();){
        if(abs(it->first.first-a)>radius+1||abs(it->first.second-b)>radius+1)it=cache.erase(it);
        else ++it;
    }
    for(int y=b-radius;y<=b+radius;y++)for(int x=a-radius;x<=a+radius;x++){
        auto [it,inserted]=cache.try_emplace(make_pair(x,y));
        if(inserted)populate(x,y,it->second);
        auto& plants=it->second.plants;
        if(plants.empty())continue;
        Bounds box;Cell cell{};cell.first=u32(transforms.size());cell.n=u32(plants.size());
        for(auto& plant:plants){
            box.add(plant.center,plant.half);
            float r=len(plant.half);
            cell.extent=max(cell.extent,r);
            transforms.push_back(plant.transform);
            result.cull.push_back({plant.center,r,plant.half,plant.shape});
        }
        cell.c=box.center();cell.h=box.half();result.grid.push_back(cell);
    }
}
void Understory::run(){
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    try{
        for(;;){
            pair<int,int> pending;
            {unique_lock<mutex> guard(lock);cv.wait(guard,[&]{return stop||requested;});
                if(stop)break;
                pending=focus;requested=false;}
            View tmp;grow(pending.first,pending.second,tmp);
            {lock_guard<mutex> guard(lock);if(stop)return;
                swap(staging,tmp);ready=true;}
        }
    }catch(const exception& e){lock_guard<mutex> l(lock);problem=e.what();}
}
bool Understory::matchSources(Region& source){
    if(valid)return true;
    if(!source.open||source.loadedPins<source.pinnedCount)return false;
    check(source.shapes.size()==prototypes.size(),"plant inventory");
    for(auto& p:source.resident)if(!p.pinned||!p.vb||!p.ib)return false;
    bed.name="groundcover";bed.index=source.index+1;
    bed.shapes=source.shapes;bed.canopies=source.canopies;bed.pages=source.pages;
    bed.canopyTexture=source.canopyTexture;bed.identity=source.identity;
    bed.resident=source.resident;bed.shades=source.shades;valid=true;
    return true;
}
Region* Understory::update(Display* d,Region& source,V3 eye,float altitude,bool allow){
    needed=enabled&&allow&&altitude<104.f&&eye.z<1750.f&&eye.z> -60.f&&abs(eye.x)<27000&&abs(eye.y)<29000;
    if(!needed)return nullptr;
    auto loc=make_pair(int(floor(eye.x/spacing)),int(floor(eye.y/spacing)));
    View tmp;bool arrived=false;
    {
        lock_guard<mutex> guard(lock);
        if(!problem.empty())throw runtime_error(problem);
        if(target!=loc){target=focus=loc;requested=true;cv.notify_one();}
        if(ready&&matchSources(source)){
            swap(tmp,staging);arrived=true;ready=false;
        }
    }
    if(arrived){
        published={tmp.x,tmp.y};
        bed.cull.swap(tmp.cull);bed.grid.swap(tmp.grid);
        bed.open=!tmp.transforms.empty();
        if(bed.open)bed.transforms=structured(d->device.Get(),tmp.transforms.data(),u32(tmp.transforms.size()),sizeof(Affine));
    }
    if(!valid||!bed.open||abs(published.first-target.first)>radius||abs(published.second-target.second)>radius)return nullptr;
    return &bed;
}
}
