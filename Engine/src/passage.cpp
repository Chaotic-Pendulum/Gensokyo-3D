#include "renderer.hpp"
namespace g {
int Renderer::findDoor(const Camera& cam){
    if(!gateEnabled||solo)return -1;
    int chosen=-1;
    Mat4 screen=projection(cam.fov,float(w)/h,.003f,27.f);
    screen[0].z-=2*cam.shiftX;screen[1].z-=2*cam.shiftY*float(w)/h;
    Frustum visible;visible.set(screen*cam.view());
    float best=32.f;
    for(int id:nav->adjacency[primary]){
        const auto& gate=nav->gates[id];
        if(!loaded(gate.dest))continue;
        float radius=clamp(gate.width*.456f,.59f,1.34f)*1.18f;
        V3 bound{abs(gate.heading.y)*radius+.04f,abs(gate.heading.x)*radius+.04f,1.46f};
        if(!visible.visible(gate.entry+V3{0,0,-.40f},bound))continue;
        auto diff=gate.entry-cam.p;float dist=len(diff);
        if(dist>21.f||dot(diff,gate.heading)<=.003f||dot(cam.front(),gate.heading)<.055f)continue;
        if(dot(diff,cam.front())<dist*.45f-1.25f)continue;
        float weight=(dist+.25f)*(1.6f-.6f*dot(unit(diff),cam.front()));
        if(id==preferredDoor)weight*=.65f;
        if(weight<best){best=weight;chosen=id;}
    }
    return chosen;
}
void Renderer::prepareDoor(const Camera& cam,const Mat4& proj){
    auto& gate=nav->gates[viewedDoor];
    Camera next=through(gate,cam);
    auto saved=constants;
    auto light=illumination;auto oldSun=directSun;float previousWeather=weatherTransition;
    auto areas=move(participating);
    bool oldReset=reset;
    int origin=primary;
    primary=gate.dest;
    reset=true;select(next.p);sky(0.f);
    auto& domain=storage.refs[primary]->name;
    float zone=domain=="echo"?38.f:domain[0]=='W'?10.f+float(atoi(domain.c_str()+1)):float(atoi(domain.c_str()));
    constants.vp=proj*viewMatrix({},next.front());
    constants.inv=constants.vp.inverse();
    constants.forward=V4(next.front(),saved.forward.w);
    constants.eyeTime={next.p,saved.eyeTime.w};
    constants.quality.w=zone;
    constants.etc[1]={}; // The four live shadow cascades belong to the camera side.
    constants.etc[4]=V4(gate.exit,0.f);
    constants.etc[5]=V4(facing(gate.angle,0),-1.f);
    Frustum fr;fr.set(proj*next.view());
    peerPlan.clear();peerPlan.kind=-1;peerPlan.cinema=true;
    peerPlan.heightF=.50f*h/tanf(next.fov*.5f);
    float proximity=ease((5.f-len(gate.entry-cam.p))*.24f);
    for(int k:participating){
        float quality=(.78f+.61f*proximity)*(k==primary?1.f:.64f);
        peerPlan.visit(*storage.refs[k],storage,fr,next.p,quality,k==primary?constants.quality.y:2600.f);
    }
    Target& result=drawWorld(next,peerPlan,true);
    forgetSRV(d->cx.Get());
    swap(peerColor,result);
    constants=saved;
    primary=origin;participating=move(areas);
    illumination=light;directSun=oldSun;weatherTransition=previousWeather;reset=oldReset;
}
bool Renderer::paintDoor(const Camera& cam,ID3D11ShaderResourceView* source){
    if(viewedDoor<0)return false;
    const Portal& gate=nav->gates[viewedDoor];
    auto& peer=*storage.refs[gate.dest];
    auto ctx=d->cx.Get();
    if(level<3){
    Camera next=through(gate,cam);
    auto saved=constants;
    Mat4 proj=projection(next.fov,float(w)/h,.06f,7200.f);
    proj[0].z-=next.shiftX*2.f;proj[1].z-=next.shiftY*2.f*float(w)/h;
    auto frustum=Frustum{};
    frustum.set(proj*next.view());
    constants.vp=proj*viewMatrix({},next.front());
    constants.inv=constants.vp.inverse();
    constants.eyeTime=V4(next.p,saved.eyeTime.w);
    constants.forward=V4(next.front(),.06f);
    constants.dim={float(peerColor.width),float(peerColor.height),1.f/peerColor.width,1.f/peerColor.height};
    constants.sun=peer.material.env.sun;constants.sunColor=peer.material.env.light;
    constants.gust=peer.material.env.extra;constants.sky=peer.material.env.ambient;
    constants.etc[4]=V4(gate.exit,0);constants.etc[5]=V4(facing(gate.angle,0),0);
    update(ctx,d->viewBuf.Get(),&constants,sizeof(constants));
    auto original=move(participating);participating={gate.dest};
    lights(next);participating=move(original);
    peerPlan.clear();peerPlan.kind=-1;peerPlan.cinema=false;peerPlan.heightF=float(peerColor.height)*.65f;
    peerPlan.visit(peer,storage,frustum,next.p,.57f,950.f);
    peerPlan.upload(d->device.Get(),ctx);storage.submit();
    auto color=peerColor.rtv.Get();
    viewport(ctx,float(peerColor.width),float(peerColor.height));
    ctx->OMSetRenderTargets(1,&color,nullptr);
    ctx->PSSetShader(d->passageSky.Get(),nullptr,0);ctx->Draw(3,0);
    ctx->OMSetRenderTargets(1,&color,peerDepth.dsv.Get());
    ctx->ClearDepthStencilView(peerDepth.dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
    ctx->OMSetDepthStencilState(d->nearDepth.Get(),0);ctx->IASetInputLayout(d->layout.Get());
    ctx->VSSetShader(d->landVS.Get(),nullptr,0);
    ctx->PSSetShader(d->passageLand.Get(),nullptr,0);
    peerPlan.execute(ctx,0);peerPlan.execute(ctx,1);
    ctx->OMSetRenderTargets(0,nullptr,nullptr);
    constants=saved;
    }
    float ev=level==3?peerExposure/max(.001f,mainExposure):1.f;
    constants.etc[4]={gate.entry,clamp(gate.width*.456f,.59f,1.34f)};
    constants.etc[5]={gate.heading.x,gate.heading.y,ease((21.f-len(gate.entry-cam.p))/11.f),ev};
    update(ctx,d->viewBuf.Get(),&constants,sizeof(constants));
    scalarTarget(ctx,gateway);
    auto preview=peerColor.srv.Get();
    ctx->PSSetShaderResources(10,1,&source);
    ctx->PSSetShaderResources(16,1,&preview);
    ctx->OMSetDepthStencilState(d->offDepth.Get(),0);ctx->IASetInputLayout(nullptr);
    ctx->VSSetShader(d->fullVS.Get(),nullptr,0);ctx->PSSetShader(d->passagePS.Get(),nullptr,0);ctx->Draw(3,0);
    return true;
}
}
