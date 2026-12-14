#ifndef GS_SKY_TRANSPORT
#define GS_SKY_TRANSPORT
float3 probeReflection(float3 p,float3 r,float rough,float3 fallback){
    if(reflections.x<.5)return fallback;
    float best=1.,second=1.;int slot=0,other=0;
    [unroll]for(int j=0;j<4;++j)if(j<int(reflections.x)){
        float4 source=captureOrigin[j];
        float t=length(source.xyz-p)/source.w;
        if(t<best){second=best;other=slot;best=t;slot=j;}
        else if(t<second){second=t;other=j;}
    }
    if(best>.998)return fallback;
    float mip=clamp(.21+rough*(reflections.y-.4),.35,reflections.y);
    float4 hit=worldReflections.SampleLevel(linearEdge,float4(r,slot),mip);
    float3 delta=p-captureOrigin[slot].xyz;
    float3 R=normalize(r*max(1.,hit.a-dot(delta,r))+delta);
    R=normalize(lerp(r,R,.84*(1.-saturate(rough*1.24))));
    float3 color=worldReflections.SampleLevel(linearEdge,float4(R,slot),mip).rgb;
    float w=1.-smoothstep(.36,1.,best);
    if(second<.85){
        float t=(1.-smoothstep(.0,.29,second-best))*.50;
        float3 neighbor=worldReflections.SampleLevel(linearEdge,float4(r,other),mip+.32).rgb;
        color=lerp(color,neighbor,t);
    }
    return lerp(fallback,color,w*.94);
}
float3 tracedAmbient(float3 pos,float3 normal,float3 fallback,out float confidence){
    confidence=0;
    if(rayEnable.y<=0.0||rayMin.w<=.5)return fallback;
    float3 coord=(pos+rayCell.xyz*(normal*.73+float3(0.,0.,.08))-rayMin.xyz)*rayInv.xyz;
    float3 extent=min(coord,1.-coord);
    float blend=saturate(min(extent.x,min(extent.y,extent.z))*19.);
    if(blend<=0)return fallback;
    float4 flux=diffuseIrradiance.SampleLevel(linearEdge,coord,0.);
    float4 direction=incomingDirection.SampleLevel(linearEdge,coord,0.);
    float facing=dot(normal,(direction.xyz-.5)*4.);
    float3 irradiance=flux.xyz*max(.22,1.+facing);
    float stabilizer=max(.05,1.-.79*direction.w);
    float3 other=(pos+normal*rayCell.xyz*1.82-rayMin.xyz)*rayInv.xyz;
    float4 extra=diffuseIrradiance.SampleLevel(linearEdge,other,0.);
    float3 radiance=lerp(irradiance,extra.rgb*(.96+.48*facing),.16+.13*(1.-stabilizer));
    confidence=blend*stabilizer;
    return lerp(fallback,max(fallback*.047,radiance*rayEnable.y),confidence);
}
// Penumbra radius follows the actual angular aperture and blocker distance.
// Stable blue-noise-free contact integration at rest, using a Vogel disk.
static const float2 rayDisk[16]={
    float2(.1768,0.),float2(-.2258,.2068),float2(.0346,-.3938),float2(.2846,.3712),
    float2(-.5222,-.0924),float2(.4947,-.3147),float2(-.1655,.6155),float2(-.3156,-.6077),
    float2(.6846,.2500),float2(-.7124,.2940),float2(.3433,-.7336),float2(.2537,.8090),
    float2(-.7649,-.4434),float2(.8970,-.1972),float2(-.5477,.7782),float2(-.1265,-.9761)
};
float directional(float3 pos,float3 N,out float covered){
    covered=0.;
    if(rayEnable.x<=0||raySun.w<=.0001)return 1.;
    float3 L=raySun.xyz;
    float dotNL=dot(N,L);
    float incidence=abs(dotNL);
    float worldTexel=rayParams.w;
    float quant=rayParams.y/65535.;
    float3 slopeNormal=(dotNL<0.)?-N:N;
    float3 biased=pos+slopeNormal*(.74*worldTexel+.55*quant)+L*(.38*worldTexel+.67*quant);
    float3 q=mul(rayProjection,float4(biased,1.)).xyz;
    float2 uv=q.xy*float2(.5,-.5)+.5;
    float edge=max(abs(q.x),abs(q.y));
    if(edge>.998||q.z<=0.||q.z>=1.)return 1.;
    covered=1.-smoothstep(.91,.994,edge);
    float texelUV=rayEnable.x;
    float z=q.z;
    float2 grad=float2(dot(rayProjection[0].xyz,slopeNormal),-dot(rayProjection[1].xyz,slopeNormal));
    grad*=2.*rayParams.x*rayParams.x/(rayParams.y*max(.14,incidence));
    grad=clamp(grad,-4.,4.);
    float raw=deepSun.SampleLevel(nearestEdge,uv,0);
    float seek=clamp(max(7.*worldTexel,max(0.,(z-raw)*rayParams.y)*rayParams.z),2.5*worldTexel,42.*worldTexel);
    float extent=seek*.5/rayParams.x;
    float m=0,b=0;
    float converge=0.;
    [unroll]for(int i=0;i<10;i++){
        float2 o=rayDisk[i]*extent;
        float h=deepSun.SampleLevel(nearestEdge,uv+o,0.);
        float test=z+dot(o,grad);
        float gap=(test-h)*rayParams.y;
        float w=smoothstep(max(.0005,quant*.65),quant+worldTexel*2.,gap);
        m+=w*max(0.,gap);b+=w;
        converge+=step(test,h);
    }
    if(b<.05&&raw>=z)return 1.;
    float radius=clamp(m/max(b,.65)*rayParams.z/max(.0001,worldTexel),.72,49.);
    float angle=lens.y*2.39996323;
    float sn,cs;sincos(angle,sn,cs);
    float2x2 rotation=float2x2(cs,-sn,sn,cs);
    float shadows=0.;
    [unroll]for(int k=0;k<16;k++){
        float2 o=mul(rotation,rayDisk[k])*(radius*texelUV);
        float adjust=dot(o,grad);
        shadows+=deepSun.SampleCmpLevelZero(shadowEdge,uv+o,z+adjust);
    }
    return shadows*(1./16.);
}
#endif
