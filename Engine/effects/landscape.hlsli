#ifndef GS_BASIN
#define GS_BASIN
// 2 metre samples from the actual top of the joined terrain and canopy.
// The first channel is metres / 8192 with -768 bias. The second one stores
// the height of vegetation above the terrain. Both are linearly filterable.
Texture2D<float2> basin:register(t27);
float2 basinUV(float2 p){return (p+float2(8192.,6656.))*(1./16384.);}
float basinWeight(float2 t){
    float2 edge=min(t,1.-t);
    return saturate(min(edge.x,edge.y)*52.);
}
float2 elevation(float2 q,float lod){
    float2 v=basin.SampleLevel(linearEdge,q,lod);
    return v*float2(8191.875,63.9990234)-float2(768.,0.);
}
float reliefHeight(float2 q,float lod){
    float2 h=elevation(q,lod);
    return h.x+h.y*.84;
}
bool outdoors(){
    return gsQuality.w<17.5&&gsQuality.w!=9.&&gsQuality.w!=10.&&gsQuality.w!=16.;
}
// Sunlight over ridges is not captured by near-field shadow cascades. Sample
// increasingly wide radii, retaining the elevation horizon in the sun's azimuth.
float distantSun(float3 p,float3 n,float dist){
    float2 at=basinUV(p.xy);
    float inside=basinWeight(at);
    if(inside<.01||gsSun.z<.05)return 1.;
    float2 radius=gsSun.xy*(1./16384.);
    float angle=0.;
    float start=max(6.,dist*.0027);
    float t=start;
    float height=p.z+max(1.45,.002*dist);
    [unroll]for(int k=0;k<15;k++){
        float2 q=at+t*radius;
        float mip=max(0.,log2(1.+t*.036)-.55);
        float h=reliefHeight(q,mip);
        angle=max(angle,basinWeight(q)*((h-height)/t-gsSun.z));
        t*=1.60;
    }
    return lerp(1.,.16,inside*smoothstep(.004,.156,angle));
}
float3 triRock(float3 p,float3 n,float layer){
    float3 w=pow(max(.032,abs(n)),4.);
    w/=dot(w,1.);
    float3 a=fieldSample(p.yz,layer);
    float3 b=fieldSample(p.xz,layer);
    float3 c=fieldSample(p.xy,layer);
    return a*w.x+b*w.y+c*w.z;
}
float3 escarpment(float3 p,float3 n,float d,uint mid,inout float3 normal,inout float rough){
    float large=mid==1u?1.:0.;
    float3 qp=p*lerp(.43,.018,large);
    float4 uplift=sfField(qp*.53);
    float4 bedding=sfField(qp*float3(1.1,.90,3.53)+.35*uplift.w);
    float4 veins=sfField(qp*3.49+.27*bedding.w);
    float4 fracture=sfField(qp*float3(9.7,8.34,15.3)+.36*veins.w);
    float detail=1.-smoothstep(45.,153.,d)*(1.-large);
    float fissure=(1.-smoothstep(.003,.105,abs(bedding.w+.116*veins.w)))*.49;
    fissure+=(1.-smoothstep(.021,.091,abs(veins.w+.148*fracture.w)))*.28*detail;
    float scale=lerp(.35,.018,large);
    float3 p0=p*scale+float3(.037,-.041,.083)*uplift.w;
    float3 sr=triRock(p0,n,LAND_BASALT)/float3(.237,.146,.082);
    float3 sf=triRock(p0.yzx*2.9,n.yzx,LAND_TALUS)/float3(.096,.066,.04);
    float oxidized=saturate(.39+.51*uplift.w+.17*bedding.w+(mid==155?.19:0.));
    float3 stone=lerp(float3(.047,.056,.071),float3(.158,.124,.084),oxidized);
    stone*=clamp(.42+.35*sr+.26*sf,.32,2.15);
    stone*=clamp(1.+.33*veins.w+.25*fracture.w-fissure,.31,1.43);
    float undercut=1.-smoothstep(-.28,.021,n.z+.16*veins.w);
    float band=saturate(.52+bedding.w*.21+uplift.w*.24);
    float damp=lerp(.39,.13,large)+.19*(1.-band);
    stone*=lerp(1.,float3(.64,.71,.83),damp);
    stone*=1.-.49*undercut;
    float growth=smoothstep(.13,.915,n.z+.19*bedding.w+.22*fracture.w);
    growth*=1.-smoothstep(1180.,1700.,p.z+310.*uplift.w+68.*veins.w);
    if(mid==157u)growth=max(growth,.74);
    float3 moss=lerp(float3(.034,.048,.018),float3(.103,.107,.041),band);
    stone=lerp(stone,moss*(.61+.35*sf.g),growth*.81);
    float snow=smoothstep(1610.,2040.,p.z+180.*uplift.w+83.*veins.w);
    snow*=smoothstep(.17,.79,n.z+.32*fracture.w+.14*bedding.w);
    stone=lerp(stone,float3(.59,.66,.77)*(.87+.22*veins.w),snow);
    float3 grooves=(.034*uplift.xyz+.052*bedding.xyz*float3(.69,.69,1.)+
                     .023*veins.xyz+.016*fracture.xyz*detail);
    float3 surface=n+(grooves-n*dot(n,grooves));
    if(d<142.){
        float2 v=abs(n.z)>.74?p.xy:abs(n.x)>abs(n.y)?p.yz:p.xz;
        float2 grad=fieldBump(v*.6,LAND_BASALT);
        float3 T=normalize(cross(abs(n.z)>.74?float3(0,1,0):float3(0,0,1),n));
        surface+=(grad.x*T+grad.y*cross(n,T))*(.59*saturate((142.-d)*.012));
        float3 chip=fieldSample(v*1.42,LAND_LICHEN);
        stone*=lerp(1.,clamp(.67+chip*float3(4.75,5.95,8.03),.56,1.85),saturate((101.-d)*.016));
    }
    normal=normalize(surface);
    rough=clamp(.74-.23*damp+.16*veins.w,.49,.92);
    return stone;
}
float3 livingBark(float3 p,float3 local,float3 n,float3 base,float distanceM,inout float3 normal){
    float nearWeight=1.-smoothstep(35.,107.,distanceM);
    if(nearWeight<.006)return base;
    // Tilt and curl long fibres in world space. This avoids a sliding UV
    // seam where a trunk diverges into two branches or turns into a root.
    float4 depression=sfField(p*float3(1.36,1.36,.37));
    float3 q=p*float3(1.,1.,.23)+float3(.029,-.018,.06)*depression.w;
    float4 ridges=sfField(q*7.34);
    float4 grain=sfField(q*22.2+float3(.36,-.23,.09)*ridges.w);
    float4 fibre=sfField(q*62.4);
    float crease=(1.-smoothstep(.005,.121,abs(.83*ridges.w+.18*grain.w)));
    float cut=(1.-smoothstep(.016,.138,abs(grain.w+.13*fibre.w)));
    float3 wood=triRock(p*float3(.84,.84,.38),n,LAND_CEDAR);
    float shape=clamp(.91+.24*ridges.w+.14*grain.w+.13*fibre.w-.49*crease-.21*cut,.19,1.4);
    float3 dry=base*shape*clamp(.56+3.1*wood,.52,1.79);
    float foot=1.-smoothstep(.16,2.42,local.z);
    float patch=sfField(p*1.86).w;
    float moss=foot*smoothstep(-.25,.35,.34*grain.w+.76*patch+.34*depression.w+.52*n.z);
    float3 alive=lerp(float3(.018,.042,.008),float3(.094,.128,.035),saturate(.55+.77*ridges.w));
    float3 bark=lerp(dry,alive*(.64+.45*shape),moss*.94);
    float temper=saturate(.62*depression.w+.76*patch+.26*fibre.w);
    bark+=float3(.067,.077,.062)*smoothstep(.62,.88,temper)*(.35+.65*cut);
    float3 corrugated=float3(1.,1.,.27)*(.041*ridges.xyz+.035*grain.xyz+.019*fibre.xyz);
    normal=normalize(normal-(corrugated-n*dot(n,corrugated))*nearWeight);
    return lerp(base,bark,nearWeight);
}
float3 uplands(float3 p,float3 n,float d,float3 inputColor,uint region,
                inout float3 normal,inout float rough,inout float ao){
    // One continuous biome field follows the slopes instead of the partition
    // of the source meshes. Solar shading still uses their geometric normals.
    float4 hill=sfField(p*.00207);
    float4 sweep=sfField(p*.0063+.29*hill.w);
    float4 seam=sfField(p*float3(.017,.021,.026)+.41*sweep.w);
    float4 patch=sfField(p*.085+.36*seam.w);
    float lod=clamp(log2(max(.6,d*.00049)),0.,4.);
    float2 t=basinUV(p.xy);
    float inside=basinWeight(t);
    float2 ground=elevation(t,lod);
    float spread=exp2(lod)*2.;
    float2 moveX=float2(spread,0.)/16384.;
    float2 moveY=moveX.yx;
    float e0=reliefHeight(t-moveX,lod),e1=reliefHeight(t+moveX,lod);
    float e2=reliefHeight(t-moveY,lod),e3=reliefHeight(t+moveY,lod);
    float3 ridge=normalize(float3(e0-e1,e2-e3,2.27*spread));
    float canopy=saturate(ground.y*.18);
    float elevationM=p.z+hill.w*215.+sweep.w*98.+seam.w*39.;
    float slope=1.-saturate(n.z+patch.w*.066);
    float tundra=smoothstep(890.,1500.,elevationM);
    float bare=smoothstep(.15,.58,slope+.14*sweep.w+.08*seam.w+.066*patch.w);
    float season=.48+.34*hill.w+.19*sweep.w+.14*seam.w;
    float3 low=lerp(float3(.062,.097,.031),float3(.172,.144,.052),season);
    float3 pine=lerp(float3(.021,.041,.025),float3(.072,.086,.019),season);
    float3 stone=lerp(float3(.043,.059,.066),float3(.164,.136,.097),saturate(.53+hill.w+.23*seam.w));
    float leafy=saturate(.68+.35*sweep.w+.63*seam.w+.44*hill.w);
    float3 grass=fieldSample(p.xy*.00179+.032*hill.w,LAND_ALPINE);
    float3 soft=fieldSample(p.xy*.00831+float2(.078,.045)*sweep.w,LAND_VERGE);
    float3 e=clamp(soft*float3(.86,.89,1.8)+grass*float3(1.61,2.1,6.71)+.466,.24,2.87);
    float3 wood=lerp(low,pine,leafy)*e;
    wood*=.90+.23*patch.w+.33*seam.w;
    float shaded=1.-smoothstep(0.,.17,n.z+sweep.w*.04);
    float3 scatter=lerp(wood,stone*(.91+.32*seam.w+.31*patch.w),saturate(tundra*.8+bare));
    float snow=smoothstep(1650.,1980.,elevationM+104.*patch.w);
    snow*=smoothstep(.19,.87,n.z+.20*seam.w);
    scatter=lerp(scatter,float3(.53,.596,.683),snow);
    scatter*=1.-shaded*.59;
    float3 variation=.044*seam.xyz+.026*patch.xyz+.028*sweep.xyz;
    float3 surface=normalize(n+variation-n*dot(n,variation));
    float3 albedo=scatter;
    float woods=inside*saturate(canopy+smoothstep(1.5,7.,elevation(t,lod+1.3).y)*.33);
    float fade=smoothstep(540.,1540.,d);
    float underbrush=saturate(inside*ground.y*.20);
    if(region==0u){
        albedo*=1.-underbrush*.37*(1.-fade);
        if(d<300.){
            float3 gravel=fieldSample(p.xy*.34,LAND_TURF);
            float3 leaves=fieldSample(p.xy*.286,LAND_WOODLAND);
            float3 bedding=lerp(gravel*float3(.73,1.42,.77),leaves*.67,saturate(leafy*.65+underbrush*.40));
            float3 facets=fieldSample(float2(p.x*.74+p.y*.342,p.y*.74-p.x*.342),LAND_MOSS);
            float warm=saturate(.52+.52*patch.w+.46*sweep.w-.74*underbrush);
            float3 top=lerp(bedding*.73,bedding*float3(1.21,1.37,.91),warm);
            top*=clamp(.54+facets*float3(2.44,2.66,2.78),.61,1.44);
            albedo=lerp(albedo,top,saturate((279.-d)*.0056)*(.56+.26*(1.-bare)));
            float2 q=fieldBump(p.xy*.34,LAND_TURF);
            surface=normalize(surface+float3(q*.44,0.));
        }
    }else{
        albedo=lerp(inputColor,scatter,smoothstep(296.,1440.,d)*.79);
        surface=normalize(lerp(normal,surface,smoothstep(290.,1320.,d)*.67));
    }
    if(d>440.){
        float3 foliage=lerp(pine*float3(.69,1.,.87),float3(.119,.111,.028),saturate(patch.w+.21*seam.w));
        foliage*=.83+.21*sweep.w+.32*seam.w;
        albedo=lerp(albedo,foliage,woods*fade*.89);
        surface=normalize(lerp(surface,ridge,inside*fade*(.15+.54*woods)));
        float cavity=saturate(((e0+e1+e2+e3)*.25-ground.x-ground.y*.76)/(spread*2.5));
        ao*=1.-inside*fade*.57*cavity;
    }
    normal=surface;rough=lerp(rough,.87,region==0u?1.:fade);
    return max(.002,albedo);
}
#endif
