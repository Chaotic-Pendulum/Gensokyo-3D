#include "common.hlsli"
#include "film.hlsli"
Texture2D<float> depthTex:register(t5);
Texture2D<float4> currentFrame:register(t10);
Texture2D<float4> pastFrame:register(t11);
Texture2D<float4> overlayTex:register(t14);
Texture2D<float4> bloomTex:register(t15);
SamplerState smoothEdge:register(s1);
SamplerState nearEdge:register(s3);
struct Quad {float4 p:SV_Position;float2 uv:TEXCOORD0;};
float intensity(float3 c){return dot(c,float3(.2126,.7152,.0722));}
float3 compressed(float3 v){return v/(1.+intensity(v));}
float3 expand(float3 v){return v/max(.004,1.-intensity(v));}
float3 rgb2yc(float3 a){return float3(dot(a,float3(.25,.50,.25)),a.r-a.b,a.g-.5*(a.r+a.b));}
float3 yc2rgb(float3 a){return a.xxx+float3(.5*a.y-.5*a.z,.5*a.z,-.5*(a.y+a.z));}
float4 historyBicubic(float2 uv) {
    float2 px=gsEtc[3].xy;
    float2 p=uv / px-.5;
    float2 t=frac(p),s=1.-t;
    float2 b=(floor(p)+.5)*px;
    float2 a=-.5*t*s*s;
    float2 d=-.5*s*t*t;
    float2 c=t*t*(2.-1.5*t)+.5*t;
    float2 m=1.-a-d;
    float2 f=c/m;
    float2 center=b+f*px;
    float4 v = pastFrame.SampleLevel(smoothEdge,center,0)*m.x*m.y;
    v+=pastFrame.SampleLevel(smoothEdge,float2(b.x-px.x,center.y),0)*a.x*m.y;
    v+=pastFrame.SampleLevel(smoothEdge,float2(b.x+2.*px.x,center.y),0)*d.x*m.y;
    v+=pastFrame.SampleLevel(smoothEdge,float2(center.x,b.y-px.y),0)*a.y*m.x;
    v+=pastFrame.SampleLevel(smoothEdge,float2(center.x,b.y+2.*px.y),0)*d.y*m.x;
    return max(0,v/max(.7,m.x*m.y+m.x*(a.y+d.y)+m.y*(a.x+d.x)));
}
float4 TemporalPS(Quad i):SV_Target{
    float2 uv=i.uv;
    float2 texel=gsDim.zw;
    float2 at=uv+gsEtc[2].xy;
    float d=depthTex.SampleLevel(nearEdge,at,0);
    float4 p=mul(gsInvVP,float4(at*float2(2.,-2.)+float2(-1.,1.),d,1.));
    float3 pos=p.xyz/max(p.w,1.e-9);
    float dc=dot(pos,gsForward.xyz);
    float4 back=mul(gsPrevVP,float4(pos,1.));
    float2 prior=back.xy/max(.0001,back.w)*float2(.5,-.5)+.5;
    float3 current=currentFrame.SampleLevel(smoothEdge,gsEtc[3].z>.999?uv:at,0).rgb;
    if(!gsEtc[2].z || any(prior<0.)||any(prior>1.)||back.w<.01)
        return float4(current,clamp(dc,0.,60000.));
    float4 hist=historyBicubic(prior);
    hist.a=pastFrame.SampleLevel(nearEdge,prior,0).a;
    float3 currentY=rgb2yc(compressed(current));
    float3 lo=currentY,hi=currentY,mean=0.,squares=0.;
    float2 p0=(floor(at*gsDim.xy)+.5)*texel;
    [unroll]for(int a=-1;a<=1;a++)[unroll]for(int b=-1;b<=1;b++){
        float3 color=currentFrame.SampleLevel(nearEdge,p0+float2(a,b)*texel,0).rgb;
        float3 y=rgb2yc(compressed(color));
        lo=min(lo,y);hi=max(hi,y);mean+=y;squares+=y*y;
    }
    mean*=1./9.;
    float3 sigma=sqrt(abs(squares*(1./9.)-mean*mean));
    float2 vel=(prior-uv)*gsDim.xy;
    float speed=length(vel);
    float width=lerp(1.70,1.04,saturate(speed*.125));
    lo=max(lo,mean-sigma*width)-.002;
    hi=min(hi,mean+sigma*width)+.002;
    lo=min(lo,currentY);hi=max(hi,currentY);
    float3 oldY=rgb2yc(compressed(hist.rgb));
    float3 box=(lo+hi)*.5,limit=max((hi-lo)*.5,.0001);
    float3 delta=oldY-box;
    float3 outside=abs(delta)/limit;
    oldY=box+delta/max(1.,max(outside.x,max(outside.y,outside.z)));
    float zreject=smoothstep(.016,.15,abs(hist.a-back.w)/max(.5,back.w));
    float weight=lerp(.931,.794,saturate(speed*.11));
    weight*=1.-.91*zreject;
    weight*=1.-.34*saturate(abs(oldY.x-currentY.x)*5.);
    float3 resolved=expand(max(yc2rgb(lerp(currentY,oldY,weight)),0.));
    return float4(min(100.,resolved),clamp(dc,0.,60000.));
}
float4 BloomPS(Quad i):SV_Target {
    float2 uv=i.uv;
    float3 c=0.;float2 step=gsEtc[3].xy*2.;
    [unroll]for(int j=0;j<4;++j){
        float2 t=float2(j&1,j>>1)*2.-1.;
        float3 v=currentFrame.SampleLevel(smoothEdge,uv+step*t,0).rgb;
        float y=intensity(v);
        c+=min(v,10.)*saturate((y-.78)/(y+.25));
    }
    return float4(c*.25,1.);
}
float3 film(float3 c){
    // Smooth shoulder with a slightly lifted toe; the luma blend preserves chroma.
    c=max(0,c);
    float3 q=(c*(2.08*c+.168))/(c*(2.03*c+.79)+.205);
    float y=intensity(c);
    float neutral=(y*(2.08*y+.168))/(y*(2.03*y+.79)+.205);
    q=lerp(q,c*(neutral/max(y,.0001)),.19);
    q=lerp(intensity(q).xxx,q,1.035);
    return pow(saturate(q),.454545);
}
float4 MeasurePS(Quad i):SV_Target{
    float4 scene=currentFrame.SampleLevel(smoothEdge,i.uv,0);
    float3 value=scene.rgb*gsSunColor.w*exp2(lens.x-observer.x);
    float3 graded=gsQuality.x>2.5?displayAgX(value,smoothEdge):film(value);
    return float4(intensity(graded),saturate(1.-scene.w/14.),0.,1.);
}
float4 FinalPS(Quad i):SV_Target{
    float2 uv=i.uv;
    float4 ui=overlayTex.SampleLevel(smoothEdge,uv,0);
    float2 p=gsEtc[3].xy;
    float3 v=currentFrame.SampleLevel(smoothEdge,uv,0).rgb;
    float3 bloom=0.;
    float3 mean=0.;
    [unroll]for(int k=0;k<4;++k){
        float2 q=float2(k&1,k>>1)*2.-1.;
        bloom+=bloomTex.SampleLevel(smoothEdge,uv+q*p*4.,0).rgb;
        bloom+=bloomTex.SampleLevel(smoothEdge,uv+q.yx*p*float2(10.,8.),0).rgb*.44;
        mean+=currentFrame.SampleLevel(smoothEdge,uv+q*p,0).rgb;
    }
    mean*=.25;
    // A restrained optical toe at native resolution keeps subpixel rails and
    // leaf edges from becoming white pinpoints without flattening normal detail.
    if(gsQuality.x>2.5){
        float mixamount=smoothstep(.73,1.,gsEtc[3].z);
        float useLens=lerp(.09,.17,saturate(lens.w/35.));
        v=lerp(v,min(mean,v*1.65+.045),mixamount*useLens);
    }else v+=clamp(v-mean,-v*.34,v*.27)*gsEtc[2].w;
    float2 b=uv-.5;
    float vignette=1.-.43*dot(b,b);
    float3 hdr=(v+bloom*(gsQuality.x>2.5?.014:.0092))*vignette*gsSunColor.w*exp2(lens.x);
    float3 rgb=film(hdr);
    if(gsQuality.x>2.5)rgb=lerp(rgb,displayAgX(hdr,smoothEdge),saturate(lens.z));
    if(lens.z>7.5)return float4(currentFrame.SampleLevel(smoothEdge,uv,0).rgb,1.);
    float noise=frac(52.982*frac(dot(floor(i.p.xy),float2(.06711,.005837))))-.5;
    rgb+=noise/255.;
    return float4(saturate(rgb*(1.-ui.a)+ui.rgb),1.);
}
