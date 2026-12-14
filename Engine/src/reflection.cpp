#include "renderer.hpp"
namespace g {
void PoolRenderer::read(const Navigation& nav){
    levels.resize(nav.sites.size());
    ifstream f(dataDir/"waterlevels.tsv",ios::binary);
    string key;Pool level{};
    while(f>>key>>level.z>>level.size>>level.x0>>level.y0>>level.x1>>level.y1){
        int k=nav.index(key);if(k<0||level.size<16.f)continue;
        // Keep one near-planar receiver per physical height. Multiple tiles
        // of the same lake project to exactly the same reflected camera.
        bool joined=false;
        for(auto& q:levels[k])if(abs(q.z-level.z)<.08f){
            q.x0=min(q.x0,level.x0);q.x1=max(q.x1,level.x1);
            q.y0=min(q.y0,level.y0);q.y1=max(q.y1,level.y1);
            q.size+=level.size;joined=true;break;
        }
        if(!joined)levels[k].push_back(level);
    }
}
void PoolRenderer::resize(ID3D11Device* device,int W,int H){
    int width=max(1,int(W*.63f+.5f)),height=max(1,int(H*.63f+.5f));
    w=width;h=height;
    diffuse.make(device,w,h,DXGI_FORMAT_R8G8B8A8_UNORM);
    normals.make(device,w,h,DXGI_FORMAT_R8G8B8A8_UNORM);
    emission.make(device,w,h,DXGI_FORMAT_R16G16B16A16_FLOAT);
    depth.make(device,w,h,DXGI_FORMAT_UNKNOWN,true);
    ao.make(device,(w+1)/2,(h+1)/2,DXGI_FORMAT_R8G8_UNORM);
    mist.make(device,(w+2)/3,(h+2)/3,DXGI_FORMAT_R16G16B16A16_FLOAT);
    hdr.make(device,w,h,DXGI_FORMAT_R16G16B16A16_FLOAT);
}
void PoolRenderer::flip(Renderer& r){
    swap(r.w,w);swap(r.h,h);
    swap(r.colors,diffuse);swap(r.normals,normals);swap(r.emission,emission);
    swap(r.depth,depth);swap(r.ao,ao);swap(r.mist,mist);swap(r.rawColor,hdr);
}
// Validate both direction and projected area before scheduling any work.
bool PoolRenderer::find(int zone,const Camera& view,const Frustum& fr,float& z){
    if(!enabled||zone<0||zone>=int(levels.size()))return false;
    float best=.015f;
    for(auto& p:levels[zone]){
        float height=view.p.z-p.z;
        if(height<.054f||height>890.f)continue;
        float ex=(p.x1-p.x0)*.5f,ey=(p.y1-p.y0)*.5f;
        V3 center{p.x0+ex,p.y0+ey,p.z};
        if(!fr.visible(center,V3{ex,ey,.22f}))continue;
        V3 v=center-view.p;
        V3 q{clamp(view.p.x,p.x0,p.x1),clamp(view.p.y,p.y0,p.y1),p.z};
        float nearest=len(q-view.p);
        float a=p.size*max(.22f,height/max(1.f,nearest))/(nearest*nearest+13.f);
        if(a<=best)continue;
        // Limit the visible water reflection to locations whose view
        // actually intersects the near half-space of the lake.
        float support=dot(v,view.front())+ex*abs(view.front().x)+ey*abs(view.front().y);
        if(support<.1f)continue;
        best=a;z=p.z;
    }
    return best>.015f;
}
void Renderer::waterReflection(const Camera& main,const Mat4& proj,const Frustum& fr){
    pools.active=false;
    if(level<3||diagnostic||viewedDoor>=0||!pools.enabled)return;
    if(none_of(viewPlan.packets.begin(),viewPlan.packets.end(),[](const DrawPacket& p){return (p.flags&Water)!=0;}))return;
    float z=0;
    if(!pools.find(primary,main,fr,z))return;
    Camera reflected=main;reflected.p.z=2.f*z-main.p.z;reflected.pitch=-main.pitch;
    Mat4 reverse=proj;reverse[1].z=-reverse[1].z;
    Frustum reflectionFr;reflectionFr.set(reverse*reflected.view());
    auto saved=constants;
    pools.flip(*this);
    pools.drawing=true;
    constants.vp=reverse*viewMatrix({},reflected.front());constants.inv=constants.vp.inverse();
    constants.eyeTime=V4(reflected.p,saved.eyeTime.w);
    constants.forward=V4(reflected.front(),saved.forward.w);
    constants.dim={float(w),float(h),1.f/w,1.f/h};
    constants.etc[4]={0,0,z+.041f,0};constants.etc[5]={0,0,1,-1};
    auto& plan=pools.reflectPlan;plan.clear();plan.kind=-1;plan.cinema=true;
    plan.heightF=float(h)*.5f/tanf(main.fov*.5f);
    plan.clipFloor=z-.06f;
    float q=clamp(distanceBias*.73f,.37f,.87f);
    for(int k:participating){
        auto& source=*storage.refs[k];
        if(source.name=="forest"&&main.p.z-z>280.f)continue;
        plan.visit(source,storage,reflectionFr,reflected.p,q*(k==primary?1.f:.68f),k==primary?6000.f:1800.f);
    }
    drawWorld(reflected,plan,true);
    forgetSRV(d->cx.Get());
    pools.drawing=false;
    pools.flip(*this);
    constants=saved;
    pools.waterLevel=z;pools.active=true;
}
}
