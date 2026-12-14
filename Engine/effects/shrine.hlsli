#ifndef jinjaFinishIncluded
#define jinjaFinishIncluded
// Site 01, air1. Include after surface.hlsli. Use the site's local material index.
// Linear surface properties only. All changes are in the object's rest chart or
// in metres, never in screen coordinates. No new textures or light sources.

float jinjaKeep(float cycles)
{
    return 1.0-smoothstep(0.105,0.47,cycles);
}

float3 jinjaSlope(float3 n, float3 g)
{
    return normalize(n-(g-n*dot(g,n)));
}

// Use the incoming tangent perturbation without re-reading the two map arrays.
// mapColor supplied its XY in the generic horizon frame. Turn that frame onto
// the actual plank chart, including the handedness of the opposite face.
GShade jinjaTimber(GShade s, GMaterial m, uint id, float3 n, float2 uv,
                   float2 ux, float2 uy, float3 dx, float3 dy, float reach)
{
    bool fine=(id==14 || id==15 || id==24 || id==159 || id==160 ||
               (id>=196 && id<=198) || id==242 || id==243 || id==294 || id==297 || id==330);
    bool red=(id==12 || id==256 || id==299);
    bool deck=(id==10 || id==296);
    // timber() multiplies the scan itself by the stain. Its exported fallback
    // was (.21,.08,.03)*stain on BOTH woods. Restore the two measured means;
    // retain some of the generic low-band detail, particularly on the dark frame.
    float3 scanMean=fine ? float3(.052,.026,.012) : float3(.154,.129,.100);
    float3 lift=lerp(1.,scanMean/float3(.21,.08,.03),fine?.905:.925);
    float3 plank=max(.20*m.base.rgb,s.color+(s.color-m.base.rgb)*(deck?.16:.31));
    // The curved soot-stained fascia has no board UV. Let its rubbed finish
    // soften the fallback box grain, without blurring the sawn beams.
    float det=ux.x*uy.y-ux.y*uy.x;
    if (id==9 && abs(det)<=1.e-14)
    {
        plank=lerp(m.base.rgb,plank,.43);
        s.normal=normalize(lerp(n,s.normal,.48));
    }
    s.color=plank*lift;
    // Ash-grey latewood under the stain of the original exposed cedar.
    if (id==9 || id==11)
        s.color=lerp(s.color,sfLum(s.color)*float3(1.36,1.12,1.04),.245)*1.055;
    else if (id==14 || id==15)
        s.color*=float3(id==15?.94:1.,1.042,1.116);
    else if (id==12)
        s.color*=float3(.97,1.158,1.27);
    // Transparent urushi, brushed vermilion, and scrubbed cedar have different
    // surface gloss even when they share the same underlying scan.
    float gloss=fine ? (id==24?.34:.409) : (red?.378:(deck?.637:.581));
    s.roughness=lerp(s.roughness,gloss,.52);
    if (deck) s.ao=lerp(s.ao,1.,.72); // remove the ground shader's soil pockets
    [branch] if (abs(det)>1.e-14 && reach>.0001)
    {
        float3 t=(dx*uy.y-dy*ux.y)*(det<0.?-1.:1.);
        t-=n*dot(n,t);
        float t2=dot(t,t);
        t*=rsqrt(max(t2,1.e-28));
        float3 b=cross(n,t);
        b*=dot(b,dy*ux.x-dx*uy.x)*det<0.?-1.:1.;
        float3 h=normalize(cross(abs(n.z)>.955?float3(0,1,0):float3(0,0,1),n));
        float2 relief=float2(dot(s.normal,h),dot(s.normal,cross(n,h)));
        float strength=(fine?1.47:(red?.81:1.21));
        float3 ridge=(t*relief.x+b*relief.y)*strength;
        // 51-60 cm per U. A narrow, irregular latewood ridge follows the
        // original V grain along a post, horizontal rail or angled rafter.
        float scaleU=(id==11?.59:(id==14?.52:(id==9||deck?.51:(fine?.59:.55))));
        float cycles=scaleU*(fine?181.:118.);
        float freq=length(float2(ux.x,uy.x))*cycles;
        float visible=jinjaKeep(freq)*reach;
        float f=0.;
        [branch] if (visible>.0001)
        {
            float2 bend=sin(float2(13.67,-27.9)*uv.y+float2(25.4,9.1)*uv.x);
            float phase=uv.x*cycles+dot(bend,float2(.268,.059));
            float a,c;
            sincos(frac(phase)*6.2831853,a,c);
            // Filter out the second harmonic before the fundamental.
            f=visible*(c+.32*(2.*c*c-1.)*jinjaKeep(freq*2.));
            ridge-=t*(a*visible*(red?.012:(fine?.025:.042)));
        }
        float strand=red?.042:(fine?.078:.108);
        s.color*=1.-strand*f;
        s.roughness+=strand*.50*f;
        s.normal=normalize(lerp(s.normal,n+ridge,(t2>1.e-28?.84:0.)*reach));
    }
    return s;
}

// Near the entrance the dry, hand-cut kasuga lantern, the stairs and the
// walk share one mesh material. Locate only the real courses in precinct.py.
// x is across the approach, y points towards the hall, z=0 at the pavement.
float2 jinjaWear(float3 p, float up, float footprint)
{
    float change=0.,wear=0.;
    if (abs(p.x)<2.17 && p.y>=-24. && p.y< -7.934 && abs(p.z)<.14)
    {
        float2 cell=float2(p.x/.869+.5,(p.y+24.)*(21./16.066));
        uint hash=sfKey(asuint((int3)float3(floor(cell)+5.,7.)));
        hash=(hash^(hash>>16u))*0x7feb352du;
        change=(float(hash&1023u)/1023.-.5)*.168;
        float2 edge=(.5-abs(frac(cell)-.5))*float2(.869,16.066/21.);
        // The gaps are real geometry. Just vary the honed face near the arris.
        wear=up*jinjaKeep(footprint*6.)*smoothstep(.008,.079,min(edge.x,edge.y));
    }
    if (abs(p.x)<3.294 && p.y>=-7.934 && p.y< -5.414 && p.z>=0. && p.z<1.13)
    {
        float nose=frac((p.y+7.934)/.36)*.36;
        wear=up*jinjaKeep(footprint*5.)*(1.-smoothstep(.016,.172,nose));
    }
    else if (abs(p.x)<2.59 && p.y>=-4.05 && p.y< -1.81 && p.z>=1.12 && p.z<2.18)
    {
        // The upper eroded_step() has a 0.57 m central worn track.
        float nose=frac((p.y+4.05)/.32)*.32;
        wear=up*(1.-smoothstep(.014,.15,nose))*(.36+.64*exp2(-4.44*p.x*p.x));
    }
    return float2(change,wear);
}


// The five petal swatches already exist on the model. The leaf prototype was
// classified as "rock": discard its fracture relief and keep the folded blade.
// No leaf radiance. Transmission stays in the scene's thin-surface light pass.
GShade jinjaCanopy(GShade s, GMaterial m, uint id, float3 n, float seed)
{
    if (id>=66 && id<=71)
    {
        float3 leaf=lerp(m.base.rgb,s.color,.24);
        float young=saturate((leaf.g-.063)*3.2);
        float3 bronze=lerp(float3(1.05,.86,.89),float3(.89,.55,1.03),young);
        s.color=leaf*bronze*(.89+.18*seed);
        s.roughness=lerp(s.roughness,.601,.70);
        s.ao=lerp(1.,s.ao,.13);
        s.normal=normalize(lerp(n,s.normal,.18));
    }
    else if (id>=72 && id<=76)
    {
        float blush=1.-saturate(m.base.g);
        s.color=lerp(s.color,m.base.rgb,.43)*float3(1.045,.945,.993);
        s.color.gb*=1.-blush*(.04+.10*seed);
        s.roughness=lerp(s.roughness,.59,.51);
        s.normal=normalize(lerp(n,s.normal,.65));
    }
    else if (id==64 || (id>=40 && id<=54))
    {
        // In the cutout atlas the scan's yellow mean overwhelmed the authored
        // fir colour. Preserve pinnae within the mask and cool the new shoots.
        if (id==64) s.color=lerp(s.color,m.base.rgb,.38);
        s.color*=float3(.59,.736,.975);
        s.roughness=max(s.roughness,.71);
    }
    else if (id>=80 && id<=82)
    {
        s.color=lerp(s.color,m.base.rgb,.25)*float3(.83,.79,.925);
        s.roughness=max(.59,s.roughness);
    }
    else if (id>=322 && id<=327)
    {
        // Polished evergreen leaves and their separately modelled midribs.
        s.roughness=lerp(s.roughness,.437,.52);
        s.normal=normalize(lerp(n,s.normal,.53));
    }
    else if (id>=182 && id<=187)
    {
        s.color*=float3(.92,.86,1.11);
        s.roughness=max(.55,s.roughness);
    }
    return s;
}

GShade jinjaStone(GShade s, GMaterial m, uint id, float3 n, float3 p, float pixel,
                  float4 body, float4 grit)
{
    float a=body.w, g=grit.w;
    float3 slope=body.xyz*.028+grit.xyz*.046;
    if (id==8)
    {
        // Roughened granite: first restore rock_surface * (.78,.915,1.083).
        // The generic material already has the triplanar scan at 23.5%.
        float3 relief=clamp(1.+(s.color/m.base.rgb-1.)*2.03,.43,1.89);
        float2 w=jinjaWear(p,saturate(n.z),pixel);
        float lamp=step(abs(abs(p.x)-3.996),.56)*step(-21.,p.y)*step(p.y,-9.);
        // Tight granite has a subdued mineral bed. Keep the darkest mica at
        // the fine scale rather than opening centimetre-wide vesicles.
        float bed=1.+a*.331+g*.229+w.x;
        // Dark mica and lighter quartz set in the same mineral face. One
        // additional octave is limited to the first few metres / macro shots.
        float micro=jinjaKeep(pixel*154.);
        [branch] if (micro>.0001)
        {
            float4 q=sfField(p*154.+float3(1.43,-29.8,7.17))*micro;
            bed+=q.w*.494;
            slope+=float3(-q.y,q.x,q.z)*.036;
        }
        float pits=smoothstep(.291,.61,-g-a*.14);
        float fleck=smoothstep(.19,.62,g+.18*a);
        float3 stone=float3(.139,.122,.105)*relief;
        stone*=max(.415,bed+.128*fleck-.069*pits);
        float shoulder=saturate(.23+.89*n.z);
        // Stay below the real moss shell. Do not paint a replacement cap.
        float growth=lamp*shoulder*smoothstep(.207,.49,-a+.195*g);
        s.color=lerp(stone,stone*float3(.716,.835,.565),growth);
        s.color*=1.-.104*lamp;
        s.ao*=1.-.036*pits;
        s.roughness=clamp(s.roughness+.056*a+.034*pits+.073*lamp-.083*w.y,.42,.88);
        slope*=.79+lamp*.031-w.y*.16;
    }
    else if (id>=246 && id<=250)
    {
        // Vesicles in the basalt below the shrine. The wet line is a distinct
        // object, not a height mask on the walls or a green exterior stone.
        float pore=smoothstep(.195,.52,-g+.21*a);
        float wet=(id==250?1.:0.);
        s.color=lerp(s.color,m.base.rgb,.41)*max(.39,1.+.213*a+.141*g-.44*pore);
        s.roughness=lerp(s.roughness,.713+.118*pore-.078*a,.57);
        s.roughness=lerp(s.roughness,.235+.062*a+.083*pore,wet);
        s.ao*=1.-.28*pore;
        slope*=lerp(1.+.58*pore,.42,wet);
    }
    else
    {
        if (id==32) s.color*=float3(.865,.837,.789);
        if (id==61) s.color*=float3(.815,.824,.85);
        if (id==79 || id==83) s.color*=float3(.68,.66,.574);
        s.color*=max(.40,1.+.278*a+.32*g);
        s.roughness=clamp(s.roughness+.108*g,.47,.94);
        slope*=.81;
    }
    s.normal=jinjaSlope(s.normal,slope);
    return s;
}

// The measured metal colors are midpoints of two patina stops. Change the
// reflectance, micro-roughness and oxide coverage together, never the light.
GShade jinjaMetal(GShade s, uint id, float3 n, float4 body, float4 grit)
{
    float a=body.w, g=grit.w;
    float patina=clamp(1.30*a+.362*g,-1.,1.);
    if (id==7 || id==3 || id==1 || id==2)
    {
        float3 span=id==7?float3(.2645,.214,.0805):
                    id==3?float3(.2635,.1455,.0395):
                    id==1?float3(.0375,.0765,.054):float3(.029,.022,.014);
        s.color=max(.003,s.color+span*patina);
        if (id==7)
        {
            // Burnished high points on the suzu and chrysanthemum bosses.
            s.color*=float3(1.019,.99,1.067);
            // A wider reflection on worked leaf, slightly exposed bole in the lows.
            s.roughness=lerp(s.roughness,.37-.085*patina,.68);
            s.metallic-=.062*(1.-patina);
        }
        else if (id==3)
        {
            float oxide=smoothstep(.22,.54,-a+.19*g)*saturate(.52+.53*n.z);
            s.color=lerp(s.color,float3(.049,.086,.067),.72*oxide);
            s.metallic-=.37*oxide;
            s.roughness+=.16*oxide-.046*patina;
        }
        else
        {
            if (id==2) s.color*=float3(1.,1.087,1.195);
            s.roughness-=.061*patina;
        }
    }
    else
    {
        s.color*=1.+.142*patina;
        s.roughness-=.045*patina;
    }
    s.roughness=clamp(s.roughness,.191,.78);
    s.normal=jinjaSlope(s.normal,body.xyz*.006+grit.xyz*.010);
    return s;
}


// Woven reeds, paper and spun fibres. Use the real rigging UVs, including U
// around a strand, and leave the existing overlapping spiral geometry intact.
GShade jinjaCloth(GShade s, uint id, float3 p, float3 dx, float3 dy,
                  float2 uv, float2 ux, float2 uy, float4 body, float4 grit,
                  inout float3 emission)
{
    float a=body.w, g=grit.w;
    float3 slope=body.xyz*.007+grit.xyz*.022;
    bool rush=(id==87 || (id>=89 && id<=93) || id==119);
    if (rush)
    {
        // Alternating orthogonal tatami layouts. In ENU shrine X is north.
        bool across=(id==89 || id==91 || id==92 || id==119);
        float2 chart=across?p.xy:p.yx;
        float2 footprint=sqrt(dx.xy*dx.xy+dy.xy*dy.xy);
        if (!across) footprint=footprint.yx;
        float2 freq=float2(182.,20.7); // craft.py Wave bands 114,13 * 10/(2*pi)
        float2 f=1.-smoothstep(.105,.47,freq*footprint);
        float2 w,v;
        sincos(frac(chart*freq+.055*a)*6.2831853,w,v);
        w*=f;v*=f;
        s.color*=1.+dot(w,float2(.162,.081))+.22*a+.09*g;
        s.roughness+=.048*w.x;
        slope.xy+=(across?v:v.yx)*(across?float2(.104,.053):float2(.053,.104));
    }
    else if (id>=26 && id<=31)
    {
        bool straw=(id>=29);
        float2 turns=straw?float2(5.,1.):float2(17.,4.);
        float2 dphase=float2(dot(ux,turns),dot(uy,turns));
        float keep=jinjaKeep(length(dphase));
        float sn,cs;
        sincos(frac(dot(uv,turns))*6.2831853,sn,cs);
        s.color*=max(.61,1.+.345*a+.267*g+.111*sn*keep);
        if (straw) s.color*=float3(1.178,1.385,1.626);
        s.roughness=lerp(s.roughness,straw?.752:.669,.55)+.052*g;
        s.normal=sfPerturb(s.normal,dx,dy,dphase*cs*keep*(straw?.00039:.00081));
        slope*=straw?.786:1.21;
    }
    else if (id==6 || id==224)
    {
        // Dampen the paper's diffuse yellow separately from the filament.
        // This is transmission on an existing emitter, never on a lit prop.
        float fibre=1.+.105*a+.072*g;
        if (id==6)
        {
            emission*=float3(.965,.845,1.26)*fibre;
            s.color*=float3(.81,.669,1.18)*(1.+.174*a);
            s.roughness=.693+.05*g;
        }
        else emission*=fibre;
    }
    else if (id==4 || id==202 || id==275 || id==276 || id==339)
    {
        // Indigo and flax: uneven dye uptake, no darkened corners.
        if (id==4) s.color*=float3(.972,1.236,1.49);
        s.color*=max(.51,1.+(id==4?.651:.261)*a+.19*g);
        s.roughness=lerp(s.roughness,id==4?.675:.796,.51)+.093*g;
        float horizontal=dot(p.xy,float2(.13,.9915));
        float2 span=float2(dot(dx.xy,float2(.13,.9915)),dot(dy.xy,float2(.13,.9915)));
        float visible=jinjaKeep(length(span)*398.);
        [branch] if (visible>.0001)
        {
            float thread=sin(frac(horizontal*398.+.06*a)*6.2831853)*visible;
            s.color*=1.+.074*thread;
            slope.y+=.062*thread;
        }
    }
    else
    {
        if (id==194) s.color*=float3(.95,1.056,1.184);
        // Unprinted mulberry fibres. Ink, seal impressions and ruling have
        // independent material indices and bypass this branch.
        s.color*=1.+a*.091+g*.121;
        slope*=.73;
    }
    s.normal=jinjaSlope(s.normal,slope);
    return s;
}

GShade jinjaFinish(GShade s, GMaterial m, float3 world, float3 local,
                   float3 geometricNormal, float2 uv, float seed,
                   float distanceM, uint matId, inout float3 emission)
{
    float3 dx=ddx(world), dy=ddy(world);
    float2 ux=ddx(uv), uy=ddy(uv);
    float3 n=geometricNormal;
    uint id=matId;
    uint kind=(uint)(m.misc.x+.5);

    // Do not modify the adjoining worlds, volumes, flames or the water shader.
    if (id==0 || id>=359 || (kind>=11 && kind<=15)) return s;
    bool cord=(id>=26 && id<=31);
    [branch] if ((kind==8 && !cord && id!=36) || kind==9 || (id>=66 && id<=71))
        return jinjaCanopy(s,m,id,n,seed);

    float reach=1.-smoothstep(48.,96.,distanceM);
    bool lumber=(id>=9 && id<=12) || id==14 || id==15 || id==24 ||
        id==159 || id==160 || (id>=195 && id<=198) || id==236 ||
        (id>=241 && id<=244) || id==256 || (id>=294 && id<=297) ||
        id==299 || (id>=330 && id<=334);
    [branch] if (lumber) return jinjaTimber(s,m,id,n,uv,ux,uy,dx,dy,reach);
    [branch] if (id==305)
    {
        // Flat polished white bronze. Illumination/scene reflection belongs
        // to the renderer; neither a synthetic image nor a baked hot spot.
        s.color=lerp(s.color,m.base.rgb,.94);
        s.normal=normalize(lerp(n,s.normal,.025));
        s.roughness=clamp(s.roughness,.112,.172);
        return s;
    }

    bool stone=id==8 || id==32 || id==35 || id==61 || id==79 || id==83 ||
               id==84 || id==108 || (id>=246 && id<=250);
    bool tile=(id==19 || (id>=21 && id<=23));
    bool metal=(kind==5);
    bool fabric=cord || (id>=4 && id<=6) || (id>=87 && id<=94) || id==115 ||
        id==119 || id==194 || id==199 || (id>=202 && id<=206) || id==224 ||
        id==237 || id==275 || id==276 || id==339 || id==343 || id==344;
    bool lacquer=(id==13 || id==62 || id==214 || id==304 || id==306 || id==338);
    bool bark=(id==63 || id==65 || id==78 || id==121 || id==130 || id==181);
    bool pot=(id==95 || id==96 || id==99 || id==106 || id==116 || id==120 ||
              id==217 || id==268 || id==271 || id==277 || id==337 || id==340);
    bool coal=(id>=345 && id<=354 && id!=348);
    if (!(stone || tile || metal || fabric || lacquer || bark || pot || coal || id==36)) return s;

    // Metre-based material coordinates, offset to retain fractional precision.
    // For the swaying fibres use prototype coordinates, never the animated pose.
    float3 p=world-float3(3620.,465.,212.);
    if (cord || id==36)
        p=(abs(local.x)>2800.) ? local-float3(3620.,465.,212.) : local;
    float pixel=max(max(length(dx),length(dy)),.00019);
    float rate=stone?(id==8?4.5:(id>=246?11.3:3.8)):
               tile?6.:metal?min(m.misc.y,24.):fabric?min(m.misc.y,31.):
               id==36?10.:coal?29.:bark?9.2:12.;
    float detail=stone?(id==8?52.:(id>=246?83.:35.)):
                 tile?165.:metal?271.:fabric?264.:bark?68.:177.;
    // Frequency weights integrate fine relief as a surface becomes oblique.
    // The shadow, atmosphere and light passes never need these two fields.
    float gate=jinjaKeep(pixel*rate)*(1.-smoothstep(85.,155.,distanceM));
    float closeGate=jinjaKeep(pixel*detail)*reach;
    float3 chart=bark?p*float3(1.,1.,.21):p;
    float4 body=0.,grit=0.;
    [branch] if (gate>.0001) body=sfField(chart*rate+float3(.82,9.26,3.74))*gate;
    [branch] if (closeGate>.0001) grit=sfField(chart*detail+float3(24.1,3.71,9.15))*closeGate;
    float a=body.w, g=grit.w;
    [branch] if (stone)
        return jinjaStone(s,m,id,n,float3(p.y,-p.x,p.z),pixel,body,grit);
    [branch] if (metal) return jinjaMetal(s,id,n,body,grit);
    [branch] if (fabric) return jinjaCloth(s,id,p,dx,dy,uv,ux,uy,body,grit,emission);

    if (tile)
    {
        // Four real levels of fired grey clay. Never infer a roof grid.
        float slip=.59*a+.20*g;
        s.color*=float3(.871,.981,1.162)*max(.48,1.+slip);
        s.roughness=clamp(lerp(s.roughness,.374,.46)-slip*.237,.259,.57);
        s.normal=jinjaSlope(s.normal,.014*body.xyz+.024*grit.xyz);
    }
    else if (id==36)
    {
        // Geometry of the moss mantle on the stone-lamp cap.
        s.color*=float3(.843,.847,.855)*max(.34,1.+.64*a+.51*g);
        s.normal=jinjaSlope(s.normal,.038*body.xyz+.089*grit.xyz);
        s.roughness=clamp(.846-.113*a,.74,.94);
    }
    else if (bark)
    {
        if (id==63) s.color*=float3(.719,.58,.525);
        if (id==78) s.color*=float3(1.043,1.142,1.202);
        float furrow=1.-smoothstep(.007,.20,abs(a+.14*g));
        furrow*=gate;
        s.color*=1.+.17*a+.21*g-.257*furrow;
        s.roughness=clamp(s.roughness+.105*furrow,.47,.95);
        s.normal=jinjaSlope(s.normal,(body.xyz*.036+grit.xyz*.05)*float3(1.,1.,.21));
    }
    else if (coal)
    {
        // Keep the real ember, ash and flame layers distinct.
        s.color*=max(.51,1.+.377*a+.35*g);
        s.normal=jinjaSlope(s.normal,.037*body.xyz+.041*grit.xyz);
    }
    else
    {
        // Thin lacquer over wood and transparent ceramic glaze. The coating
        // brings out the underlying color while levelling the original bump.
        s.color*=1.+a*(id==13?.43:(pot?.077:.19));
        s.normal=jinjaSlope(normalize(lerp(n,s.normal,pot?.59:.43)),.004*body.xyz+.009*grit.xyz);
        s.roughness=clamp(s.roughness-.064*a-.029*g-(id==13?.078:.022),.165,.67);
    }
    return s;
}
#endif
