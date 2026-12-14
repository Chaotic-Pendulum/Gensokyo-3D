#ifndef GS_SKY_REALMS
#define GS_SKY_REALMS
// Retain the source globe's W16_land scalar field and the world-space
// terminator specified in the lunar court's master. No screen coordinates.
float3 raisedPlanet(float3 position,float3 view,float land){
    float3 p=normalize(position-float3(-612.,2210.,654.));
    float terminator=dot(p,normalize(float3(-.734,-.694,.346)))*.73+.184;
    float3 twilight=lerp(float3(.009,.017,.037),float3(.021,.064,.124),smoothstep(.0,.136,terminator));
    twilight=lerp(twilight,float3(.278,.396,.498),smoothstep(.127,.231,terminator));
    twilight=lerp(twilight,float3(.816,.906,.969),smoothstep(.231,.484,terminator));
    twilight=lerp(twilight,float3(1.,.99,.953),smoothstep(.484,.895,terminator));
    float sea=sfField(p*2.71).w+.42*sfField(p*6.7).w+.194*sfField(p*19.4).w;
    float3 ocean=lerp(float3(.003,.021,.072),float3(.016,.133,.25),saturate(.44+sea*.72));
    float3 plains=lerp(float3(.026,.069,.051),float3(.266,.175,.127),saturate(.44+sea*.87));
    float3 surface=lerp(ocean,plains,smoothstep(.15,.67,land));
    float3 axis=normalize(float3(.443,-.882,.064));
    float3 v=p-float3(.442,-.886,.064);
    float r=dot(v,v);
    float spin=2.81*exp2(-r*8.14);
    float3 q=p+(cos(spin)-1.)*v+sin(spin)*cross(axis,v)+(1.-cos(spin))*dot(axis,v)*axis;
    q*=float3(1.06,1.12,1.76);
    float systems=sfField(q*3.27).w;
    float cumulus=sfField(q*10.6+.3*systems).w;
    float cirrus=sfField(q*28.3+.38*cumulus).w+.30*sfField(q*51.).w;
    float clouds=smoothstep(-.13,.53,.53*systems+.31*cumulus+.22*cirrus);
    surface=lerp(surface,lerp(float3(.46,.53,.64),float3(1.,1.,1.),saturate(.52+.52*cirrus)),clouds*.94);
    float grazing=1.-saturate(dot(p,normalize(view)));
    float3 glow=float3(.003,.014,.062)*grazing+float3(.063,.27,.59)*pow(grazing,4.);
    glow+=float3(.431,.644,.899)*pow(grazing,11.);
    return twilight*(surface+glow)*1.42;
}
float3 celestialMaterial(uint region,uint id,float3 p,float3 V,float3 n,float3 v,
                          float2 masks,float d,inout GMaterial m,inout GShade s,inout float3 N){
    if(region==26u&&(id==47u||id==60u)){
        m.emission.rgb=raisedPlanet(p,V,masks.x);
        m.misc.x=22.;return 0;
    }
    if(region==26u&&(id==90u||id==10u)){
        float4 dust=sfField(p*.16);
        float4 craters=sfField(p*.026+dust.w*.24);
        float albedo=clamp(.14+.033*craters.w+.039*dust.w,.06,.22);
        N=normalize(N+.017*dust.xyz+.027*craters.xyz);
        s.roughness=.83;v=lerp(v,float3(.911,.863,.969)*albedo,.91);
    }
    if(region==27u&&id==70u){
        float4 mares=sfField(n*5.83);
        float4 ash=sfField(n*23.4+mares.w*.36);
        float light=smoothstep(-.72,.44,dot(n,normalize(float3(-.7,.5,.31))));
        m.emission.rgb=float3(1.02,1.31,1.84)*(.57+.69*light)*(.89+.27*mares.w+.16*ash.w);
        m.misc.x=22.;return 0;
    }
    if(region==34u&&id==45u){
        float rock=sfField(n*6.12).w+.31*sfField(n*28.22).w;
        m.emission.rgb=float3(2.23,.836,.616)*(.86+.17*rock);
        m.misc.x=22.;return 0;
    }
    if(region==37u&&(id==11u||id==54u||id==37u||id==74u||id==80u)){
        float rough=s.roughness;
        v=escarpment(p,n,d,155,N,rough);
        v=v*float3(.43,.39,.37);
        float4 fissure=sfField(p*float3(.68,.86,.28));
        v*=.71+.24*fissure.w;
        s.roughness=rough*.84;
        N=normalize(N+fissure.xyz*.015);
    }
    if(region==37u&&(id==55u||id==87u||id==89u||((int)m.misc.x==13&&m.emission.x>1.9&&m.emission.y<.63))){
        float3 u=p*float3(1.12,.72,.37);
        u.z+=gsEyeTime.w*.24;
        float4 flow=sfField(u);
        float heat=sfField(u*2.9+.5*flow.w).w+flow.w;
        float crust=smoothstep(-.24,.44,heat);
        float vein=1.-smoothstep(.02,.18,abs(heat));
        float3 cooling=lerp(float3(.183,.009,.002),float3(1.88,.212,.018),crust);
        cooling+=vein*float3(1.91,.414,.028);
        m.emission.rgb=lerp(m.emission.rgb,cooling,.87);
        v*=.33;
    }
    return v;
}
#endif
