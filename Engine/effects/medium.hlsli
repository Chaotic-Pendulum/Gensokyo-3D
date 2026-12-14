#ifndef GS_VOLUMETRIC
#define GS_VOLUMETRIC
float4 sampleMedium(float3 p){
    float3 t=(p-hazeMin.xyz)*hazeInv.xyz;
    float3 edge=min(t,1.-t);
    float visibility=saturate(16.*min(min(edge.x,edge.y),edge.z));
    if(visibility<=0.)return 0;
    return lampGrid.SampleLevel(linearEdge,t,0)*visibility;
}
// Ray integral of radiance over a segment of a participating medium.
// The lamp and sun visibility field was baked against the source triangles.
// A short step around the viewer keeps close lanterns from sparkling in motion.
float4 VolumetricPS(Quad i):SV_Target{
    float z=depthTexture.SampleLevel(nearestEdge,i.uv,0);
    float3 end=offsetAt(i.uv,z);
    float distanceM=min(155.,length(end));
    float3 ray=cleanUnit(end);
    float3 d=float3(ray.x>=0?1.:-1.,ray.y>=0?1.:-1.,ray.z>=0?1.:-1.)/max(abs(ray),1.e-6);
    float3 t0=(hazeMin.xyz-gsEyeTime.xyz)*d;
    float3 t1=t0+d/hazeInv.xyz;
    float3 a=min(t0,t1),b=max(t0,t1);
    float start=max(0.,max(a.x,max(a.y,a.z)));
    float finish=min(distanceM,min(b.x,min(b.y,b.z)));
    if(finish<=start+.012)return float4(0.,0.,0.,distanceM);
    float3 mass=0.;
    float noise=frac(52.982*frac(dot(floor(i.xy.xy),float2(.06711056,.00583715)))+.61803*gsEtc[3].w);
    float facing=saturate(dot(ray,gsSun.xyz)*.5+.5);
    float3 direct=gsSunColor.rgb*gsSun.w*(.048+.248*pow(facing,11.));
    float density=hazeParams.x;
    int count=hazeParams.w>=2.5?28:hazeParams.w>=1.5?20:14;
    float along=finish-start;
    float ds=along/count;
    [loop]for(int k=0;k<count;k++){
        float s=(float(k)+noise)/count;
        float v=.6*s+.4*s*s;
        float m=start+v*along;
        float3 world=gsEyeTime.xyz+ray*m;
        float4 medium=sampleMedium(world);
        float3 light=medium.rgb*hazeParams.y+direct*medium.w;
        float trans=exp2(-1.442695*density*m);
        mass+=light*(trans*ds*(.60+.80*s));
    }
    return float4(min(mass*density,2.5),distanceM);
}
float3 illuminateAir(float2 uv,float distanceM){
    if(hazeMin.w<.5)return 0.;
    float4 q=hazeTexture.SampleLevel(linearEdge,uv,0.);
    // Bilinear samples at a silhouette can straddle a long and a short ray.
    float fraction=saturate(distanceM/max(.05,q.w));
    return q.rgb*fraction;
}
// Trace short, depth-tested reflections against the current HDR scene. A
// world-space cubemap supplies whatever lies outside the screen.
float4 screenHit(float3 rel,float3 direction,float3 normal,float roughness,float2 pixel){
    float rangeM=length(rel);
    float3 origin=rel+normal*max(.012,rangeM*.0012);
    float4 p0=mul(gsVP,float4(origin,1.));
    float4 d=mul(gsVP,float4(direction,0.));
    float jitter=frac(52.982*frac(dot(floor(pixel),float2(.06711056,.00583715)))+gsEtc[3].w*.618034);
    float t=(.055+rangeM*.0027)*(.61+.68*jitter);
    float previous=.0;
    [loop]for(int k=0;k<29;k++){
        float4 test=p0+d*t;
        if(test.w<gsForward.w*1.4)break;
        float2 hit=project(test);
        if(any(hit<=0.)||any(hit>=1.))break;
        float surface=eyeZ(depthTexture.SampleLevel(nearestEdge,hit,0.));
        float sep=test.w-surface;
        if(sep>0.){
            float interval=max(.04,t-previous);
            if(sep<max(.11,interval*1.32+surface*.006)){
                float lo=previous,hi=t;
                [unroll]for(int step=0;step<4;step++){
                    float mid=(lo+hi)*.5;
                    float4 at=p0+d*mid;
                    float delta=at.w-eyeZ(depthTexture.SampleLevel(nearestEdge,project(at),0.));
                    if(delta>0.)hi=mid;else lo=mid;
                }
                float4 hitPos=p0+d*hi;
                hit=project(hitPos);
                float error=abs(hitPos.w-eyeZ(depthTexture.SampleLevel(nearestEdge,hit,0.)));
                float2 edge=min(hit,1.-hit);
                float confidence=saturate(18.*min(edge.x,edge.y))*saturate(1.-error/max(.089,interval*.17));
                confidence*=smoothstep(.055,.32,t);
                if(confidence>.005){
                    float2 dilation=gsDim.zw*(.64+roughness*roughness*min(t,10.)*2.8);
                    float3 result=radiance.SampleLevel(linearEdge,hit,0).rgb*.48;
                    result+=radiance.SampleLevel(linearEdge,hit+dilation.xy,0).rgb*.13;
                    result+=radiance.SampleLevel(linearEdge,hit-dilation.xy,0).rgb*.13;
                    result+=radiance.SampleLevel(linearEdge,hit+dilation*float2(1.,-1.),0).rgb*.13;
                    result+=radiance.SampleLevel(linearEdge,hit+dilation*float2(-1.,1.),0).rgb*.13;
                    return float4(min(result,6.),confidence);
                }
            }
            break;
        }
        previous=t;
        t=t*1.215+.052;
    }
    return 0;
}
float4 PolishPS(Quad i):SV_Target{
    int3 xy=int3(i.xy.xy,0);
    float4 original=radiance.Load(xy);
    float depth=depthTexture.Load(xy);
    if(depth<.000001)return original;
    float4 surface=gSource.Load(xy);
    float rough=surface.w;
    if(rough>=.51)return original;
    float4 extra=emissionTexture.Load(xy);
    int family=int(extra.a)&63;
    if(family==8||family==9||family==13||family==18)return original;
    float4 material=normalTexture.Load(xy);
    float3 n=cleanUnit(material.xyz*2.-1.);
    float3 rel=offsetAt(i.uv,depth);
    float3 V=-cleanUnit(rel);
    float fresnel=pow5(1.-saturate(dot(n,V)));
    float wet=family==21?1.:0.;
    float amount=max(.07*material.a,max(wet*.108,fresnel));
    if(amount<.026||length(rel)>115.)return original;
    float3 R=reflect(-V,n);
    float4 sampleHit=screenHit(rel,R,n,rough,i.xy.xy);
    float shape=sampleHit.w*(1.-smoothstep(.19,.51,rough))*(1.-smoothstep(62.,115.,length(rel)));
    float3 weight=lerp(.042.xxx,surface.rgb*surface.rgb,material.a);
    weight=lerp(weight,1.,fresnel);
    weight=lerp(weight,weight*1.18+.078,wet);
    float3 lit=original.rgb*(1.-weight*shape*.43)+sampleHit.rgb*weight*shape;
    return float4(lit,1.);
}
#endif
