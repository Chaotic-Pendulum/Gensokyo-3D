#ifndef GS_ART_FIELDS
#define GS_ART_FIELDS
#include "field_maps.hlsli"
// Geometry exports: a scalar/vector survey supplied by the landscape author.
// These values describe where feet compacted the soil, where a bank gets wet,
// and how much a stem, leaf, or water film has been exposed. Distances are metres.
float3 fieldSample(float2 p,float id){
    return colorMaps.Sample(wrapAniso,float3(p,id)).rgb;
}
float2 fieldBump(float2 p,float id){
    return detailMaps.Sample(wrapAniso,float3(p,id)).rg*2.-1.;
}
float3 forestBed(float3 p,float3 n,float3 a,uint mask,float d,
                 inout float3 normal,inout float rough){
    float broad=sfField(p*.093).w;
    float small=sfField(p*3.32).w;
    float3 rot=float3(.82,.572,-.572);
    float2 xy=p.xy;
    float2 turn=float2(dot(xy,rot.xy),dot(xy,rot.zx));
    float forest=(mask==2?1.:mask==3?.67:mask==4?.77:mask==1?saturate(a.y):.08);
    float bank=(mask==1?a.z:mask==3?a.y:mask==4?a.y*.28:0.);
    float path=saturate(a.x);
    float worn=smoothstep(.22,.77,path+.17*small);
    if(mask==5)worn=saturate(.14+worn*.86);
    float2 gravel=xy*.48;
    float2 soft=turn*.209;
    float2 wood=xy*.238;
    float3 stone=fieldSample(gravel,LAND_GRAVEL);
    float3 leaf=fieldSample(wood,LAND_WOODLAND);
    float3 grass=fieldSample(soft,LAND_TURF);
    float3 patch=fieldSample(turn*.065,LAND_VERGE);
    float3 greens=lerp(float3(.33,.68,.28),float3(.84,1.39,.51),saturate(.56+broad*.84));
    float3 ground=grass*greens+patch*float3(.056,.084,.023);
    float canopy=forest*saturate(.78+.38*broad);
    ground=lerp(ground,leaf*float3(.45,.58,.46),canopy);
    float3 sand=stone*float3(1.31,1.16,1.02)*clamp(.87+.38*broad,.67,1.15);
    float rut=sfField(p*float3(.51,.61,.88)+float3(9.3,.4,11.)).w;
    float gravelly=fieldSample(turn*1.43,LAND_GRAVEL).g;
    float smallStones=smoothstep(.19,.41,gravelly)*smoothstep(-.45,.55,small);
    sand*=clamp(.94+.24*rut+.23*small-.37*smallStones,.56,1.42);
    if(mask==2){
        sand*=float3(.74,.67,.59);
        ground*=float3(.73,1.16,.83);
    }
    if(mask==3)sand*=float3(.91,.88,.82);
    if(mask==4)sand*=float3(.79,.81,.85);
    if(mask==5)sand*=float3(1.12,.96,.78);
    float slope=1.-smoothstep(.29,.86,abs(n.z));
    float3 rgb=lerp(ground,sand,worn);
    if(slope>.03){
        float2 st=float2(abs(n.y)>abs(n.x)?p.x:p.y,p.z)*.21;
        rgb=lerp(rgb,fieldSample(st,LAND_MOSS)*.86,slope);
    }
    float wet=saturate((bank+.063*small)*1.05);
    rgb=lerp(rgb,rgb*float3(.45,.358,.271),wet);
    rough=lerp(.88-worn*.12,.21,wet);
    if(d<146.){
        float2 q=lerp(fieldBump(soft,LAND_TURF),fieldBump(wood,LAND_WOODLAND),canopy);
        q=lerp(q,fieldBump(gravel,LAND_GRAVEL),worn);
        float3 nav=float3(q,0);
        normal=normalize(lerp(normal,n,.47)+(nav-n*dot(n,nav))*(.62-.33*wet)*saturate((146.-d)*.010));
    }
    return max(.002,rgb);
}
// English bond is evaluated in the vertical plane of each wall. Course, brick,
// joint depth and the colour of each firing batch stay attached to the building.
float3 vermilionBrick(float3 p,float3 n,float d,inout float3 normal,inout float rough){
    float3 U=abs(n.y)>abs(n.x)?float3(1.,0.,0.):float3(0.,1.,0.);
    float2 q=float2(dot(p,U),p.z)*float2(3.81,12.41);
    q.x+=.5*fmod(abs(floor(q.y)),2.);
    float2 id=floor(q);
    float2 f=frac(q);
    float noise=frac(52.982*frac(dot(id,float2(.06711056,.00583715))));
    float clay=sfField(p*.89).w;
    float firing=sfField(p*5.98).w;
    float2 sd=(.5-abs(f-.5))*float2(.262,.0805);
    float antialias=clamp(.0012+.00021*d,.001,.036);
    float edge=min(sd.x,sd.y);
    float seam=1.-smoothstep(.0043-antialias,.0058+antialias,edge);
    seam=lerp(seam,.14,smoothstep(30.,122.,d));
    float3 base=lerp(float3(.096,.013,.011),float3(.244,.052,.029),noise);
    base*=clamp(.98+.22*clay+.22*firing,.69,1.24);
    float3 binder=float3(.147,.097,.083);
    float3 delta=sd.x<sd.y?U*(f.x>.5?1.:-1.):float3(0.,0.,f.y>.5?1.:-1.);
    float bevel=smoothstep(.002,.006,edge)*(1.-smoothstep(.006,.013,edge));
    normal=normalize(normal+delta*(bevel*.28*(1.-smoothstep(10.,41.,d))));
    rough=lerp(.712,.86,seam);
    return lerp(base,binder,seam*.86);
}
void artistFields(uint region,uint id,uint mask,float3 attr,float3 p,float3 n,float d,
                  inout GMaterial m,inout GShade s,inout float3 color,inout float3 normal){
    bool theatreGround=region==7u&&id==153u;
    if((mask>=1u&&mask<=5u)||theatreGround){
        color=forestBed(p,n,attr,mask,d,normal,s.roughness);
        m.misc.x=10.;
    }else if(mask==6u){
        float edge=smoothstep(.54,.987,attr.x);
        color=lerp(color,color*float3(.58,.69,.54),edge*.51);
    }else if(mask==7u && (abs(m.misc.x-8.)<.2||abs(m.misc.x-9.)<.2)){
        float regionBias=(region==4u?.087:.33);
        color=lerp(color,max(.0007,attr)*1.08,regionBias);
    }else if(mask==8u){
        float ripeness=clamp(attr.x,0.,1.32);
        int family=(int)round(m.misc.x);
        if(family==8||family==9||family==7)
            color*=lerp(float3(.65,.64,.64),float3(1.27,1.19,.99),ripeness);
    }else if(mask==11u){
        color=lerp(color,float3(.65,.73,.89),.46*saturate(attr.x));
    }else if(mask==12u||mask==24u){
        float wet=mask==12u?saturate(attr.x):1.-smoothstep(-.05,.21,attr.x);
        color*=lerp(1.,.61,wet);
        s.roughness=lerp(s.roughness,min(.24,s.roughness),wet*.89);
    }else if(mask==14u){
        color=lerp(color,float3(.044,.115,.093),.38*saturate(attr.x));
    }else if(mask==15u){
        color=lerp(color,attr,.62);
    }else if(mask==16u){
        float heat=saturate(attr.x);
        color*=lerp(.38,1.,heat);
        m.emission.rgb=lerp(m.emission.rgb*.09,float3(2.98,.558,.077),heat*heat);
    }else if(mask==17u){
        color*=lerp(.54,1.23,saturate(attr.x));
    }else if(mask==20u){
        float seam=sfField(float3(attr.xy*.97,p.z*.152)).w;
        color*=.91+.21*seam;
    }else if(mask==22u){
        float splash=1.-smoothstep(-.03,.18,attr.x+.02*sfField(p*1.5).w);
        color*=1.-.4*splash;s.roughness=lerp(s.roughness,.21,.69*splash);
    }else if(mask==25u){
        s.roughness=lerp(s.roughness,.78,.6*saturate(attr.x));
    }
    if(gsQuality.x<2.5)return;
    if(region==3u){
        if(id==1u||id==10u)color=vermilionBrick(p,n,d,normal,s.roughness);
        if(id==3u||id==4u)color*=float3(.78,.81,.86);
        if(id==12u||id==13u)color*=float3(.58,.77,1.13);
        if(id==22u)color*=.55;
        if(abs(m.misc.x-8.)<.25)color*=float3(.65,.66,.55);
    }
    if(region==6u){
        if(id==21||id==23||id==24||id==26||id==29){
            m.emission.rgb=m.emission.rgb*3.48+float3(.045,.022,.012);
            color*=float3(1.,.78,.57);
        }
        if(id==88u){
            float maria=sfField(p*.232).w+.46*sfField(p*.76).w;
            m.emission.rgb*=float3(.79,.86,1.)*(.80+.28*maria);
        }
        if(id>=2u&&id<=5u)color*=float3(1.20,1.38,1.59);
    }
    if(region==9u){
        if(id==5u||(id>=17u&&id<=21u)||id==16u||id==120u){
            m.misc.x=21.;
            float4 stone=sfField(p*2.48);
            float water=smoothstep(-.21,.24,stone.w+.27*sfField(p*.531).w);
            color*=lerp(float3(.52,.54,.57),float3(.34,.397,.507),water);
            s.roughness=lerp(.312,.144,water);
            normal=normalize(lerp(normal,n,.34+.41*water)+stone.xyz*.0047);
        }
        if(id==22u)m.emission.rgb*=1.93;
        if(id==10u)color=lerp(color,float3(.212,.015,.008),.66);
        if(id==1||id==2)color*=float3(.27,.36,.48);
    }
    if(region==10u){
        if(id==54u){color=lerp(color,float3(.168,.142,.119),.82);}
        if(id==57u){color*=float3(.55,.49,.56);}
        if(id==58u){
            color=lerp(float3(.22,.189,.15),fieldSample(p.xy*.63,LAND_GRAVEL),.69);
            s.roughness=.83;
        }
        if(id>=14u&&id<=19u)color*=float3(1.19,.75,.74);
    }
}
#endif
