#ifndef cfKutenFallsIncluded
#define cfKutenFallsIncluded

// Kuten falls, 04/build4. Metres in the original mesh chart (X east, Y north,
// Z up). Caller passes the region's own low 16 material bits. The gate is
// spatial as well: some of these materials are also used at the mill.
float3 cfLocal(float3 world)
{
    return world - float3(-1490.0, 2698.0, 70.0);
}

// The film renderer uses the sheltered, cool mountain sky and AgX. Broad
// diffuse return from entrained bubbles is missing from the surface BRDF.
float cfFilm()
{
    return gsQuality.x>2.5 ? 1.0 : 0.0;
}

// Pixel width normal to the eye ray. In particular this follows zoom, unlike
// a distance LOD. No derivatives in a material-dependent control path.
float cfPixel(float3 world)
{
    float scale = rsqrt(max(0.01, dot(gsVP[1].xyz,gsVP[1].xyz)));
    return max(0.00065, length(world-gsEyeTime.xyz)*(2.0*gsDim.w*scale));
}

float3 cfSun()
{
    return max(0.0,gsSunColor.rgb)*(max(0.0,gsSun.w)*smoothstep(0.0,0.09,gsSun.z)
        *(1.0-saturate(gsGust.w))*(1.0-0.78*saturate(gsGust.y)));
}

// Broad skylight / sun separation for spray without a shadow-map receiver.
// The west spur rises ~1:1 above the basin. The upper lava tongue overhangs
// the lip from x=-53 out to x=-70, y=2666. Use the two silhouettes to soften deep
// light occlusion, retaining the renderer's actual pixel shadows on surfaces.
float cfOpening(float3 q)
{
    float signX = gsSun.x > 0.0 ? 1.0 : -1.0;
    float x = q.x*signX;
    float along = max(0.12,abs(gsSun.x));
    float slope = min(3.0,gsSun.z/along);
    float horizon = 607.0 + 0.42*(q.y-2640.0) + 0.94*x + (0.923-slope)*170.0;
    float sky = smoothstep(-31.0,36.0,q.z-horizon);
    float t = max(0.0,53.0-x)/along;
    float behind = smoothstep(2656.0,2680.0,q.y+t*gsSun.y);
    float below = 1.0-smoothstep(852.0,888.0,q.z+t*gsSun.z);
    float lip = behind*below*smoothstep(757.0,814.0,q.z);
    return lerp(sky*(1.0-lip),smoothstep(0.01,0.7,gsSun.z),
                1.0-smoothstep(0.14,0.5,abs(gsSun.x)));
}

// Two independent random values per knot. Coordinates are transported along
// streamlines before interpolation. Negative emission times have the same
// statistics as positive ones, no temporal modulo or switch of random seed.
float2 cfKnots(float2 uv)
{
    uint2 v = asuint((int2)floor(uv));
    uint4 h = v.x*0x9e3779b9u + v.y*0x85ebca6bu
            + uint4(0u,0x9e3779b9u,0x85ebca6bu,0x24234424u);
    h ^= h >> 16u; h *= 0x7feb352du;
    h ^= h >> 15u; h *= 0x846ca68bu; h ^= h >> 16u;
    float2 k = frac(uv);
    k = k*k*(3.0-2.0*k);
    float4 weight = float4(1.0-k.x,k.x,1.0-k.x,k.x)
                  * float4(1.0-k.y,1.0-k.y,k.y,k.y);
    return float2(dot(float4(h & 65535u),weight),
                  dot(float4(h >> 16u),weight))*(2.0/65535.0)-1.0;
}

// x = entrained air, y = bright caustic folds, z = fractional fill at
// the ragged margin, w = signed cross-flow slope. Mesh 54 and sheets 55-57
// must share this chart: switching the visible sheet must not restart a jet.
float4 cfPlait(float3 q,float pixel)
{
    float h = max(0.0,842.0-q.z);
    float age = sqrt(0.2038736*h+0.0121)-0.11;
    float f = saturate(age*0.12645);
    float f2 = f*f;
    float source = gsEyeTime.w-age;
    // Undo the contraction, eastward drift and the common large fold in the
    // three sheets. A different depth in the falling stack samples a different
    // lamina, without turning the corrugated mesh normals into vertical noise.
    float across = 1.0-0.245*sin(3.14159265*f)+0.125*f2;
    float x = (q.x-9.0*f2*f-2.35*f*sin(16.0*f+0.075*q.x))/across;
    float depth = q.y-2700.0+42.3*f;
    float bend = sin(0.123*x+2.9*f);
    float2 loose = cfKnots(float2(0.135*x+0.028*depth,0.57*source+0.24*bend));
    loose *= 1.0-smoothstep(1.6,6.2,pixel);
    float u = x + 0.036*depth + (0.27+0.55*f)*loose.x + 0.34*f*bend;
    float px = pixel/across;
    float2 retain = 1.0-smoothstep(float2(0.26,0.14),float2(1.48,0.72),px);
    float2 fold = 0.0, radial = 0.0, streak = 0.0;
    [branch] if (retain.x>0.0)
        fold = cfKnots(float2(0.58*u+15.1,1.87*source+0.43*loose.y))*retain.x;
    [branch] if (retain.y>0.0)
        radial = cfKnots(float2(1.27*u+0.34*fold.y,3.38*source+0.53*loose.x))*retain.y;
    float fine = 1.0-smoothstep(0.059,0.36,px);
    [branch] if (fine>0.0)
        streak = cfKnots(float2(3.54*u+0.58*radial.y,6.78*source+fold.x))*fine;
    // Small lamellae between the real ropes. Keep the temporal bandwidth
    // bounded even where the flight passes within metres of the sheet.
    [branch] if (px<0.062)
    {
        float2 seam = cfKnots(float2(13.5*u+0.78*streak.y+0.16*depth,
                                     8.56*source+0.52*streak.x));
        streak += 0.53*seam*(1.0-smoothstep(0.01,0.062,px));
    }
    float bendPhase = radial.x+0.51*fold.x+0.24*streak.x;
    float cord = 1.0-smoothstep(0.035,0.337+0.38*px,abs(bendPhase));
    float band = (cord-0.26)*retain.y;
    float aeration = 0.48+0.14*loose.y+0.19*fold.x+0.16*radial.y+0.13*streak.x;
    aeration += 0.24*band+0.12*f+0.13*(1.0-smoothstep(0.0,7.0,h));
    float crest = saturate(0.51*band+0.31*fold.x+0.29*radial.y+0.34*streak.y+0.18);
    float fringe = smoothstep(24.0,42.5,abs(x))*smoothstep(0.018,0.26,f);
    float tear = 0.0;
    [branch] if (px<1.64)
        tear = sfField(float3(0.293*q.x,0.28*depth,2.42*source)+loose.x).w
             *(1.0-smoothstep(0.39,1.64,px));
    float fill = 1.0-fringe*saturate(0.69+0.37*tear-0.36*fold.x-0.27*radial.x);
    return float4(saturate(aeration+0.13*tear),crest*crest,fill,
                  0.51*fold.y+0.34*radial.x+0.36*streak.x);
}

// Multiple scattering in aerated water. The longer the fall, the more light
// is shared between strands. At the lip a few unbroken wet ridges catch the sun.
float3 cfMilk(float3 q,float4 braid,float shadow)
{
    float height = smoothstep(549.0,808.0,q.z);
    float exposure = cfOpening(q)*(0.41+0.59*saturate(shadow));
    float f = lerp(0.51,braid.x,0.67+0.33*height);
    float3 sky = max(0.0,gsSky.rgb)*0.698;
    float3 scatter = sky*lerp(float3(0.19,0.29,0.37),float3(1.075,1.12,1.14),f);
    float veil = smoothstep(0.25,0.85,f);
    float3 ray = cfSun()*lerp(float3(0.84,0.95,1.08),float3(1.0,1.14,1.42),veil);
    float lit = (0.004+0.096*veil*veil+0.214*braid.y)*(0.32+0.68*height*height*height);
    // Recirculated light fills the long blue troughs between the bright
    // folds. Conserve the warm sparkle at the exposed, freshly broken lip.
    float3 diffuseReturn = lerp(sky,sky.ggg,0.56)*float3(0.53,0.591,0.431);
    float lip = smoothstep(788.0,842.0,q.z);
    scatter += cfFilm()*diffuseReturn*(1.0+0.29*lip-0.23*braid.y);
    return scatter+ray*(exposure*lit)+sky*(0.28*braid.y);
}

float3 cfWater(float3 shaded,float3 p,float3 n,float3 V,float3 base,float rough,float shadow,int matId)
{
    if (matId!=41 && matId!=29) return shaded;
    float3 q = cfLocal(p);
    // Enclose all three meshes through their submerged ends (z=524.19).
    // The upper reach must also finish fading before leaving these bounds.
    if (any(abs(q-float3(0,2700,720))>float3(85,110,207))) return shaded;
    float pixel = cfPixel(p);
    if (matId==29)
    {
        // The shallow upstream reach feeds the lip at ~5 m/s to the south.
        float reach = 1.0-smoothstep(2723.0,2802.0,q.y);
        float2 uv = float2(q.x,q.y-2700.0+5.12*gsEyeTime.w);
        float2 swirl = cfKnots(uv*float2(0.21,0.077));
        float foam = smoothstep(0.28,0.92,swirl.x+0.42*swirl.y);
        float brim = 1.0-smoothstep(2700.4,2704.0,q.y+1.25*swirl.x);
        float3 deep = base*gsSky.rgb*(1.1+0.34*swirl.y);
        float3 sky = gsSky.rgb*(0.063+0.17*foam+brim*(0.17+0.58*foam));
        float3 feed = deep+sky+shaded*(0.18+0.23*foam);
        float3 green = deep+sky*float3(0.62,0.96,0.57)
                     + shaded*float3(0.088,0.091,0.054)*(1.0+1.61*foam);
        feed = lerp(feed,green,cfFilm()*(1.0-0.71*brim));
        return lerp(shaded,feed,reach);
    }
    float4 braid = cfPlait(q,pixel);
    // Holes expose the next real layer, not a sampled background image.
    float resolve = 1.0-smoothstep(0.38,1.16,pixel);
    clip(braid.z+0.42*(1.0-resolve)-0.111);
    float3 bubbles = cfMilk(q,braid,shadow);
    float3 facet = n+float3(0.29,-0.06,0.144)*braid.w;
    facet *= rsqrt(max(dot(facet,facet),0.00001));
    float facing = saturate(abs(dot(facet,V)));
    float rim = 1.0-facing;
    float fresnel = 0.0204+0.9796*rim*rim*rim*rim*rim;
    // gsWater already traced the refracted bed and reflection. Retain the
    // original sample for the clear lanes, rolling off isolated solar caustics.
    float3 water = max(shaded,0.0);
    water /= 1.0+0.43*water;
    float3 clear = water+base*gsSky.rgb*(0.32+0.29*facing);
    float optical = (0.32+2.58*braid.x+rough*0.33)*(0.24+0.76*braid.z);
    optical += cfFilm()*(0.19+0.27*braid.z)*(1.0-0.44*braid.x);
    float transmit = exp2(-1.442695*optical/(0.76+0.24*facing));
    float3 color = lerp(bubbles,clear,saturate(transmit+0.13*fresnel));
    float highlight = saturate(dot(reflect(-V,facet),gsSun.xyz));
    highlight *= highlight; highlight *= highlight; highlight *= highlight;
    return color+cfSun()*(shadow*highlight*highlight*(0.009+0.051*braid.y));
}

// Prototype 4939. The high western outlets are on a different stratum
// from the low eastern outlets. These are already bent, six ribbons per
// spring with loose spray between them. Only thin the ribbons within their
// original silhouettes. Interstices show the actual shaded lava behind them.
float3 cfSpring(float3 q,float pixel,int matId,out float3 emission)
{
    float lip = q.x<0.0 ? 672.0-0.224*(-q.x-75.0)
                        : 640.0+17.0*smoothstep(76.0,101.0,q.x);
    float age = sqrt(0.203874*max(0.0,lip-q.z)+0.0324);
    float feed = gsEyeTime.w-age;
    float along = q.y-2655.0+2.62*age;
    float2 weak = cfKnots(float2(q.x*0.275+0.057*along,0.72*feed));
    float u = q.x+0.09*along+0.19*weak.y+0.225*sin(2.92*age+0.61*q.x);
    float2 wiggle = cfKnots(float2(u*0.69,2.25*feed));
    float2 stream = cfKnots(float2(1.63*u+0.19*wiggle.x,4.97*feed+0.08*along));
    // Split each narrow outlet into finer wavering threads. Adjacent layers
    // are separated in depth, so a side view keeps their different paths.
    float lane = u*1.39+0.092*wiggle.y+0.067*stream.x+0.11*along;
    float2 jitter = cfKnots(float2(floor(lane)*2.47+11.0,0.135*along));
    float gap = frac(lane)-0.5-0.241*jitter.x;
    float width = (matId==115 ? 0.117 : 0.082)*(1.0+0.43*stream.y+0.27*weak.x);
    float halfPx = clamp(0.64*pixel,0.003,0.2);
    float core = 1.0-smoothstep(max(0.0,width-halfPx),width+halfPx,abs(gap));
    float strand = abs(stream.y+0.39*wiggle.y+0.24*weak.x);
    float split = (1.0-smoothstep(0.013,0.19+halfPx,strand))*smoothstep(-0.51,0.38,weak.y);
    float fine = 1.0-smoothstep(0.32,0.92,pixel);
    float dissolve = smoothstep(0.0,4.2,lip-q.z+1.1*weak.y);
    float foam = max(core*(0.78+0.22*stream.x),0.85*split);
    foam *= (0.56+0.44*dissolve)*smoothstep(-1.42,-0.76,0.67*weak.x+wiggle.x);
    // Filter to the spatial mean when several rivulets share one pixel.
    foam = lerp(0.21+0.07*weak.y,foam,fine);
    clip(foam-0.106*fine);
    float light = cfOpening(q);
    float3 spray = gsSky.rgb*float3(0.74,0.84,0.78)+cfSun()*light*0.076;
    emission = spray*foam*(0.28+foam*0.38);
    return lerp(float3(0.018,0.037,0.051),float3(0.332,0.437,0.474),foam);
}

// A white apron over the original depressed centre and raised 52 x 21 m
// pressure rim, opening into the south-going river. Advect long foam fronts
// separately from short boils. Neither is a disk around the whole basin.
float3 cfPool(float3 q,float3 n,float pixel,out float3 emission)
{
    float2 pos = q.xy-float2(3.0,2656.0);
    float now = gsEyeTime.w;
    float2 eddy = cfKnots(pos*float2(0.066,0.079)+0.29*sin(0.63*now+pos.yx*0.07));
    float2 w = pos+eddy*float2(5.7,7.4);
    w.y += 3.75*sin(q.x*0.148);
    float r = length(w*float2(1.0/52.0,1.0/21.0));
    float crest = q.z-528.0;
    float radius = length(w*float2(0.0127,0.0135));
    float2 tongue = cfKnots(float2(w.x*0.193+0.49*eddy.y,w.y*0.34+now*0.94));
    float boil = sfField(float3(pos.x*0.79+0.62*tongue.x,
                         pos.y*1.09+now*2.41,crest*1.29-now*0.71)).w;
    float grit = 0.0;
    [branch] if (pixel<0.28)
        grit = cfKnots(float2(pos.x*3.89+1.84*boil,pos.y*4.9+now*7.0)).x
             *(1.0-smoothstep(0.05,0.28,pixel));
    float aeration = 1.0-smoothstep(0.27,1.29,radius+0.16*eddy.x+0.091*tongue.y);
    float front = r*16.6-3.48*now+1.8*tongue.x+1.95*boil;
    float wave = sin(front);
    float seam = abs(wave+0.36*grit);
    float threads = (1.0-smoothstep(0.04,0.42,seam))*(1.0-smoothstep(0.7,2.45,pixel));
    float churn = saturate(0.22*crest+0.64*(1.0-abs(n.z)));
    float a = aeration + 0.18*churn+0.18*threads+0.22*tongue.y
            + 0.32*boil+0.103*grit+0.11*wave;
    float foam = smoothstep(0.28,0.753,a)*smoothstep(0.0,0.13,aeration);
    float3 bed = lerp(float3(0.006,0.032,0.042),float3(0.024,0.144,0.152),
                      saturate(0.43+0.37*eddy.y+0.24*tongue.x+0.24*boil));
    float3 milk = float3(0.52,0.691,0.731)*(0.92+0.12*grit+0.25*boil);
    emission = gsSky.rgb*(float3(0.005,0.043,0.056)+
        float3(0.54,0.585,0.611)*foam*(1.0+0.28*boil));
    // Dense, shallow bubbles turn light back towards the sky. Keep the
    // return outside the foam line much lower so the deep channel stays teal.
    emission += cfFilm()*gsSky.rgb*(float3(0.026,0.065,0.047)+
        float3(0.97,0.814,0.526)*foam*(0.9+0.23*churn+0.14*tongue.x));
    return lerp(bed,milk,foam);
}

// Meshes 58-60. These lobes and small beads carry opaque depth in flight,
// unlike their Blender mixture of clear BSDF and scatter. Break the outline
// in 3-D and carry whitewater up the impulse wall before it rolls back.
float3 cfRebound(float3 q,float pixel,int matId,float fraction,out float3 emission)
{
    float3 v = q-float3(3.0,2656.0,528.0);
    float apron = 1.0-smoothstep(34.0,62.0,-v.y);
    float rise = sqrt(0.21*max(0.0,13.0-v.z)+0.14);
    float clock = gsEyeTime.w;
    float2 w = cfKnots(float2(v.x*0.33+v.y*0.13,
                     v.y*0.26+clock*0.78+rise*apron));
    float3 rope = float3(v.x+0.95*w.x,v.y+0.66*w.y,0.27*v.z);
    // Crossfade two independently transported fields, never the clocks.
    // Blending the velocities before advection would shear after a long flight.
    float3 upright = rope-float3(0.0,0.0,clock*1.83);
    float3 downstream = rope+float3(0.0,clock*1.91,0.0);
    float up = 0.0, outflow = 0.0;
    [branch] if (apron>0.0) up = sfField(upright).w;
    [branch] if (apron<1.0) outflow = sfField(downstream).w;
    float plume = lerp(outflow,up,apron);
    float3 detail = float3(3.1,11.2,0.78*clock)+plume;
    float scatter = 0.0;
    [branch] if (pixel<0.51)
    {
        [branch] if (apron>0.0) up = sfField(upright*2.31+detail).w;
        [branch] if (apron<1.0) outflow = sfField(downstream*2.31+detail).w;
        scatter = lerp(outflow,up,apron)*(1.0-smoothstep(0.094,0.51,pixel));
    }
    float shape = plume+0.63*scatter+0.31*w.y;
    float wet = saturate(0.56+0.72*shape);
    float elevation = smoothstep(0.3,15.4,v.z);
    float froth = smoothstep(-0.53,0.58,shape);
    float keep = (matId>=42 ? 0.46 : lerp(0.09,0.43,apron))-0.39*elevation;
    clip(shape+keep+0.68*smoothstep(0.43,1.6,pixel)+1.54*(1.0-fraction));
    float3 rgb = lerp(float3(0.121,0.236,0.283),float3(0.52,0.66,0.69),froth);
    emission = gsSky.rgb*float3(0.35,0.4,0.43)*(0.39+0.57*wet)
             + cfSun()*(0.049*cfOpening(q)*wet*wet);
    emission += cfFilm()*gsSky.rgb*float3(0.53,0.466,0.263)
              * (0.58+0.32*apron+0.14*w.y+0.15*wet);
    return rgb*(0.79+0.28*apron);
}

float3 cfBasalt(float3 color,float3 q,float3 n,float pixel,int matId,out float3 emission)
{
    float3 v = q-float3(0.0,2670.0,676.0);
    float layer = q.z+0.118*q.x;
    float3 chart = float3(v.x+0.068*v.z,v.y,v.z+0.187*v.x);
    float joint = sfField(chart*float3(0.086,0.093,0.44)).w;
    float drip = sfField(v*float3(0.22,0.17,0.026)+0.13*joint).w;
    float scale = 1.0-smoothstep(0.42,1.8,pixel);
    float grain = 0.0;
    [branch] if (scale>0.0)
        grain = scale*sfField(chart*float3(1.13,0.88,1.67)+0.34*joint).w;
    float splash = 1.0-smoothstep(655.0,722.0,layer+36.0*drip);
    float ledge = smoothstep(0.25,0.87,n.z+0.34*joint+0.17*grain);
    float seeps = smoothstep(-0.22,0.48,drip+0.24*joint);
    float radius = length(v.xy*float2(0.0065,0.009));
    float contact = 1.0-smoothstep(0.64,1.65,radius);
    float wet = saturate((0.3+0.7*seeps)*(splash+0.42*contact)+
                          0.54*(1.0-smoothstep(527.0,545.0,q.z)));
    float mineral = clamp(1.13+0.76*joint+0.27*grain-0.16*abs(drip),0.43,1.79);
    float3 rock = color*mineral*lerp(float3(1.05,1.063,1.05),float3(0.46,0.61,0.68),wet);
    float growth = ledge*smoothstep(-0.32,0.31,drip+0.41*grain)*saturate(1.0-0.59*wet);
    float3 moss = float3(0.087,0.115,0.037)*(1.0+0.42*joint+0.36*grain);
    rock = lerp(rock,moss,growth*0.87);
    // Only the broad sky reflection of the thin film goes into the auxiliary
    // term. Keep direct sunlight and cast shadows with the native rock BRDF.
    float3 eye = cfLocal(gsEyeTime.xyz)-q;
    float glancing = 1.0-saturate(abs(dot(n,eye))*rsqrt(max(dot(eye,eye),0.001)));
    float damp = (matId==34 ? 1.0 : 0.62)*wet;
    float zone = (1.0-smoothstep(162.0,239.0,abs(q.x)))
                *(1.0-smoothstep(96.0,177.0,abs(v.y)))
                *(1.0-smoothstep(861.0,951.0,q.z))*smoothstep(491.0,521.0,q.z);
    if (matId!=34) zone*=contact;
    emission = gsSky.rgb*(zone*damp*(0.003+0.072*glancing*glancing)*seeps);
    // Broad sky return from droplets on shaded lava, strongest where a
    // broken face looks up into the gorge. Preserve dark undercuts.
    float wash = (0.034+0.015*seeps+0.011*growth)*smoothstep(-0.85,0.07,n.z);
    emission += cfFilm()*gsSky.rgb*(zone*wash*(matId==34 ? 1.0 : 0.28));
    return lerp(color,rock,zone);
}

float3 cfSurface(float3 color,float3 p,float3 n,int matId,out float3 emission)
{
    emission = 0.0;
    bool rock = (matId==34 || matId==31 || matId==32 || matId==36 || matId==37 || matId==1);
    bool water = (matId==30 || (matId>=38 && matId<=44 && matId!=41));
    bool outlet = (matId==115 || matId==116);
    if (!rock && !water && !outlet) return color;
    float3 q = cfLocal(p);
    if (any(abs(q-float3(0,2670,721))>float3(240,190,231))) return color;
    float px = cfPixel(p);
    [branch] if (rock)
        return cfBasalt(color,q,n,px,matId,emission);
    [branch] if (outlet)
        return cfSpring(q,px,matId,emission);
    [branch] if (matId==30)
    {
        float extent = smoothstep(2490.0,2540.0,q.y);
        float3 pond = cfPool(q,n,px,emission);
        emission *= extent;
        return lerp(color,pond,extent);
    }
    // The same three spray materials occur on falling and rising water.
    // Blend over an uneven impact band instead of cutting the ropes at a Z plane.
    float kick = 0.95*sin(q.x*0.45)+1.69*sin(q.y*0.61-0.25*q.x);
    float impact = matId>=42 ? 1.0 : 1.0-smoothstep(540.0,555.0,q.z+kick);
    float3 foamLight = 0.0;
    float3 foam = 0.0;
    [branch] if (impact>0.0)
    {
        foam = cfRebound(q,px,matId,impact,foamLight);
        emission = foamLight;
        if (impact>=1.0) return foam;
    }
    float4 braid = cfPlait(q,px);
    // The 519 ballistic ropes include disintegrating jets in front of the
    // continuous film. Break their coverage first, especially at the flanks.
    float little = (matId-38)*0.5;
    float scatter = 0.17*little+0.24*(1.0-braid.z);
    clip(braid.x+0.23*braid.z-scatter-0.245+0.36*smoothstep(0.53,1.8,px)+0.8*impact);
    float3 skyLight = cfMilk(q,braid,0.44);
    emission = lerp(skyLight*(0.47+0.061*little+0.128*cfFilm()),foamLight,impact);
    float3 pale = float3(0.11,0.131,0.151)*(0.48+1.03*braid.x+0.74*braid.y);
    return lerp(pale,foam,impact);
}

// Optical column and first moment of a compact, feathered spray lobe.
// Transform the *clipped* line segment to a unit sphere. Analytically
// integrate (1-r^2)^2 between its two roots, including an eye inside the
// volume or a receiver partway through it. No ray-step jitter or slice bands.
float2 cfChord(float3 start,float3 dir,float span,float3 centre,float3 radii,float sigma)
{
    float3 o = (start-centre)/radii;
    float3 d = dir/radii;
    float invLen = rsqrt(max(dot(d,d),1.e-12));
    float3 axis = d*invLen;
    float toCore = -dot(o,axis);
    float3 off = o+axis*toCore;
    float k = saturate(1.0-dot(off,off));
    float halfChord = sqrt(k);
    float a = max(-halfChord,-toCore);
    float b = min(halfChord,span/invLen-toCore);
    float m = 0.5*(b+a);
    float h = max(0.0,0.5*(b-a));
    float r = k-m*m;
    float h2 = h*h;
    float norm = (2.0*sigma)*h*invLen;
    float mass = norm*max(0.0,r*r+h2*((4.0*m*m-2.0*r)/3.0+0.2*h2));
    float shift = norm*4.0*m*h2*(h2*0.2-r/3.0);
    return float2(mass,clamp(((toCore+m)*mass+shift)*invLen,0.0,mass*span));
}

float3 cfMist(float3 lit,float3 eye,float3 p)
{
    // A finite segment, even for a sky sample. An opaque tree or the front
    // water film truncates the column. Only the small gorge reaches the lobes.
    float3 o = cfLocal(eye);
    float3 endP = cfLocal(p);
    float3 low = float3(-137.0,2571.0,452.0);
    float3 high = float3(137.0,2720.0,889.0);
    if (any(max(o,endP)<low) || any(min(o,endP)>high)) return lit;
    float3 delta = p-eye;
    float3 inv = (step(0.0,delta)*2.0-1.0)/max(0.00001,abs(delta));
    float3 a = (low-o)*inv, b = (high-o)*inv;
    float3 lo = min(a,b), hi = max(a,b);
    float first = max(max(lo.x,lo.y),max(0.0,lo.z));
    float last = min(min(hi.x,hi.y),min(1.0,hi.z));
    if (last<=first) return lit;
    float3 start = o+first*delta;
    float len = sqrt(max(0.000001,dot(delta,delta)));
    float span = (last-first)*len;
    float3 dir = delta/len;
    float z1 = start.z+span*dir.z;
    float bottom = min(start.z,z1), top = max(start.z,z1);

    // 04.g0 prototypes 66/67, edge spray in grazing light, and 68, entrained
    // spray. Sigma below is the peak from cascade.py, before the noise ramp.
    float2 drift = cfChord(start,dir,span,float3(0,2645,608),float3(136,73,155),0.009);
    float2 fringe = 0.0;
    [branch] if (top>564.0)
    {
        fringe  = cfChord(start,dir,span,float3(-38,2647,713),float3(42,51,149),0.0048);
        fringe += cfChord(start,dir,span,float3(47,2665,762),float3(32,54,126),0.0065);
    }
    float2 impact = 0.0;
    [branch] if (bottom<579.0 && top>501.0)
    {
        // Prototypes 61..65. Their separate radii are important for parallax
        // from behind the fall and from either bank of the lower river.
        impact  = cfChord(start,dir,span,float3(-43,2642.71,540.08),float3(48.79,31.96,38.57),0.04151);
        impact += cfChord(start,dir,span,float3(-22,2646.80,537.83),float3(46.51,38.65,30.88),0.02525);
        impact += cfChord(start,dir,span,float3(-1,2636.23,540.67),float3(40.16,28.60,32.46),0.03357);
        impact += cfChord(start,dir,span,float3(20,2641.28,540.39),float3(35.79,37.52,36.03),0.03587);
        impact += cfChord(start,dir,span,float3(41,2636.19,537.17),float3(39.09,37.54,21.42),0.04073);
    }
    float2 sum = drift+fringe+impact;
    if (sum.x<0.00008) return lit;
    float3 q = start+dir*(sum.y/sum.x);
    float rebound = impact.x/sum.x;
    float rim = fringe.x/sum.x;
    // Condensation sampled at the optical centroid, transported down the
    // falls and up out of the impact zone. Advection is world-continuous:
    // no blending of velocities multiplied by absolute simulation time.
    float3 v = q-float3(0.0,2645.0,608.0);
    float t = gsEyeTime.w;
    float3 cloud = v*float3(0.046,0.039,0.024)+float3(0.031,0.043,0.108)*t;
    float roll = sfField(cloud).w;
    float fine = sfField(cloud*2.93+0.62*roll+float3(3.1,0.21*t,1.36)).w;
    float density = clamp(0.465+0.312*roll+0.178*fine,0.15,0.86);
    float lowDensity = 0.0;
    [branch] if (impact.x>0.00001)
    {
        float3 foot = start+dir*(impact.y/impact.x);
        float3 churn = (foot-float3(3,2641,537))*float3(0.115,0.12,0.158)
                     + float3(0.101,0.186,-0.57)*t;
        float up = sfField(churn).w;
        float droplets = sfField(churn*3.9+0.67*up).w;
        lowDensity = clamp(0.49+0.341*up+0.18*droplets,0.18,0.84);
    }
    float optical = (drift.x+1.01*fringe.x)*density+impact.x*lowDensity;
    optical += cfFilm()*((0.21*drift.x+0.38*fringe.x)*density+0.26*impact.x*lowDensity);
    float transmission = exp2(-1.442695*optical);

    // Henyey-Greenstein phase g=.19, as in the original scatter material.
    // The basin is sky-lit and blue. Only the exposed airborne curtain
    // receives the warm direct component. Stop here in linear radiance.
    float k = 1.0361-0.38*clamp(dot(dir,gsSun.xyz),-1.0,1.0);
    float phase = 0.9639*rsqrt(k*k*k);
    float highMist = smoothstep(575.0,715.0,q.z);
    float access = saturate(cfOpening(q)+0.13*rim+0.11*roll);
    float open = smoothstep(521.0,656.0,q.z)*(0.17+0.83*access);
    float3 bounce = lerp(float3(0.687,0.748,0.776),float3(0.431,0.448,0.457),highMist);
    bounce += cfFilm()*lerp(float3(0.474,0.412,0.195),float3(0.407,0.362,0.205),highMist);
    float3 sun = cfSun()*(phase*open*(1.0-0.81*rebound));
    float3 spray = max(gsSky.rgb,0.0)*bounce
                 + sun*lerp(float3(0.055,0.052,0.047),float3(0.125,0.083,0.056),highMist);
    spray += cfFilm()*sun*lerp(float3(0.023,0.035,0.043),float3(0.037,0.068,0.073),highMist);
    return lerp(spray,lit,transmission);
}

#endif
