#include "renderer.hpp"
namespace g{
namespace {
constexpr DXGI_FORMAT halfColor=DXGI_FORMAT_R16G16B16A16_FLOAT;
constexpr DXGI_FORMAT bytesColor=DXGI_FORMAT_R8G8B8A8_UNORM;
float sequence(unsigned n,unsigned base){float f=1.f,q=0;while(n){f/=base;q+=f*float(n%base);n/=base;}return q;}
}
void Renderer::init(Display& display,Navigation& world,int start,int profile,float sf){
    d=&display;nav=&world;pools.read(world);
    auto memory=max<u64>(1320ull<<20,min<u64>(11400ull<<20,display.gpuBytes*48/100));
    storage.init(display.device.Get(),world,memory,start);
    undergrowth.init();
    gpu.init(display.device.Get());eyeMeter.init(display);
    state.sites=&world.sites;state.roads=&world.roads;state.selection=start;
    change(profile,sf);enter(start,true);
}
void Renderer::size(float requested){
    scale=clamp(requested,.40f,1.0f);
    w=max(192,int(d->width*scale+.5f));h=max(120,int(d->height*scale+.5f));
    auto device=d->device.Get();
    forgetSRV(d->cx.Get());d->cx->OMSetRenderTargets(0,nullptr,nullptr);
    colors.make(device,w,h,bytesColor);normals.make(device,w,h,bytesColor);
    emission.make(device,w,h,halfColor);depth.make(device,w,h,DXGI_FORMAT_UNKNOWN,true);
    liquidDepth.make(device,w,h,DXGI_FORMAT_UNKNOWN,true);
    rawColor.make(device,w,h,halfColor);trans.make(device,w,h,halfColor);
    ao.make(device,(w+1)/2,(h+1)/2,DXGI_FORMAT_R8G8_UNORM);
    int step=level>=2?2:3;
    mist.make(device,(w+step-1)/step,(h+step-1)/step,halfColor);
    gateway.make(device,w,h,halfColor);
    int pw=level>=2?w:(w+1)/2,ph=level>=2?h:(h+1)/2;
    peerColor.make(device,pw,ph,halfColor);
    if(level==3)peerDepth.reset();
    else peerDepth.make(device,pw,ph,DXGI_FORMAT_UNKNOWN,true);
    for(auto& p:history)p.make(device,d->width,d->height,halfColor);
    bloom.make(device,(d->width+3)/4,(d->height+3)/4,DXGI_FORMAT_R11G11B10_FLOAT);
    if(level==3)pools.resize(device,w,h);
    reset=true;
    state.w=d->width;state.h=d->height;state.metrics.internalX=w;state.metrics.internalY=h;
    pixels.assign(size_t(state.w)*state.h,0);
    logline("Internal resolution ",w,"x",h," output ",state.w,"x",state.h);
}
void Renderer::change(int profile,float sf){
    level=clamp(profile,0,3);
    viewPlan.cinema=level==3;
    shadowSize=level>=2?2048:level==1?1536:1024;
    for(auto& sh:sun)if(sh.width!=shadowSize)sh.make(d->device.Get(),shadowSize,shadowSize,DXGI_FORMAT_UNKNOWN,true);
    for(int i=0;i<4;++i){shadowAge[i]=0;constants.etc[1][i]=0;}
    state.metrics.quality=level;
    distanceBias=1.f;
    size(sf);
}
void Renderer::enter(int k,bool direct){
    if(!available(k))return;
    primary=k;state.current=k;
    auto& zone=*storage.refs[k];
    storage.prefetch(zone);storage.submit();
    if(direct){
        reset=true;distanceBias=level>=2?1.05f:.79f;illumination=zone.material.env;
        for(int i=0;i<4;i++){shadowAge[i]=0;constants.etc[1][i]=0;}
    }
    logline("active ",zone.name,direct?" direct":" continuous");
}
void Renderer::select(V3 eye){
    participating.clear();participating.push_back(primary);
    auto& site=nav->sites[primary];
    if(!site.main||solo)return;
    bool under=(site.id=="09"||site.id=="16");
    for(int i=0;i<int(nav->sites.size());++i){
        if(i==primary||!nav->sites[i].main||!available(i))continue;
        auto& other=nav->sites[i];
        bool underground=other.id=="09"||other.id=="16";
        float distance=nav->range(i,eye);
        bool nearLink=false;
        for(auto&e:nav->seams)if((e.a==primary&&e.b==i)||(e.b==primary&&e.a==i)){
            if(len(eye-e.p)<(under!=underground?98.f:365.f))nearLink=true;
        }
        if(under!=underground&&!nearLink)continue;
        if(nearLink||distance<(under?920.f:1150.f)+clamp(eye.z-100.f,0.f,1500.f)){
            participating.push_back(i);storage.prefetch(*storage.refs[i]);
        }
    }
    if(!under)for(int i=int(nav->sites.size());i<int(storage.refs.size());++i)
        if(storage.refs[i]->open)participating.push_back(i);
}
void Renderer::sky(float dt){
    auto& district=*storage.refs[primary];
    auto cfg=district.material.env;
    if(level>=1){
        cfg.light.w=district.indirect.exposure;
        cfg.ambient.w*=skyWash;
        if(district.name=="01"){
            cfg.ambient={.318f,.416f,.562f,.00057f*skyWash};
            cfg.light={1.0f,.653f,.406f,cfg.light.w};
        }
        if(district.name=="04"){
            cfg.ambient={.251f,.354f,.515f,.000098f*skyWash};
            cfg.light={1.f,.715f,.452f,cfg.light.w};
        }
        if(district.name=="03")cfg.ambient={.283f,.371f,.491f,.00034f*skyWash};
        if(district.name=="06"){
            cfg.ambient={.037f,.081f,.208f,.0018f*skyWash};
            cfg.extra.y=.025f;cfg.extra.w=.968f;
        }
        if(district.name=="09"){
            cfg.ambient={.048f,.076f,.157f,.0021f*skyWash};
            cfg.extra.y=.61f;cfg.extra.w=1.f;
        }
        if(district.name=="10")cfg.ambient.w=.00051f*skyWash;
        if(district.name=="W16"){cfg.ambient={.036f,.079f,.135f,.000085f*skyWash};cfg.extra.y=0.f;}
        if(district.name=="W15")cfg.ambient={.099f,.157f,.233f,.00164f*skyWash};
        if(district.name=="W19")cfg.ambient={.26f,.149f,.183f,.0019f*skyWash};
        if(district.name=="W24")cfg.ambient={.223f,.197f,.316f,.00098f*skyWash};
        if(district.name=="W26")cfg.ambient={.197f,.19f,.292f,.00102f*skyWash};
        if(district.name=="W27")cfg.ambient={.125f,.045f,.048f,.0024f*skyWash};
        if(district.name=="W21")cfg.ambient={.048f,.073f,.137f,.00119f*skyWash};
    }
    const float t=reset?1.f:1.f-expf(-min(.1f,dt)*.65f);
    auto mix=[&](V4 a,V4 b){return a+(b-a)*t;};
    auto s=mix(illumination.sun,cfg.sun);
    illumination.sun={unit(s.xyz()),s.w};
    illumination.light=mix(illumination.light,cfg.light);
    illumination.ambient=mix(illumination.ambient,cfg.ambient);
    illumination.extra=mix(illumination.extra,cfg.extra);
    weatherTransition=t;
    V4 source{cfg.light.xyz(),cfg.sun.w};
    if(level>0&&allowBakedSun&&enableShadows&&district.indirect.sun){
        auto& f=district.indirect.info;
        source=V4(f.sourceRGB.xyz(),f.sourceDir.w);
    }
    directSun=mix(directSun,source);
    constants.sun=illumination.sun;constants.sunColor=illumination.light;constants.sky=illumination.ambient;constants.gust=illumination.extra;
}
void Renderer::lights(const Camera& cam){
    struct Near{const Light* ptr;float score;};
    static thread_local vector<Near> pick;
    pick.clear();
    auto eye=cam.p;
    float yScale=1.f/tanf(cam.fov*.5f),xScale=yScale*h/w;
    V3 direction=cam.front(),u=cam.right(),v=cam.up();
    for(int k:participating)for(auto& l:storage.refs[k]->lights){
        V3 delta=l.posRadius.xyz()-eye;float dist=len2(delta);
        float r=l.posRadius.w;
        if(dist>(r+106.f)*(r+106.f)||dot(direction,delta)+r<=.02f)continue;
        float score=max3(l.colorEnergy.xyz())/(1.f+dist);
        if(score<.00006f)continue;
        pick.push_back({&l,score});
    }
    int limit=min(int(pick.size()),level==0?84:level==1?144:192);
    partial_sort(pick.begin(),pick.begin()+limit,pick.end(),[](const Near& a,const Near& b){return a.score>b.score;});
    memset(lamps.tiles,0,sizeof(lamps.tiles));
    uint8_t counts[18][32]{};
    nLamps=0;
    for(int i=0;i<limit;i++){
        const auto& l=*pick[i].ptr;
        V3 p=l.posRadius.xyz()-eye;
        float radius=l.posRadius.w;
        int x0=0,x1=31,y0=0,y1=17;
        float z=dot(direction,p);
        if(z>radius+.1f){
            float x=dot(u,p),y=-dot(v,p);
            auto bound=[&](float c,float ext,float s,float k){
                float t=(c+ext)/(z-(c+ext>=0?radius:-radius));
                float f=(c-ext)/(z-(c-ext<=0?radius:-radius));
                return pair<int,int>{int(floorf((f*s*.5f+.5f)*k)),int(floorf((t*s*.5f+.5f)*k))};
            };
            auto bx=bound(x,radius,xScale,32),by=bound(y,radius,yScale,18);
            x0=max(x0,bx.first);x1=min(x1,bx.second);
            y0=max(y0,by.first);y1=min(y1,by.second);
            if(x0>x1||y0>y1)continue;
        }
        lamps.sources[nLamps++]=l;
        for(int a=y0;a<=y1;++a)for(int b=x0;b<=x1;++b)if(counts[a][b]<16)lamps.tiles[a][b][counts[a][b]++]=static_cast<unsigned char>(nLamps);
    }
    update(d->cx.Get(),d->lightBuf.Get(),&lamps,sizeof(lamps));
}
void Renderer::shadowPass(const Camera& cam){
    auto cx=d->cx.Get();cascadeUpdates=0;shadowTriangles=0;
    if(!enableShadows||constants.sun.w<.005f){constants.etc[1]={};return;}
    V3 axis=constants.sun.xyz();
    float distances[]={21,69,215,760};
    int count=level==0?3:4;
    int chosen=-1;float rank=0;
    for(int i=0;i<count;++i){
        float offset=distances[i];
        float movement=len(cam.p-shadowPos[i]);
        float urgency=movement/(offset*.18f);
        if(shadowAge[i]==0){chosen=i;break;}
        if(dot(axis,shadowSun[i])<.99994f)urgency=max(urgency,1.4f);
        if(storage.changes!=lastPages[i] && frame-shadowAge[i]>unsigned(4+i*5))urgency=max(urgency,1.1f+float(frame-shadowAge[i])*.008f);
        if(urgency>1.f&&urgency>rank){rank=urgency;chosen=i;}
    }
    if(chosen<0)return;
    int i=chosen;
    V3 up=fabs(axis.z)>.963f?V3{0,1,0}:V3{0,0,1};
    float r=distances[i];float texel=r*2.f/shadowSize;
    float depthSpan=std::max(420.f,r*3.8f);
    V3 center=cam.p;
    auto lightView=viewMatrix(center+axis*(depthSpan*.5f),-axis,up);
    lightView[0].w=roundf(lightView[0].w/texel)*texel;
    lightView[1].w=roundf(lightView[1].w/texel)*texel;
    Mat4 light=orthographic(r,depthSpan)*lightView;
    constants.shadow[i]=light;constants.etc[0]={float(i),1.f/float(shadowSize),0,0};
    constants.etc[1][i]=texel;
    Frustum fr;fr.set(light);shadows.clear();shadows.kind=i;
    shadows.heightF=float(h)*.57f;
    float coverage=level>=2?.74f:(level==1?.58f:.43f);
    for(int id:participating){
        auto& z=*storage.refs[id];
        if(z.name=="00"&&i<2)continue;
        shadows.visit(z,storage,fr,cam.p,coverage*clamp(distanceBias,.50f,1.f)*(i==0?1.f:.84f),r*2.7f+60.f);
    }
    if(glade&&i<2)shadows.visit(*glade,storage,fr,cam.p,.52f,42.f);
    shadows.upload(d->device.Get(),cx);
    update(cx,d->viewBuf.Get(),&constants,sizeof(constants));
    cx->OMSetRenderTargets(0,nullptr,sun[i].dsv.Get());
    cx->ClearDepthStencilView(sun[i].dsv.Get(),D3D11_CLEAR_DEPTH,1.f,0);
    viewport(cx,float(shadowSize),float(shadowSize));
    cx->OMSetDepthStencilState(d->farDepth.Get(),0);
    cx->RSSetState(d->sunRaster.Get());cx->IASetInputLayout(d->layout.Get());
    cx->VSSetShader(d->shadowVS.Get(),nullptr,0);cx->PSSetShader(nullptr,nullptr,0);
    shadows.execute(cx,2);
    cx->PSSetShader(d->maskPS.Get(),nullptr,0);shadows.execute(cx,3);
    cascadeUpdates++;shadowTriangles=shadows.triangles;
    lastPages[i]=storage.changes;shadowAge[i]=frame+1;shadowSun[i]=axis;shadowPos[i]=cam.p;
}
void Renderer::overlayUpdate(){
    pixels.resize(size_t(state.w)*state.h);
    fill(pixels.begin(),pixels.end(),0);
    state.metrics.resident=int(storage.resident>>20);
    atlas::draw(state,pixels.data(),hits);
    d->updateUI(pixels);
}
// Both sides of a movie-quality threshold use the same material evaluation,
// light probes, sun, transparency and volume scattering. Only the observer
// adds temporal history, bloom, exposure, the colour transform and UI.
Target& Renderer::drawWorld(const Camera& camera,RenderPlan& plan,bool mirror){
    auto c=d->cx.Get();
    const auto& domain=storage.refs[primary]->name;
    lights(camera);
    ID3D11Buffer* viewCB=d->viewBuf.Get();ID3D11Buffer* lightCB=d->lightBuf.Get();
    auto& ra=storage.refs[primary]->indirect;
    auto film=ra.info;
    if(!allowBakedSun||!enableShadows||level==0||!ra.sun||dot(constants.sun.xyz(),film.sourceDir.xyz())<.999f)film.strength.x=0;
    film.strength.y=(level>=1&&allowIndirect&&ra.energy)?indirectEnergy:0.f;
    film.strength.z=skyWash;film.strength.w=shaftGain;
    float ev=exposureStops+(mirror?0.f:eyeMeter.ev);
    film.observer={exposureStops+(mirror?0.f:eyeMeter.ev),eyeMeter.lantern&&!mirror?1.f:0.f,eyeMeter.ev,0};
    film.hazeParams.w=pools.drawing?1.f:float(level);
    if(pools.active&&!mirror){
        film.waterPlane={pools.waterLevel,1.f,1.f/pools.w,1.f/pools.h};
        auto pool=pools.hdr.srv.Get();c->PSSetShaderResources(28,1,&pool);
    }
    bool atmosphere=level>=1&&allowHaze&&ra.medium;
    if(!atmosphere)film.hazeMin.w=0.f;
    if(level>=1){
        if(domain=="01"){film.strength.y*=1.52f;ev+=.086f;film.strength.w*=.60f;}
        if(domain=="04"){film.strength.y*=.96f;film.strength.w*=.42f;ev-=.028f;}
        if(domain=="W18"||domain=="W17"||domain=="W21")ev+=.58f;
        if(domain=="16")ev+=.18f;
        if(domain=="09"){ev+=.51f;film.strength.y*=1.38f;}
        if(domain=="03"){ev-=.28f;film.strength.w*=.265f;}
        if(domain=="05"){ev+=.03f;film.strength.w*=.52f;}
        if(domain=="06"){ev+=.30f;film.strength.w*=.62f;}
        if(domain=="07"){ev-=.32f;film.strength.w*=.28f;}
        if(domain=="08"){ev+=.115f;film.strength.w*=.57f;}
        if(domain=="10"){ev-=.30f;film.strength.w*=.29f;}
        if(domain=="02"){ev-=.145f;film.strength.w*=.42f;}
        if(domain=="W11"){ev-=.24f;film.strength.w*=.55f;}
        if(domain=="W16"){ev-=.22f;film.strength.y*=.58f;film.strength.w*=.08f;}
        if(domain=="W15"){ev-=.09f;film.strength.y*=.79f;}
        if(domain=="W17"){ev-=.21f;film.strength.y*=.81f;}
        if(domain=="W19"){ev-=.29f;film.strength.y*=.81f;}
        if(domain=="W21"){ev-=.18f;film.strength.y*=.91f;}
        if(domain=="W22"){ev-=.21f;film.hazeParams.y*=.73f;}
        if(domain=="W24"){ev-=.17f;film.strength.y*=.83f;film.strength.w*=.67f;}
        if(domain=="W26"){ev-=.25f;film.strength.y*=.81f;}
        if(domain=="W27"){ev+=.16f;film.strength.y*=.75f;film.strength.w*=.61f;}
        if(domain=="06"){ev-=.28f;film.strength.y*=.88f;film.hazeParams.y*=.57f;}
        if(domain=="13"){ev-=.19f;film.strength.w*=.37f;}
        if(domain=="14"){ev-=.42f;film.strength.w*=.22f;}
        if(domain=="15"){ev-=.29f;film.strength.w*=.31f;}
        if(domain=="17"){ev-=.18f;film.strength.w*=.4f;}
    }
    film.weather=directSun;
    film.observer.w=ease((dot(constants.sun.xyz(),film.sourceDir.xyz())-.999f)*1000.f);
    if(!mirror){
        float cameraOffset=film.observer.x;
        zoneOffset+=(ev-cameraOffset-zoneOffset)*weatherTransition;
        ev=cameraOffset+zoneOffset;
    }
    film.lens={ev,float(frame%16),diagnostic?float(diagnostic)+1.f:1.f,camera.lens};
    (mirror?peerExposure:mainExposure)=constants.sunColor.w*exp2f(ev);
    auto fb=d->filmBuf.Get();update(c,fb,&film,sizeof(film));c->PSSetConstantBuffers(3,1,&fb);
    ID3D11ShaderResourceView* rt[]={ra.energy.Get(),ra.direction.Get(),ra.sun.Get(),d->lookCube.Get()};
    auto track=d->roadEdges.Get();c->PSSetShaderResources(30,1,&track);
    auto leafSet=d->leafSprays.Get();c->PSSetShaderResources(29,1,&leafSet);
    auto relief=d->terrainMap.Get();c->PSSetShaderResources(27,1,&relief);
    auto ambient=ra.medium.Get();c->PSSetShaderResources(25,1,&ambient);
    c->PSSetShaderResources(20,4,rt);auto captures=ra.specular.Get();c->PSSetShaderResources(24,1,&captures);
    c->VSSetConstantBuffers(0,1,&viewCB);c->PSSetConstantBuffers(0,1,&viewCB);c->PSSetConstantBuffers(1,1,&lightCB);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11SamplerState* samplers[]={d->surfaceSampler.Get(),d->linearSampler.Get(),d->compareSampler.Get(),d->pointSampler.Get()};
    c->PSSetSamplers(0,4,samplers);
    ID3D11ShaderResourceView* maps[]={d->albedoMaps.Get(),d->normalMaps.Get()};
    c->PSSetShaderResources(1,2,maps);
    plan.upload(d->device.Get(),c);
    if(!mirror)shadowPass(camera);if(!mirror)gpu.mark(c);storage.submit();
    update(c,d->viewBuf.Get(),&constants,sizeof(constants));
    c->RSSetState(d->meshRaster.Get());
    c->OMSetDepthStencilState(d->nearDepth.Get(),0);
    c->IASetInputLayout(d->layout.Get());c->VSSetShader(d->landVS.Get(),nullptr,0);c->PSSetShader(d->landPS.Get(),nullptr,0);
    auto md=depth.dsv.Get();
    ID3D11RenderTargetView* buffers[]={colors.rtv.Get(),normals.rtv.Get(),emission.rtv.Get()};
    viewport(c,float(w),float(h));
    c->ClearDepthStencilView(md,D3D11_CLEAR_DEPTH,0,0);
    // Reject expensive multilayer foliage before shading. This uses the
    // exact same deformed positions and coverage masks as the colour pass.
    if(earlyDepth==1 || (earlyDepth==2&&(domain=="01"||domain=="09"))){
        c->OMSetRenderTargets(0,nullptr,md);
        c->PSSetShader(nullptr,nullptr,0);
        plan.execute(c,4);
        c->PSSetShader(d->coveragePS.Get(),nullptr,0);
        plan.execute(c,5);
        c->OMSetDepthStencilState(d->identicalDepth.Get(),0);
        c->PSSetShader(d->coveredPS.Get(),nullptr,0);
    }
    c->OMSetRenderTargets(3,buffers,md);plan.execute(c,0);
    if(!mirror)gpu.mark(c);
    c->OMSetRenderTargets(0,nullptr,nullptr);
    c->VSSetShader(d->fullVS.Get(),nullptr,0);c->IASetInputLayout(nullptr);c->OMSetDepthStencilState(d->offDepth.Get(),0);
    auto bind=[&](int slot,ID3D11ShaderResourceView* tex){c->PSSetShaderResources(slot,1,&tex);};
    auto full=[&](ID3D11PixelShader* ps){c->PSSetShader(ps,nullptr,0);c->Draw(3,0);};
    bind(3,colors.srv.Get());bind(4,normals.srv.Get());bind(5,depth.srv.Get());bind(12,emission.srv.Get());
    for(int j=0;j<4;j++)bind(6+j,sun[j].srv.Get());
    const auto& area=*storage.refs[primary];
    auto probeBuffer=d->probeBuf.Get();
    update(c,probeBuffer,area.volumeBox,sizeof(area.volumeBox));
    c->PSSetConstantBuffers(2,1,&probeBuffer);bind(17,area.openness.Get());
    scalarTarget(c,ao);full(d->aoPS.Get());
    if(atmosphere){
        scalarTarget(c,mist);full(d->volumetricPS.Get());
        c->OMSetRenderTargets(0,nullptr,nullptr);bind(26,mist.srv.Get());
    }else bind(26,nullptr);
    if(!mirror)gpu.mark(c);
    scalarTarget(c,rawColor);bind(13,ao.srv.Get());full(d->lightPS.Get());
    if(!pools.drawing&&level>=2&&allowPolish&&!diagnostic){
        scalarTarget(c,trans);bind(10,rawColor.srv.Get());full(d->polishPS.Get());
        c->OMSetRenderTargets(0,nullptr,nullptr);
        bind(10,nullptr);swap(trans,rawColor);
    }
    if(!mirror)gpu.mark(c);
    bool hasSheets=!pools.drawing&&any_of(plan.packets.begin(),plan.packets.end(),[](const DrawPacket&q){return q.flags&(Water|Glass);});
    if(hasSheets){
        c->OMSetRenderTargets(0,nullptr,nullptr);
        c->CopyResource(liquidDepth.texture.Get(),depth.texture.Get());c->CopyResource(trans.texture.Get(),rawColor.texture.Get());
        auto glass=trans.rtv.Get();c->OMSetRenderTargets(1,&glass,liquidDepth.dsv.Get());
        c->OMSetDepthStencilState(d->nearDepth.Get(),0);
        c->IASetInputLayout(d->layout.Get());c->VSSetShader(d->landVS.Get(),nullptr,0);c->PSSetShader(d->sheetPS.Get(),nullptr,0);
        bind(10,rawColor.srv.Get());plan.execute(c,1);
        c->VSSetShader(d->fullVS.Get(),nullptr,0);c->IASetInputLayout(nullptr);
        c->OMSetDepthStencilState(d->offDepth.Get(),0);
    }
    c->OMSetRenderTargets(0,nullptr,nullptr);
    if(hasSheets)bind(5,liquidDepth.srv.Get());
    Target* result=hasSheets?&trans:&rawColor;
    if(!pools.drawing&&abs(camera.p.x+1490.f)<1520.f&&abs(camera.p.y-5345.f)<2200.f&&camera.p.z>42.f){
        Target& dest=hasSheets?rawColor:trans;
        bind(10,result->srv.Get());scalarTarget(c,dest);full(d->sprayPS.Get());
        c->OMSetRenderTargets(0,nullptr,nullptr);result=&dest;
    }
    return *result;
}
void Renderer::render(Camera camera,float dt,bool freeze){
    double t0=now();
    storage.pump();
    eyeMeter.update(*d,dt,reset,freeze&&dt<=1.f/59.f);
    simTime+=freeze?0.:dt;
    if(!reset&&!solo&&len2(camera.p-past)>1.e-10f){
        int region=follow>=0?follow:nav->crossed(primary,past,camera.p);
        if(region!=primary&&available(region))enter(region,false);
    }
    select(camera.p);sky(dt);
    float aspect=float(w)/h;
    if(camera.lens>0.f)camera.fov=clamp(2.f*atanf(18.f/(aspect*camera.lens)),.18f,1.92f);
    float reach=nav->sites[primary].main?19500.f:8400.f;
    float nearP=.058f;
    Mat4 proj=projection(camera.fov,aspect,nearP,reach);
    proj[0].z-=2.f*camera.shiftX;proj[1].z-=2.f*camera.shiftY*aspect;
    float jx=(sequence((frame%16)+1,2)-.5f)/float(w);
    float jy=(sequence((frame%16)+1,3)-.5f)/float(h);
    if(skipPost){jx=0;jy=0;}
    proj[0].z+=jx*2.f;proj[1].z-=jy*2.f;
    Mat4 relative=proj*viewMatrix({},camera.front());
    constants.vp=relative;constants.inv=relative.inverse();
    constants.previous=prev;
    V3 displacement=camera.p-past;
    for(int r=0;r<4;++r)constants.previous[r].w+=dot(constants.previous[r].xyz(),displacement);
    if(reset||len(displacement)>80.f)constants.previous=relative;
    constants.eyeTime={camera.p,float(simTime)};
    constants.dim={float(w),float(h),1.f/w,1.f/h};
    constants.forward={camera.front(),nearP};
    auto& domain=storage.refs[primary]->name;
    float zone=domain=="echo"?38.f:domain[0]=='W'?10.f+float(atoi(domain.c_str()+1)):float(atoi(domain.c_str()));
    float ground=state.relief?state.relief->sample(camera.p.x,camera.p.y):0.f;
    float altitude=nav->sites[primary].main?max(0.f,camera.p.z-max(-250.f,ground)):0.f;
    bool mainLand=nav->sites[primary].main&&domain!="09"&&domain!="16";
    glade=undergrowth.update(d,*storage.refs.back(),camera.p,altitude,mainLand&&!solo&&level>0);
    constants.quality={level>=1?3.f:0.f,reach,altitude,zone};
    constants.etc[2]={jx,jy,(reset||skipPost)?0.f:1.f,scale<.82f?.37f:.25f};
    constants.etc[3]={1.f/d->width,1.f/d->height,scale,float(frame%16)};
    constants.etc[4]={};constants.etc[5]={};
    state.x=camera.p.x;state.y=camera.p.y;state.z=camera.p.z;state.yaw=camera.yaw;
    auto c=d->cx.Get();
    Frustum fr;fr.set(proj*camera.view());
    viewPlan.clear();viewPlan.kind=-1;viewPlan.heightF=.50f*h/tanf(camera.fov*.5f);
    const float profile=level==3?1.72f:level==2?1.28f:level==1?1.f:.72f;
    for(int k:participating){
        float main=k==primary?1.f:.78f;
        viewPlan.visit(*storage.refs[k],storage,fr,camera.p,distanceBias*profile*main,reach);
    }
    if(!solo&&nav->sites[primary].main&&domain!="09"&&domain!="16"){
        for(int k=0;k<int(nav->sites.size());k++){
            auto& item=nav->sites[k];
            if(!item.main||item.id=="09"||item.id=="16"||find(participating.begin(),participating.end(),k)!=participating.end())continue;
            if(available(k))viewPlan.horizon(*storage.refs[k],storage,fr,camera.p);
        }
    }
    if(glade)viewPlan.visit(*glade,storage,fr,camera.p,max(.4f,distanceBias)*profile*.87f,75.f);
    uint64_t budget=level==3?14100000ull:level==2?7100000:level==1?3800000:2250000;
    if(autoBudget&&viewPlan.triangles>budget*1.07)
        distanceBias=max(.18f,distanceBias*max(.77f,float(sqrt(double(budget)/double(viewPlan.triangles)))));
    else if(autoBudget&&viewPlan.triangles<budget*.85)distanceBias=min(1.f,distanceBias+.018f);
    cpuBuild=(now()-t0)*1000.;
    auto t1=now();
    gpu.begin(c);
    viewedDoor=findDoor(camera);
    waterReflection(camera,proj,fr);
    if(level==3&&viewedDoor>=0)prepareDoor(camera,proj);
    ID3D11ShaderResourceView* source=drawWorld(camera,viewPlan,false).srv.Get();
    auto bind=[&](int slot,ID3D11ShaderResourceView* tex){c->PSSetShaderResources(slot,1,&tex);};
    auto full=[&](ID3D11PixelShader* ps){c->PSSetShader(ps,nullptr,0);c->Draw(3,0);};
    if(paintDoor(camera,source))source=gateway.srv.Get();
    gpu.mark(c);
    scalarTarget(c,history[index]);bind(10,source);bind(11,history[index^1].srv.Get());
    full(d->temporalPS.Get());gpu.mark(c);
    c->OMSetRenderTargets(0,nullptr,nullptr);bind(10,history[index].srv.Get());
    eyeMeter.queue(*d);scalarTarget(c,bloom);full(d->bloomPS.Get());
    auto target=d->outputView.Get();c->OMSetRenderTargets(1,&target,nullptr);viewport(c,float(d->width),float(d->height));
    bind(14,d->uiSrv.Get());bind(15,bloom.srv.Get());full(d->finalPS.Get());
    gpu.end(c);forgetSRV(c);c->OMSetRenderTargets(0,nullptr,nullptr);
    index^=1;frame++;
    // History is reconstructed on the output grid. Reproject onto that grid,
    // never onto the previous sub-pixel raster position.
    proj[0].z-=jx*2.f;proj[1].z+=jy*2.f;
    prev=proj*viewMatrix({},camera.front());past=camera.p;reset=false;cpuDraw=(now()-t1)*1000.;
}
}
