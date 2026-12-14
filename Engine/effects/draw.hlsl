#include "common.hlsli"
#include "surface.hlsli"
#include "film.hlsli"
#include "water.hlsli"
#include "air.hlsli"
#include "cataract.hlsli"
#include "shrine.hlsli"
struct SurfaceDesc {GMaterial p;float4 tex;float4 average;};
StructuredBuffer<SurfaceDesc> gsMats : register(t0);
Texture2DArray<float4> colorMaps:register(t1);
Texture2DArray<float4> detailMaps:register(t2);
Texture2D<float4> gSource:register(t3);
Texture2D<float4> normalTexture:register(t4);
Texture2D<float> depthTexture:register(t5);
Texture2D<float> sun0:register(t6);
Texture2D<float> sun1:register(t7);
Texture2D<float> sun2:register(t8);
Texture2D<float> sun3:register(t9);
Texture2D<float4> radiance:register(t10);
Texture2D<float4> history:register(t11);
Texture2D<float4> emissionTexture:register(t12);
Texture2D<float2> aoTexture:register(t13);
Texture3D<float4> openness:register(t17);
cbuffer SkyCell:register(b2){float4 volumeMin;float4 volumeInv;float4 voxel;};
Texture2D<float4> overlay:register(t14);
Texture2D<float4> bloomTexture:register(t15);
Texture2D<float4> linkedWorld:register(t16);
Texture2DArray<float4> gsCanopy:register(t19);
Texture2DArray<float2> twigCoverage:register(t29);
Texture2D<float2> roadField:register(t30);
SamplerState wrapAniso:register(s0);
SamplerState linearEdge:register(s1);
SamplerComparisonState shadowEdge:register(s2);
SamplerState nearestEdge:register(s3);
struct LightData {float4 posRadius;float4 colorEnergy;float4 dirLimit;};
cbuffer Lighting:register(b1){LightData lamps[192];uint4 tiles[32*18];};
#include "transport.hlsli"
#include "fields.hlsli"
#include "landscape.hlsli"
#include "realms.hlsli"
static const float invPi=.318309886;
float3 offsetAt(float2 uv,float d){
    float4 p=mul(gsInvVP,float4(uv.x*2-1,1-uv.y*2,d,1));
    return p.xyz/max(1.e-8,p.w);
}
float eyeZ(float d){return gsForward.w/max(d+gsForward.w/gsQuality.y,1.e-8);}
float2 project(float4 h){return h.xy/ max(1.e-7,h.w)*float2(.5,-.5)+.5;}
float lum(float3 c){return dot(c,float3(.2126,.7152,.0722));}
float pow5(float x){float y=x*x;return y*y*x;}
float3 cleanUnit(float3 v){return v*rsqrt(max(1.e-12,dot(v,v)));}
struct Quad {float4 xy:SV_Position;float2 uv:TEXCOORD0;};
Quad FullVS(uint i:SV_VertexID){
    Quad o;o.uv=float2((i<<1)&2,i&2);o.xy=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);return o;
}
struct InstanceRows{float4 r0;float4 r1;float4 r2;};
StructuredBuffer<InstanceRows> gsTransforms:register(t18);
struct VertexIn{
    float3 p:POSITION;uint normal:NORMAL;float2 uv:TEXCOORD0;uint material:TEXCOORD1;
    uint instance:INSTANCE0;
};
struct VertexOut{
    float4 clipPos:SV_Position;
    float3 position:TEXCOORD0;
    float3 n:TEXCOORD1;
    float2 uv:TEXCOORD2;
    nointerpolation uint m:TEXCOORD3;
    float3 local:TEXCOORD4;
    nointerpolation float seed:TEXCOORD5;
    float portalPlane:SV_ClipDistance0;
    float bank:TEXCOORD6;
};
float3 rowpos(VertexIn v){
    InstanceRows m=gsTransforms[v.instance];
    return float3(dot(m.r0.xyz,v.p),dot(m.r1.xyz,v.p),dot(m.r2.xyz,v.p))+
           float3(m.r0.w,m.r1.w,m.r2.w);
}
VertexOut LandVS(VertexIn v){
    VertexOut o;
    float3 p=rowpos(v);
    // Physical metre displacement is confined to foliage. The bend field is
    // continuous across connected vertices and shared between adjacent cells.
    [branch]if(gsGust.x>.001 && distance(p,gsEyeTime.xyz)<115. && gsQuality.w!=32.){
        int family=(int)gsMats[v.material&65535u].p.misc.x;
        uint tag=v.material&65535;
        bool fixedObject=(abs(gsQuality.w-1.)<.2)&&((tag>=29&&tag<=31)||(tag>=36&&tag<=38));
        if(!fixedObject&&(family==8||family==9)){
            float k=dot(p,float3(.21,.26,.12))+gsEyeTime.w*1.55;
            float bend=(.012+.038*gsGust.x)*saturate(v.p.z*.50+.2);
            p.xy+=float2(sin(k)+.49*sin(2.3*k),cos(.83*k))*(bend*(1.-smoothstep(78.,115.,distance(p,gsEyeTime.xyz))));
        }
    }
    float3 n=float3(v.normal&1023,(v.normal>>10)&1023,(v.normal>>20)&1023)*(2./1023)-1;
    InstanceRows m=gsTransforms[v.instance];
    float3x3 world=float3x3(m.r0.xyz,m.r1.xyz,m.r2.xyz);
    float3 scale2=m.r0.xyz*m.r0.xyz+m.r1.xyz*m.r1.xyz+m.r2.xyz*m.r2.xyz;
    o.n=cleanUnit(mul(world,n/max(scale2,.0000001)));
    o.position=p;o.local=v.p;o.clipPos=mul(gsVP,float4(p-gsEyeTime.xyz,1));
    o.uv=v.uv;o.m=v.material;
    o.bank=float(v.material>>24)*(1./255.);
    o.portalPlane=gsEtc[5].w<-.5?dot(p-gsEtc[4].xyz,gsEtc[5].xyz)+.047:1.;
    o.seed=frac(dot(float3(m.r0.w,m.r1.w,m.r2.w),float3(.337,.219,.0843))+float(v.material&65535u)*.61803);
    return o;
}
struct ShadowOut{
    float4 v:SV_Position;
    float2 uv:TEXCOORD0;
    nointerpolation uint m:TEXCOORD1;
};
ShadowOut ShadowVS(VertexIn v){
    ShadowOut o;o.uv=v.uv;o.m=v.material;
    o.v=mul(gsLightVP[(uint)gsEtc[0].x],float4(rowpos(v),1));return o;
}
void MaskPS(ShadowOut v){
    [branch] if(v.m&0x40000u){clip(gsCanopy.Sample(wrapAniso,float3(v.uv,v.m>>19)).a-.35);return;}
    if(((v.m>>19)&31u)==30u){clip(twigCoverage.Sample(wrapAniso,float3(v.uv,v.m>>24)).x-.297);return;}
    float idx=gsMats[v.m&65535u].tex.x;
    if(idx>=0)clip(colorMaps.Sample(wrapAniso,float3(v.uv,idx)).a-.425);
}
float4 mapColor(Texture2DArray<float4> tex,float2 uv,float3 world,float3 n,float4 info,uint id){
    if(info.w<.5 && (id&65536u))
        return tex.Sample(wrapAniso,float3(uv,info.x));
    float3 p=world*info.z;
    float3 w=abs(n);w=w*w;w=w*w;w/=max(dot(w,1.),.001);
    float4 x=tex.Sample(wrapAniso,float3(p.yz,info.x));
    float4 y=tex.Sample(wrapAniso,float3(p.xz,info.x));
    float4 z=tex.Sample(wrapAniso,float3(p.xy,info.x));
    return x*w.x+y*w.y+z*w.z;
}
void CoveragePS(VertexOut v){
    if(v.m&0x40000u){
        clip(gsCanopy.Sample(wrapAniso,float3(v.uv,v.m>>19)).a-.328);
    }else if(((v.m>>19)&31u)==30u){
        clip(twigCoverage.Sample(wrapAniso,float3(v.uv,v.m>>24)).x-.297);
    }else{
        SurfaceDesc mat=gsMats[v.m&65535u];
        float3 n=cleanUnit(v.n);
        if(dot(n,n)<.25)n=cleanUnit(cross(ddy(v.position),ddx(v.position)));
        if(mat.tex.x>=0 && mat.tex.y>.5)
            clip(mapColor(colorMaps,v.uv,v.position,n,mat.tex,v.m).a-.425);
    }
}
struct OutputG {float4 diff:SV_Target0;float4 norm:SV_Target1;float4 extra:SV_Target2;};
OutputG LandPS(VertexOut v,bool front:SV_IsFrontFace){
    uint mid=v.m&65535u;SurfaceDesc mat=gsMats[mid];GMaterial m=mat.p;
    float3 n=cleanUnit(v.n);
    float3 p=v.position;
    float3 V=gsEyeTime.xyz-p;
    float d=length(V);
    float3 face=cleanUnit(cross(ddy(p),ddx(p)));
    if(dot(n,n)<.25)n=face;
    n*=dot(n,V)<0?-1:1;
    [branch]if(v.m&0x40000u){
        // At distance use six colour-and-coverage sections captured from the
        // local prototype. A bent canopy normal retains a full 3-D light response.
        float4 q=gsCanopy.Sample(wrapAniso,float3(v.uv,v.m>>19));
        clip(q.a-.328);
        float3 N=cleanUnit(n+float3(0,0,.44));
        OutputG leaf;
        float density=zoneTag.x==4&&gsQuality.x>2.5?.74:zoneTag.x==0?.63:1.;
        leaf.diff=float4(q.rgb*(.94+.095*v.seed)*density,.79);
        leaf.norm=float4(N*.5+.5,0);
        leaf.extra=float4(0,0,0,8.81);
        return leaf;
    }
    float3 rgb=1.;float3 bump=0;
    uint control=(v.m>>19)&31u;
    float2 uv=control?float2(0,0):v.uv;
    if(control==30u){
        float2 leaf=twigCoverage.Sample(wrapAniso,float3(v.uv,v.m>>24));
        clip(leaf.x-.297);
        rgb=float3(1.21,1.13,1.06)*(.24+1.18*leaf.y);
    }
    [branch] if(mat.tex.x>=0){
        // For authored cutouts preserve the original UVs and coverage. For box
        // maps preserve metre scale and blend all three axes with surface orientation.
        float4 c=mapColor(colorMaps,uv,p,n,mat.tex,v.m);
        if(mat.tex.y>.5)clip(c.a-.425);
        float3 ratio=clamp(c.rgb/max(mat.average.rgb,.009),.16,3.4);
        float amount=(mat.tex.y>.5?.87:mat.tex.w>.5?.43:.56);
        if(m.misc.w< -35.0)amount=.235;
        rgb=lerp(1.,ratio,amount);
        if(mat.tex.y>.5)rgb=lerp(rgb,c.rgb/max(m.base.rgb,.012),.36);
        [branch] if(d<124.){
            float4 q=mapColor(detailMaps,uv,p,n,mat.tex,v.m);
            float2 delta=q.rg*2-1;
            float3 t=cleanUnit(cross(abs(n.z)>.955?float3(0,1,0):float3(0,0,1),n));
            bump=(delta.x*t+delta.y*cross(n,t))*(.31*saturate((124.-d)*.012));
            m.tint.w=lerp(m.tint.w,q.a,.55*mat.average.w);
        }
    }
    GShade s=gsSurface(m,p,v.local,n,uv,v.seed,d);
    float3 color=max(.0001,s.color*rgb);
    float3 normal=cleanUnit(s.normal+bump);
    if(m.misc.w< -35.){
        color=lerp(color,lerp(m.base.rgb,m.tint.rgb,.24),.18);
        normal=cleanUnit(lerp(n,normal,.63));
    }
    else if(m.misc.w< -17.){
        float3 pl=normalize(n);
        float coarse=sfField(pl*3.79).w;
        float side=sfField(pl*11.9).w;
        float continent=smoothstep(-.13,.17,coarse+side*.38);
        float cloud=smoothstep(.12,.62,sfField(pl*8.+float3(0.,0.,side)).w+sfField(pl*24.).w*.41);
        float3 globe=lerp(float3(.061,.193,.388),float3(.39,.405,.281),continent);
        m.emission.rgb=lerp(globe,float3(.927,.961,1.),cloud)*(.84+.54*max(dot(pl,gsSun.xyz),0.));
        color=0;m.misc.x=18.;
    }
    else if(m.misc.w< -3.5){
        // Local relief is the actual volcanic massif; evaluate its different
        // bare rock, wet moss, tree line and late snow surfaces at their true elevation.
        float4 broad=sfField(p*float3(.0058,.0057,.0034));
        float4 split=sfField(p*float3(.032,.031,.065)+broad.w*.42);
        float4 scree=sfField(p*float3(.178,.19,.342)+split.w*.86);
        float height=p.z+92.*broad.w+28.*split.w;
        float ledge=saturate(.65*n.z+.19+broad.w*.18+split.w*.11);
        float growth=(1.-smoothstep(1120.,1720.,height))*smoothstep(.17,.73,ledge);
        float snow=smoothstep(1590.,2180.,height)*smoothstep(.19,.75,ledge+scree.w*.12);
        float3 stone=lerp(float3(.074,.079,.083),float3(.242,.202,.174),
            saturate(.42+broad.w*.31+split.w*.25-.22*abs(scree.w)));
        float3 woods=lerp(float3(.047,.085,.053),float3(.138,.144,.055),saturate(.43+broad.w*.54+split.w*.34));
        color=lerp(lerp(stone,woods,growth),float3(.64,.74,.84),snow);
        color*=clamp(.91+.26*split.w+.19*scree.w,.65,1.41)*lerp(1.,rgb,.47);
        float3 perturb=scree.xyz*.018+split.xyz*.025;
        normal=normalize(normal+perturb-n*dot(n,perturb));
    }
    [branch]if(control>0||zoneTag.x==3||zoneTag.x==6||zoneTag.x==9||zoneTag.x==10||zoneTag.x==7){
        artistFields(zoneTag.x,mid,control,float3(v.uv,v.bank),p,n,d,m,s,color,normal);
    }
    [branch]if((zoneTag.x==0u&&abs(m.misc.x-10.)<.25)||
          (d>289.&&outdoors()&&(control>0&&control<=5||abs(m.misc.x-10.)<.25))){
        color=uplands(p,n,d,color,zoneTag.x,normal,s.roughness,s.ao);
    }else if(zoneTag.x==0u&&abs(m.misc.x-8.)<.2){
        color*=float3(.53,.57,.55);
    }
    [branch]if(gsQuality.x>2.5&&zoneTag.x==1){
        s.color=color;s.normal=normal;
        float3 radianceAdd=m.emission.rgb;
        s=jinjaFinish(s,m,p,v.local,n,uv,v.seed,d,mid,radianceAdd);
        color=s.color;normal=s.normal;m.emission.rgb=radianceAdd;
        if(mid>=66&&mid<=71)m.misc.x=8.;
        if((mid>=29&&mid<=31)||(mid>=36&&mid<=38))m.misc.x=float(mid<=31?6:3);
        if(mid==305){m.misc.x=20.;color=lerp(color,float3(.65,.345,.153),.46);}
    }
    [branch]if(zoneTag.x==4){
        float3 mistEmission;
        if(gsQuality.x>2.5){
            if(int(m.misc.x)==8||int(m.misc.x)==9||(mid>=2&&mid<=22))color*=float3(.62,.65,.73);
            if(mid==1)color*=float3(.49,.55,.64);
        }
        bool pyroclast=mid==1u||mid==34u||mid==37u||(mid>=153u&&mid<=158u)||(mid>=227u&&mid<=229u);
        if(pyroclast&&gsQuality.x>2.5){
            float mainCliff=1.-smoothstep(165.,421.,length((p-float3(-1490.,5368.,791.))*float3(1.,1.12,.59)));
            float3 geomNormal=normal;float r=s.roughness;
            float3 stone=escarpment(p,n,d,mid,geomNormal,r);
            float amount=mid==1u?lerp(.95,.17,mainCliff):lerp(.93,.092,mainCliff);
            normal=normalize(lerp(normal,geomNormal,amount));
            s.roughness=lerp(s.roughness,r,amount);
            color=lerp(color,stone,amount);
        }
        color=cfSurface(color,p,normal,int(mid),mistEmission);
        m.emission.rgb+=mistEmission;
    }
    // The two trail masters overlap at different mesh densities. Both sides
    // evaluate the same pebbles, track edges and soil at the measured seam.
    [branch]if(any(weather.rgb)&&(zoneTag.x==4u&&(mid==83u||mid==84u||mid==1u)||zoneTag.x==14u&&mid==1u)&&
        p.x>=-2020.&&p.x< -1508.&&p.y>=2800.&&p.y<3568.){
        float2 q=roadField.SampleLevel(linearEdge,(p.xy-float2(-2020.,2800.))/float2(512.,768.),0.);
        float width=1.71+.13*sin(q.y*.072)+.14*sfField(p*.83).w;
        float path=1.-smoothstep(width-.38,width+.26,abs(q.x));
        float region=smoothstep(-61.,-13.,q.y)*(1.-smoothstep(667.,710.,q.y));
        float extent=(1.-smoothstep(3.32,8.45,abs(q.x)))*region;
        if(mid==1u&&zoneTag.x==4u)extent*=smoothstep(.25,.91,abs(n.z));
        float3 surfaceNormal=normal;float rough=s.roughness;
        float3 unified=forestBed(p,n,float3(path,0.,0.),2u,d,surfaceNormal,rough);
        float tracks=smoothstep(.55,.91,1.-abs(abs(q.x)-.74));
        unified*=1.-.13*tracks*path;
        color=lerp(color,unified,extent);normal=normalize(lerp(normal,surfaceNormal,extent));
        s.roughness=lerp(s.roughness,rough,extent);
        if(extent>.55)m.misc.x=10.;
    }
    if(zoneTag.x==3u&&(mid==22u||mid==20u)&&abs(p.x+1250.)<9.5&&abs(p.y-1410.)<79.){
        float shoulder=abs(p.x+1250.)+.14*sfField(p*.84).w;
        float path=1.-smoothstep(1.24,1.94,shoulder);
        float a=(1.-smoothstep(4.35,9.5,shoulder))*(1.-smoothstep(15.,66.,abs(p.y-1410.)));
        float3 edgeN=normal;float rough=s.roughness;
        float3 road=forestBed(p,n,float3(path,0.,0.),2u,d,edgeN,rough);
        color=lerp(color,road,a);normal=normalize(lerp(normal,edgeN,a));
        s.roughness=lerp(s.roughness,rough,a);
    }
    if(zoneTag.x==48u){
        if(m.misc.x==8.||m.misc.x==9.)color*=float3(.78,.82,.84)*(.79+.47*v.seed);
        if(m.misc.x==3.){
            color*=float3(.56,.62,.64);
            s.roughness=max(.46,s.roughness);
        }
        if(m.misc.x==7.)color*=.66;
    }
    [branch]if((zoneTag.x==48u||zoneTag.x==0u||zoneTag.x==4u)&&abs(m.misc.x-7.)<.1){
        color=livingBark(p,v.local,n,color,d,normal);
    }
    if(zoneTag.x==48u&&((mid>=39u&&mid<=42u)||(mid>=44u&&mid<=47u))){
        float top=saturate(v.uv.y);
        color*=lerp(float3(.294,.347,.205),float3(1.089,1.111,.93),smoothstep(.02,.89,top));
        float midrib=1.-smoothstep(.012,.12,abs(v.uv.x-.5));
        s.roughness=lerp(.63,.49,midrib*.62);
        s.ao*=.48+.52*smoothstep(.02,.61,top);
    }
    if(zoneTag.x==26u||zoneTag.x==27u||zoneTag.x==34u||zoneTag.x==37u)
        color=celestialMaterial(zoneTag.x,mid,p,V,n,color,v.uv,d,m,s,normal);
    OutputG g;
    g.diff=float4(sqrt(saturate(color)),s.roughness);
    g.norm=float4(normal*.5+.5,s.metallic);
    g.extra=float4(min(20.,m.emission.rgb),round(m.misc.x)+.875*saturate(s.ao));
    // Mark the authored tunnel shell independently of the camera's side
    // of an entrance, so the exterior sun cannot flood the entire tunnel.
    if(zoneTag.x==16u)g.extra.a+=64.;
    if(lens.z>7.5)g.extra.rgb=float3(float(mid%256)/255.,float(mid/256)/255.,float(zoneTag.x)/255.);
    return g;
}
[earlydepthstencil]
OutputG CoveredPS(VertexOut v,bool front:SV_IsFrontFace){
    return LandPS(v,front);
}
float sampleShadow(int k,float2 uv,float depth){
    if(k==0)return sun0.SampleCmpLevelZero(shadowEdge,uv,depth);
    if(k==1)return sun1.SampleCmpLevelZero(shadowEdge,uv,depth);
    if(k==2)return sun2.SampleCmpLevelZero(shadowEdge,uv,depth);
    return sun3.SampleCmpLevelZero(shadowEdge,uv,depth);
}
float dynamicVisibility(float3 pos,float3 normal){
    if(gsSun.w<.015)return 1.;
    float incidence=abs(dot(normal,gsSun.xyz));
    [loop]for(int i=0;i<4;i++){
        float texel=gsEtc[1][i];
        if(texel<=0)continue;
        float3 offset=normal*(texel*(.64+1.13*(1.-incidence)))+gsSun.xyz*texel*.80;
        float3 p=mul(gsLightVP[i],float4(pos+offset,1)).xyz;
        if(any(abs(p.xy)>.985)||p.z>=1.||p.z<0.)continue;
        float2 uv=p.xy*float2(.5,-.5)+float2(.5,.5);
        float z=p.z-.000011;
        float dt=gsEtc[0].y;
        if(i>1 || gsQuality.x<.5)return sampleShadow(i,uv,z);
        float u=sampleShadow(i,uv,z)*2.;
        u+=sampleShadow(i,uv+float2(.96,.41)*dt,z);
        u+=sampleShadow(i,uv+float2(-.41,.96)*dt,z);
        u+=sampleShadow(i,uv+float2(-.96,-.41)*dt,z);
        u+=sampleShadow(i,uv+float2(.41,-.96)*dt,z);
        return u/6.;
    }
    return 1.;
}
float visibility(float3 pos,float3 normal){
    float covered=0.;
    [branch]if(gsQuality.x>2.5&&rayEnable.x>0.){
        float visibility=directional(pos,normal,covered);
        covered*=observer.w;
        if(covered>.998)return visibility;
        return lerp(dynamicVisibility(pos,normal),visibility,covered);
    }
    return dynamicVisibility(pos,normal);
}
// The first three moments of the visible sky were recorded against 48
// full-geometry projections. Bias along the geometric normal by one local cell.
float4 skyProbe(float3 world,float3 n){
    if(volumeMin.w<=0)return float4(1.,0.,0.,.5);
    float3 coord=(world-volumeMin.xyz+n*voxel.xyz*.72)*volumeInv.xyz;
    float3 edge=min(coord,1.-coord);
    float weight=saturate(min(edge.x,min(edge.y,edge.z))*13.);
    float4 value=openness.SampleLevel(linearEdge,coord,0.)*volumeMin.w;
    value.yz=value.yz*2.-value.xx;
    return lerp(float4(1.,0.,0.,.5),value,weight);
}
float airShaft(float3 offset,float d,float2 jitter){
    // One low-frequency sun visibility integral per half-resolution pixel.
    if(gsSun.w<.25||gsQuality.x<.5||gsEtc[1].y<=0.||d<2.7)return 0;
    float range=min(83.,length(offset));
    float3 delta=normalize(offset)*range;
    float4 u=mul(gsLightVP[1],float4(gsEyeTime.xyz,1));
    float4 v=mul(gsLightVP[1],float4(delta,0));
    float light=0.;
    float r=frac(dot(floor(jitter),float2(.754877666,.56984029))+gsEtc[3].w*.618034);
    [unroll]for(int j=0;j<12;++j){
        float3 q=u.xyz+v.xyz*((j+.14+r*.72)/12.);
        if(max(abs(q.x),abs(q.y))<.993)
            light+=sun1.SampleCmpLevelZero(shadowEdge,q.xy*float2(.5,-.5)+.5,q.z-.000026);
    }
    return light*(1./12.)*saturate(range/31.);
}
float2 aoPS(Quad i):SV_Target{
    float2 uv=i.uv;
    float z=depthTexture.SampleLevel(nearestEdge,uv,0);
    float d=eyeZ(z);
    if(z<.0000001||d>400)return float2(1.,0.);
    float3 pos=offsetAt(uv,z);
    float3 n=normalTexture.SampleLevel(nearestEdge,uv,0).xyz*2-1;
    float occlusion=0;
    float2 ray=float2(.8062,.5917);
    float radius=clamp(.84/d,.003,.104);
    float2 aspect=float2(gsDim.y*gsDim.z,1.);
    [unroll]for(int j=0;j<12;j++){
        ray=mul(float2x2(-.73737,-.67549,.67549,-.73737),ray);
        float u=(j+1.)/12.;
        float2 at=uv+ray*aspect*(u*u*radius+gsDim.w*1.5);
        float test=depthTexture.SampleLevel(nearestEdge,at,0);
        float3 v=offsetAt(at,test)-pos;
        float v2=dot(v,v);
        float a=max(0,dot(n,v)*rsqrt(max(1.e-6,v2))-.13);
        occlusion+=a*saturate(1.-v2*.47);
    }
    return float2(clamp(1.-occlusion*.267,.182,1.),airShaft(pos,d,i.xy.xy));
}
float3 sunBrdf(float3 N,float3 V,float3 color,float metal,float rough,float3 L,float3 F){
    float3 H=cleanUnit(V+L);
    float a2=max(.0022,rough*rough*rough*rough);
    float NoV=saturate(dot(N,V));
    float NoL=saturate(dot(N,L));
    float NoH=saturate(dot(N,H));
    float d0=NoH*NoH*(a2-1)+1;
    float D=a2*invPi/(d0*d0+1.e-5);
    float k=(rough+1.)*(rough+1.)*.125;
    float G=1./max(.05,4.*(NoV*(1.-k)+k)*(NoL*(1.-k)+k));
    float3 fres=F+(1.-F)*pow5(1.-saturate(dot(V,H)));
    return (color*(1.-metal)*invPi+min(4.5,D*G)*fres)*NoL;
}
float3 localLighting(float2 uv,float3 p,float3 n,float3 view,float3 color,float metallic,float roughness,float3 F){
    uint2 cell=min(uint2(31,17),(uint2)(uv*float2(32,18)));
    uint4 refs=tiles[cell.y*32+cell.x];
    float3 sum=0.;
    [loop]for(int k=0;k<16;k++){
        uint index=(refs[k/4]>>((k%4)*8))&255u;
        if(!index)break;
        LightData lamp=lamps[index-1];
        float3 L=lamp.posRadius.xyz-p;
        float l2=dot(L,L);
        float fade=saturate(1.-l2/(lamp.posRadius.w*lamp.posRadius.w));
        if(fade<=0)continue;
        L=L*rsqrt(max(l2,.00001));
        if(lamp.dirLimit.w>=-.1){
            float cone=dot(-L,lamp.dirLimit.xyz);
            fade*=smoothstep(lamp.dirLimit.w-.05,lamp.dirLimit.w+.16,cone);
        }
        float3 e=lamp.colorEnergy.rgb*(fade*fade/max(.03,l2+lamp.colorEnergy.w*lamp.colorEnergy.w*.31));
        float3 h=cleanUnit(L+view);
        float spec=pow(saturate(dot(n,h)),lerp(92.,4.,roughness))*(1.-roughness);
        sum+=e*((.12+.88*saturate(dot(L,n)))*color*invPi+spec*F);
    }
    return min(sum,16.);
}
#include "medium.hlsli"
float4 LightPS(Quad i):SV_Target{
    float2 uv=i.uv;int3 xy=int3(i.xy.xy,0);
    float depth=depthTexture.Load(xy);
    float3 offset=offsetAt(uv,depth);
    float3 dir=cleanUnit(offset);
    if(depth==0.){
        // Torifune is in orbit. Its Earth and stars are physical emissive meshes.
        if(abs(gsQuality.w-32.)<.1)return float4(.0025,.006,.017,1.);
        return float4(gsAtmosphere(dir,true)+illuminateAir(uv,155.),1.);
    }
    float3 p=gsEyeTime.xyz+offset;
    float3 V=-dir;
    float4 sr=gSource.Load(xy),g=normalTexture.Load(xy),fx=emissionTexture.Load(xy);
    float3 color=sr.rgb*sr.rgb;
    float rough=max(.062,sr.a);
    float metal=g.w;
    float3 n=cleanUnit(g.xyz*2-1);
    bool inBore=fx.a>=64.;
    int kind=(int)floor(fx.a)-(inBore?64:0);
    bool thin=kind==8||kind==9||kind==6;
    float2 atmosphere=aoTexture.SampleLevel(linearEdge,uv,0);
    float ao=lerp(1.,atmosphere.x,.89)*saturate(frac(fx.a)/.875);
    float4 probe=skyProbe(p,n);
    float direction=saturate(dot(probe.yzw,n)*1.5+.33);
    float access=saturate(.70*probe.x+.36*direction);
    float skyAccess=lerp(.30,1.12,sqrt(access));
    float3 L=gsSun.xyz;
    float shade=visibility(p,n);
    if(gsQuality.w>=13.&&gsQuality.w<=17.)shade=min(shade,dynamicVisibility(p,n));
    float distanceM=length(offset);
    if(outdoors()&&distanceM>135.&&shade>.05&&gsQuality.x>2.5){
        float insideFalls=gsQuality.w==4.?1.-smoothstep(235.,555.,length((p-float3(-1490.,5368.,791.))*float3(1.,1.1,.58))):0.;
        shade*=lerp(1.,distantSun(p,n,distanceM),smoothstep(135.,555.,distanceM)*(1.-insideFalls));
    }
    float3 F=lerp(.039.xxx,color,metal);
    float3 ambient=gsSky.rgb*lerp(.45,1.22,n.z*.5+.5);
    ambient+=float3(.20,.147,.089)*(.65-.55*n.z)*saturate(gsSun.w*.25);
    ambient*=skyAccess;
    float indirectConfidence=0.;
    if(gsQuality.x>2.5)ambient=tracedAmbient(p,n,ambient,indirectConfidence);
    float3 bounce=color*ambient*ao*(1.-metal*.78);
    bounce+=color*gsSunColor.rgb*(.038*gsSun.w*probe.x)*ao*max(0.,-n.z)*(1.-indirectConfidence);
    float3 sun=sunBrdf(n,V,color,metal,rough,L,F);
    float3 sunChromaticity=gsSunColor.rgb;
    float sunStrength=gsSun.w;
    if(gsQuality.x>2.5){
        if(any(weather.rgb)){sunStrength=weather.w;sunChromaticity=weather.rgb;}
        else if(rayEnable.x>0.){sunStrength=raySun.w;sunChromaticity=rayColor.rgb;}
    }
    if(thin){
        float scatter=pow(saturate(dot(L,-V)),4.);
        sun+=color*(.075+.28*scatter)*saturate(.21-dot(n,L));
    }
    sun*=sunStrength*sunChromaticity*shade;
    float3 R=reflect(-V,n);
    float fres=pow5(1.-saturate(dot(n,V)));
    float3 sheen=lerp(F,max(1.-rough,F),fres)*lerp(.22,1.,1.-rough);
    float3 env=lerp(gsSky.rgb*.7,gsAtmosphere(R,false),saturate(R.z*1.5+.12));
    if(gsQuality.x>2.5&&(metal>.32||rough<.54||fres>.4))
        env=probeReflection(p,R,rough,env);
    float3 refl=sheen*env*ao*lerp(1.,skyAccess,.28);
    if(kind==20&&gsQuality.x>2.5){
        refl=sheen*env*.95;
        bounce+=ambient*color*.23;
    }
    float3 local=localLighting(uv,p,n,V,color,metal,rough,F);
    if(hazeMin.w>.5){
        float3 delta=sampleMedium(p+n*hazeInv.w*.81).rgb;
        local+=color*delta*invPi*(1.-.75*metal)*hazeParams.z;
    }
    if(gsQuality.x>2.5&&abs(gsQuality.w-9.)<.1){
        // A lamp inside an adjacent inn has no view of the entire wet road.
        float3 skyWash=float3(.028,.063,.146)*(.21+.79*saturate(n.z));
        if(kind==21){
            refl=sheen*skyWash*(.75+.34*ao);
            bounce+=color*float3(.071,.091,.165)*ao;
        }else{
            refl=min(refl,.065+sheen*.34);
            bounce+=color*skyWash*ao*.72;
        }
        local*=1.19;
    }
    float inShrine=1.-smoothstep(6.,23.,abs(p.x-3618.5));
    inShrine*=1.-smoothstep(10.,19.,abs(p.y-465.));
    inShrine*=1.-smoothstep(3.6,12.,abs(p.z-216.20));
    if(gsQuality.x>2.5 && abs(gsQuality.w-1.)<.1){
        // Broad courtyard reflection off the original shoji, gravel and stone.
        float porch=1.-smoothstep(217.05,221.4,p.z);
        float heightBand=smoothstep(212.8,215.38,p.z);
        float reach=inShrine*porch*(.23+.77*heightBand);
        float3 reflectedSky=float3(.81,.86,1.05)*.32;
        bounce+=color*reflectedSky*reach*ao*(.44+.56*(1.-shade))*(1.-.7*metal);
        local+=min(local*float3(1.98,2.34,2.57),float3(.215,.185,.146))*reach;
        if(thin){
            float scatter=saturate(.2+.9*(1.-abs(dot(n,L))));
            bounce*=1.045;
            bounce+=.048*color*scatter;
        }
        if(kind==20)refl*=float3(1.32,1.05,.75);
    }
    if(gsQuality.x>2.5&&abs(gsQuality.w-4.)<.1&&!thin&&kind==3){
        bounce+=float3(.0078,.0125,.018)*(.32+.68*ao);
    }
    if(gsQuality.x>2.5&&abs(gsQuality.w-32.)<.1)local*=1.27;
    // In very dark interiors the measured adaptation brings up the soft,
    // diffuse response first. A portable light is separately user-controlled.
    float3 darkDiffuse=color*float3(.017,.019,.022)*saturate((observer.z-1.24)*.66)*ao;
    if(observer.y>.5){
        float3 toLamp=gsEyeTime.xyz-p+float3(.18,-.02,-.19);
        float l2=dot(toLamp,toLamp);
        float3 dirLamp=cleanUnit(toLamp);
        float coverage=saturate(dot(n,dirLamp));
        float3 spec=F*pow(saturate(dot(n,cleanUnit(dirLamp+V))),lerp(77.,6.,rough));
        local+=(color*(.17+.83*coverage)+spec)*float3(2.14,1.21,.61)
              *saturate(1.-l2/119.)/(l2+.42);
    }
    float3 lit=bounce+sun+refl+fx.rgb+ao*local+darkDiffuse;
    if(gsQuality.x>2.5 && abs(gsQuality.w-4.)<.1 && thin)lit*=float3(.84,.85,.92);
    // Real light volumes at windows and in the humid woodland. Distant sky
    // contribution is already in the aerial perspective calculation.
    float haze=saturate(gsSky.w*495.);
    float aerosol=.008+.015*haze;
    float forwardScattering=.88+2.3*pow(saturate(dot(L,dir)),4.);
    float3 litAir=gsSunColor.rgb*(gsSun.w*atmosphere.y*forwardScattering*aerosol);
    if(gsQuality.x>2.5){
        lit+=.11*color*ambient*ao;
        litAir*=rayEnable.w;
    }
    if(outdoors()&&distanceM>170.){
        float high=smoothstep(170.,735.,distanceM);
        float areaHeight=smoothstep(56.,360.,gsQuality.z);
        float distant=high*lerp(.50,1.,areaHeight);
        if(gsQuality.w==4.)distant*=smoothstep(850.,1650.,distanceM);
        litAir*=1.-distant*.98;
        lit*=1.-distant*.155;
    }
    if(inBore&&gsSun.w>.001){
        float mouth=min(length(p-float3(-1226.,2968.,89.)),length(p-float3(-2430.,-276.,12.)));
        mouth=min(mouth,length(p-float3(-1170.,3248.,118.)));
        float depthFade=.32+.68*smoothstep(1.2,15.,mouth);
        float settle=saturate(gsSun.w*.95);
        float3 under=color*float3(.081,.094,.115)*(.25+.75*ao)+local*ao+fx.rgb;
        lit=lerp(lit,under,depthFade*settle);
        litAir*=1.-depthFade;
    }
    float3 graded=gsAerial(lit,gsEyeTime.xyz,p,shade)+litAir;
    if(gsQuality.x>2.5&&abs(gsQuality.w-1.)<.1){
        float cooler=smoothstep(43.,116.,length(offset));
        graded=lerp(graded,graded*float3(.71,.921,1.19)+float3(.001,.006,.026),cooler);
    }
    if(abs(gsQuality.w-32.)<.1){
        if(kind==18)graded=fx.rgb*.92;
        else if(length(offset)>235.)graded=lit+.017*float3(.16,.32,.61);
        else{
            float wash=1.-exp2(-length(offset)*.009);
            float3 humidity=float3(.197,.307,.402);
            graded=lerp(lit,humidity,wash)+litAir*float3(.93,1.17,1.37);
        }
    }
    graded+=illuminateAir(uv,length(offset));
    if(kind==22)graded=fx.rgb;
    if(lens.z>1.5){
        int view=(int)round(lens.z)-1;
        graded=view==1?color:view==2?bounce:view==3?sun:view==4?refl:view==5?local:view==6?fx.rgb:fx.rgb;
    }
    return float4(graded,1.);
}
float3 reflection(float3 rel,float3 r,float rough){
    float3 sky=abs(gsQuality.w-32.)<.1?float3(.022,.041,.065):gsAtmosphere(r,false);
    float t=max(.15,length(rel)*.005);
    [loop]for(int j=0;j<15;j++){
        float3 probe=rel+r*t;
        float4 q=mul(gsVP,float4(probe,1.));
        if(q.w<.05)break;
        float2 uv=project(q);
        if(any(uv<=0)||any(uv>=1))break;
        float z=depthTexture.SampleLevel(nearestEdge,uv,0);
        float dz=q.w-eyeZ(z);
        if(dz>0. && dz<.14+t*.35){
            float edge=saturate(14.*min(min(uv.x,uv.y),min(1.-uv.x,1.-uv.y)));
            return lerp(sky,radiance.SampleLevel(linearEdge,uv,0).rgb,edge*(1.-rough*.52));
        }
        t=t*1.46+.08;
    }
    return sky;
}
float4 SheetPS(VertexOut v):SV_Target{
    SurfaceDesc d=gsMats[v.m&65535u];GMaterial mat=d.p;
    float3 n=cleanUnit(v.n);
    float3 pos=v.position;
    float3 delta=pos-gsEyeTime.xyz;
    float3 V=-cleanUnit(delta);
    n*=dot(n,V)<0?-1:1;
    bool wet=round(mat.misc.x)==11;
    uint control=(v.m>>19)&31u;
    if(wet){
        float amplitude=control==9?(.32+1.09*saturate(v.uv.x)):control==10?(.05+1.03*saturate(v.uv.x)):1.;
        float3 wavePoint=pos;
        if(control==18)wavePoint.xy+=v.uv*gsEyeTime.w*.68;
        if(control==23)wavePoint.y+=v.uv.x*gsEyeTime.w*.07;
        float3 waveN=gsWaterNormal(wavePoint,n,length(delta),gsEyeTime.w);
        n=normalize(lerp(n,waveN,amplitude));
    }
    float2 uv=v.clipPos.xy*gsDim.zw;
    float behind=depthTexture.SampleLevel(nearestEdge,uv,0);
    float waterDepth=max(0,eyeZ(behind)-eyeZ(v.clipPos.z));
    float2 offset=(n.xy+float2(n.z,0)*.14)*(.0035*saturate(waterDepth));
    float2 refracted=uv+offset;
    if(depthTexture.SampleLevel(nearestEdge,refracted,0)>v.clipPos.z)refracted=uv;
    float3 under=radiance.SampleLevel(linearEdge,refracted,0).rgb;
    float3 dir=reflect(-V,n);
    float planeMix=wet?waterPlane.y*(1.-smoothstep(.065,.245,abs(pos.z-waterPlane.x)))*smoothstep(.64,.94,n.z):0.;
    float3 refl=reflection(delta,dir,mat.tint.w);
    if(wet&&hazeParams.w>1.5&&length(delta)<140.){
        float4 hit=screenHit(delta,dir,n,mat.tint.w,v.clipPos.xy);
        refl=lerp(refl,hit.rgb,hit.a);
    }
    if(planeMix>.002){
        // The auxiliary camera is reflected at the measured water level.
        // Rotate the ray by the local surface slope. Only the part above
        // the actual waterline enters the planar capture.
        float3 baseDir=float3(-V.xy,V.z);
        float4 a=mul(gsVP,float4(baseDir,0.)),b=mul(gsVP,float4(dir,0.));
        float2 bend=project(b)-project(a);
        bend=lerp(clamp(bend,-.062,.062),float2(0,0),1.-smoothstep(.02,.19,a.w));
        float distortion=(.33+.33*(1.-saturate(V.z)))*(.67+.30*saturate(124./length(delta)));
        float2 target=float2(uv.x,1.-uv.y)+bend*distortion;
        float2 edge=min(target,1.-target);
        float fade=saturate(25.*min(edge.x,edge.y));
        float2 dx=waterPlane.zw*(.34+mat.tint.w*3.1);
        float3 R=lakeView.SampleLevel(linearEdge,target,0.).rgb*.54;
        R+=lakeView.SampleLevel(linearEdge,target+dx,0.).rgb*.115;
        R+=lakeView.SampleLevel(linearEdge,target-dx,0.).rgb*.115;
        R+=lakeView.SampleLevel(linearEdge,target+dx*float2(1.,-1.),0.).rgb*.115;
        R+=lakeView.SampleLevel(linearEdge,target+dx*float2(-1.,1.),0.).rgb*.115;
        refl=lerp(refl,R,fade*planeMix*.972);
    }
    float shadow=visibility(pos,n);
    if(zoneTag.x==26u)under*=float3(.35,.661,.88);
    if(abs(gsQuality.w-32.)<.1&&!wet){
        float top=smoothstep(.25,.84,abs(n.z));
        refl+=float3(.52,.69,.97)*top;
    }
    float3 result;
    if(wet){
        result=gsWater(pos,n,V,mat.base.rgb,refl,under,waterDepth,shadow,mat.tint.w);
        float drop=1.-smoothstep(.38,.85,abs(n.z));
        if(zoneTag.x==4)result=cfWater(result,pos,n,V,mat.base.rgb,mat.tint.w,shadow,int(v.m&65535u));
        else if(drop>.001){
            float3 stream=pos*float3(.71,.71,.085);stream.z+=gsEyeTime.w*1.8;
            float r=sfField(stream).w;
            float crest=sfField(stream*float3(3.95,3.9,2.24)+.36*r).w;
            float threads=smoothstep(-.32,.74,.61*r+.75*crest+.26);
            float3 froth=lerp(float3(.059,.24,.277),float3(.76,.93,.955),threads);
            result=lerp(result,froth*(.33+.34*shadow+.28*gsSky.z),drop*.88);
        }
    }
    else {
        float a=clamp(mat.base.a,.08,.66);
        float fr=.055+.86*pow5(1.-saturate(dot(n,V)));
        float3 tint=lerp(1.,saturate(mat.base.rgb*2.1),a*.68);
        result=lerp(under*tint,refl,fr)+mat.emission.rgb+.08*mat.base.rgb;
    }
    if(control==13u){
        float foam=saturate(v.uv.x)*(1.-smoothstep(.73,.96,n.z)*.51);
        result=lerp(result,float3(.56,.734,.84)*(.49+.73*shadow),foam*.55);
    }
    if(control==21u)result+=float3(.14,.065,.049)*saturate(v.uv.x);
    return float4(gsAerial(result,gsEyeTime.xyz,pos,shadow)+illuminateAir(uv,length(delta))*.51,1.);
}


float4 SprayPS(Quad i):SV_Target{
    float3 lit=radiance.SampleLevel(nearestEdge,i.uv,0).rgb;
    float z=depthTexture.SampleLevel(nearestEdge,i.uv,0);
    float3 offset=offsetAt(i.uv,z);
    float3 p=gsEyeTime.xyz+(z>0.?offset:normalize(offset)*20000.);
    return float4(cfMist(lit,gsEyeTime.xyz,p),1.);
}
// A portal is a clipped second camera. Its parallax, sky, materials and lamps
// come from the destination region. No photographs are sampled for travel.
float4 PassageSky(Quad i):SV_Target{
    return float4(gsAtmosphere(normalize(offsetAt(i.uv,0.)),false),1.);
}
float4 PassageLand(VertexOut v):SV_Target{
    clip(dot(v.position-gsEtc[4].xyz,gsEtc[5].xyz)+.06);
    SurfaceDesc src=gsMats[v.m&65535u];
    float3 eye=gsEyeTime.xyz-v.position;
    float3 V=cleanUnit(eye);
    float3 N=cleanUnit(v.n);
    N*=dot(N,V)<0?-1:1;
    float3 albedo=src.p.base.rgb;
    if(v.m&0x40000u){
        float4 q=gsCanopy.Sample(wrapAniso,float3(v.uv,v.m>>19));
        clip(q.a-.328);albedo=q.rgb*q.rgb;
    }else if(((v.m>>19)&31u)==30u){
        clip(twigCoverage.Sample(wrapAniso,float3(v.uv,v.m>>24)).x-.297);
    }else if(src.tex.x>=0){
        float4 c=mapColor(colorMaps,v.uv,v.position,N,src.tex,v.m);
        if(src.tex.y>.5)clip(c.a-.37);
        albedo*=lerp(1.,clamp(c.rgb/max(.02,src.average.rgb),.21,2.75),.60);
    }
    float3 sky=gsSky.rgb*(.92+.33*N.z);
    float3 diff=albedo*(sky+gsSunColor.rgb*gsSun.w*(.045+.21*saturate(dot(N,gsSun.xyz))));
    float3 lit=diff+src.p.emission.rgb;
    lit+=localLighting(v.clipPos.xy*gsDim.zw,v.position,N,V,albedo,src.p.emission.w,src.p.tint.w,.04.xxx);
    if(src.p.misc.x==11.)lit=lerp(lit,gsAtmosphere(reflect(-V,N),false),.39);
    return float4(gsAerial(lit,gsEyeTime.xyz,v.position,1.),1.);
}
float4 PassagePS(Quad i):SV_Target {
    float2 uv=i.uv;
    float3 scene=radiance.SampleLevel(nearestEdge,uv,0).rgb;
    float3 ray=cleanUnit(offsetAt(uv,.2));
    float3 origin=gsEtc[4].xyz;float halfW=gsEtc[4].w;
    float3 N=float3(gsEtc[5].xy,0.);
    float alpha=gsEtc[5].z;
    float facing=dot(ray,N);
    float t=dot(origin-gsEyeTime.xyz,N)/max(.00001,facing);
    if(facing<.00001||t<=0)return float4(scene,1);
    float3 dp=gsEyeTime.xyz-origin+ray*t;
    float2 rim=float2(dot(dp,float3(N.y,-N.x,0.))/halfW,(dp.z+.40)/1.21);
    float radius=length(rim);
    if(radius>1.31)return float4(scene,1);
    float actual=eyeZ(depthTexture.Load(int3(i.xy.xy,0)));
    float z=t*dot(ray,gsForward.xyz);
    float open=saturate((actual-z+.15)*12.);
    if(open<=0)return float4(scene,1);
    float turn=atan2(rim.y,rim.x);
    float f=turn*12.+gsEyeTime.w*.65;
    float pulse=.86+.14*cos(f);
    float warp=.0028*cos(f)*smoothstep(.3,.98,radius)*saturate(t);
    radius+=warp;
    float2 refract=uv+rim*.005*sin(turn*6.-gsEyeTime.w)*smoothstep(.3,1.,radius)*saturate(t);
    float3 portal=linkedWorld.SampleLevel(linearEdge,refract,0).rgb*gsEtc[5].w;
    float edge=abs(radius-1.);
    float aa=clamp(t*.0018,.002,.024);
    float inlay=1.-smoothstep(aa,aa+.012,edge);
    float outer=1.-smoothstep(aa*.67,aa+.004,abs(radius-1.052));
    float glint=pow(saturate(cos(f)),15.)*(1.-smoothstep(.003,.038,edge));
    float3 gold=float3(2.22,1.19,.37);
    float3 mist=float3(.13,.36,.44)*exp2(-edge*12.);
    float weight=(1.-smoothstep(.962,1.01,radius))*alpha*open;
    float3 rgb=lerp(scene,portal,weight);
    rgb+=alpha*open*saturate(t*4.)*(gold*pulse*(inlay*.56+outer*.29+glint)+mist);
    return float4(rgb,1.);
}
