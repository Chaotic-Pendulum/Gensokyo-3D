#include "renderer.hpp"
namespace g {
// The 64 by 36 luminance samples come from the HDR image, before bloom,
// grading bias, UI and user exposure compensation. The history texture
// already stores scene depth. Nothing is captured outside this program.
void EyeMeter::init(Display& d){
    target.make(d.device.Get(),64,36,DXGI_FORMAT_R8G8B8A8_UNORM);
    D3D11_TEXTURE2D_DESC desc{};target.texture->GetDesc(&desc);
    desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    desc.Usage=D3D11_USAGE_STAGING;desc.MiscFlags=0;
    for(auto& q:ring)hr(d.device->CreateTexture2D(&desc,nullptr,&q.readback),"exposure staging");
}
void EyeMeter::update(Display& d,float dt,bool cut,bool stationary){
    if(!enabled){ev=0;return;}
    if(cut){
        for(auto& q:ring)q.pending=false;
        ev=goal=0;seq=0;initialized=false;
    }
    int latest=-1;int stream=0;
    for(int i=0;i<4;i++)if(ring[i].pending&&(latest<0||ring[i].serial<stream)){
        latest=i;stream=ring[i].serial;
    }
    if(latest>=0){
        auto& q=ring[latest];auto c=d.cx.Get();
        D3D11_MAPPED_SUBRESOURCE value{};
        HRESULT rc=c->Map(q.readback.Get(),0,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&value);
        if(rc!=DXGI_ERROR_WAS_STILL_DRAWING){
            hr(rc,"read luminance");
            int bins[256]={},sum=0,close=0,count=0;
            for(int y=0;y<36;y++){
                auto row=(const unsigned char*)value.pData+y*value.RowPitch;
                for(int x=0;x<64;x++){
                    int a=row[x*4];int amount=(x>=12&&x<52&&y>=6&&y<30)?2:1;
                    bins[a]+=amount;sum+=a*amount;close+=row[x*4+1]*amount;count+=amount;
                }
            }
            c->Unmap(q.readback.Get(),0);q.pending=false;
            auto percentile=[&](float p){
                int cur=0;for(int i=0;i<256;i++){cur+=bins[i];if(cur>=int(count*p))return float(i);}
                return 255.f;
            };
            float nearRatio=close/(255.f*count);
            brightness=.55f*float(sum)/count+.28f*percentile(.82f)+.17f*percentile(.95f);
            float limit=2.25f+1.5f*ease(nearRatio*2.35f);
            float desired=clamp(log2f(63.f/max(2.f,brightness))*1.65f,0.f,limit);
            if(brightness>184.f)desired=-.39f*ease((brightness-184.f)/54.f);
            if(!initialized||abs(desired-goal)>.046f||desired==0)goal=desired;
            initialized=true;
        }
    }
    if(stationary)ev=goal;
    else ev+=(goal-ev)*(1.f-expf(-dt*(goal>ev?2.15f:4.9f)));
}
void EyeMeter::queue(Display& d){
    if(!enabled)return;
    int i=seq++;
    if(i>=4&&i%4)return;
    auto& q=ring[(i<4?i:i/4)%4];
    if(q.pending)return;
    auto c=d.cx.Get();
    scalarTarget(c,target);c->PSSetShader(d.measurePS.Get(),nullptr,0);c->Draw(3,0);
    c->OMSetRenderTargets(0,nullptr,nullptr);
    c->CopyResource(q.readback.Get(),target.texture.Get());
    q.pending=true;q.serial=i;
}
}
