#ifndef sfSurfaceIncluded
#define sfSurfaceIncluded

// Local lengths in metres. Albedo is linear and contains no lighting or view tint.
// A tetrahedral gradient field needs four lattice sites. Return the analytic slope
// in lattice axes as well as the value so relief does not depend on pixel spacing.
uint sfKey(uint3 cell)
{
    return cell.x * 0x8da6b343u + cell.y * 0xd8163841u + cell.z * 0xcb1ab31fu;
}

float4 sfField(float3 p)
{
    float3 cell = floor(p + dot(p, float3(1.0/3.0, 1.0/3.0, 1.0/3.0)));
    float3 a = p - cell + dot(cell, float3(1.0/6.0, 1.0/6.0, 1.0/6.0));
    // Consistent tie order for exact planes and degenerate UV axes.
    float3 order = float3(a.x >= a.y, a.y >= a.z, a.z > a.x);
    float3 i = min(order, 1.0 - order.zxy);
    float3 j = max(order, 1.0 - order.zxy);
    float3 b = a - i + (1.0/6.0);
    float3 c = a - j + (1.0/3.0);
    float3 d = a - 0.5;

    uint4 h = sfKey(asuint((int3)cell)) +
              uint4(0u, sfKey((uint3)i), sfKey((uint3)j), sfKey(uint3(1u,1u,1u)));
    h ^= h >> 16u;
    h *= 0x7feb352du;
    h ^= h >> 15u;
    h *= 0x846ca68bu;
    h ^= h >> 16u;
    float4 gx = float4(h & 1023u) * (2.0/1023.0) - 1.0;
    float4 gy = float4((h >> 10u) & 1023u) * (2.0/1023.0) - 1.0;
    float4 gz = float4(h >> 22u) * (2.0/1023.0) - 1.0;
    float4 X = float4(a.x,b.x,c.x,d.x);
    float4 Y = float4(a.y,b.y,c.y,d.y);
    float4 Z = float4(a.z,b.z,c.z,d.z);
    float4 r = max(0.0, 0.5 - (X*X + Y*Y + Z*Z));
    float4 inner = X*gx + Y*gy + Z*gz;
    float4 r2 = r*r;
    float4 w = r2*r2;
    float4 k = (-8.0 * r2 * r) * inner;
    return 68.0 * float4(dot(w,gx)+dot(k,X), dot(w,gy)+dot(k,Y),
                         dot(w,gz)+dot(k,Z), dot(w,inner));
}

// Surface gradient reconstructed from the metric chart's two directional slopes.
// Works on rotated/mirrored assets, on the world terrain and on authored wood UVs.
// The regularizer limits amplification at a grazing angle or a collapsed triangle.
float3 sfPerturb(float3 n, float3 dx, float3 dy, float2 dh)
{
    float3 rx = cross(dy,n);
    float3 ry = cross(n,dx);
    float det = dot(dx,rx);
    float floorDet = max(1e-16, 0.0008 * (dot(dx,dx) + dot(dy,dy)));
    float3 g = (rx*dh.x + ry*dh.y) * ((det < 0.0 ? -1.0 : 1.0) / max(abs(det),floorDet));
    g *= rsqrt(1.0 + 5.0*dot(g,g));
    return normalize(n - g);
}

float sfLum(float3 rgb)
{
    return dot(rgb,float3(0.2126,0.7152,0.0722));
}

GShade gsSurface(GMaterial m, float3 world, float3 local, float3 n, float2 uv, float seed, float distanceM)
{
    // All raster derivatives precede material and LOD branches. No screen-space
    // randomness, temporal phase or finite differences across neighbouring objects.
    float3 wx=ddx(world), wy=ddy(world);
    float3 lx=ddx(local), ly=ddy(local);
    float2 ux=ddx(uv),    uy=ddy(uv);
    float3 nx=ddx(n),     ny=ddy(n);

    int kind=(int)(m.misc.x+0.5);
    float coat=saturate(m.misc.w);
    float power=saturate(m.misc.z);
    GShade s=(GShade)0;
    s.color=saturate(m.base.rgb);
    s.normal=n;
    s.roughness=clamp(m.tint.w,0.045,1.0);
    s.metallic=saturate(m.emission.w);
    s.ao=1.0;
    if (kind>=11 && kind<=15) return s;

    bool timber=(kind==1), lime=(kind==2), rock=(kind==3), tile=(kind==4);
    bool metal=(kind==5), paper=(kind==6), bark=(kind==7);
    bool leaf=(kind==8), petal=(kind==9), ground=(kind==10);
    bool frozen=(kind==16), snow=(kind==17);
    bool flora=leaf||petal, fibre=timber||bark;
    bool earth=rock||ground;
    bool fixedChart=ground||snow;
    float id=fixedChart ? 0.5 : saturate(seed);
    float3 other=saturate(m.tint.rgb);
    // Preserve paint and ink in highly contrasting palettes. An empty secondary
    // swatch is common on single-colour imports.
    float3 delta=clamp(other-s.color,-0.64*s.color,0.085+0.64*s.color);
    delta*=saturate(128.0*sfLum(other));
    // Strength also includes the contrast of an extracted colour ramp. Cap its
    // effect on cased walls and pale fibres independently from weathered stone.
    power=min(power,lime ? 0.115 : (paper||petal ? 0.21 : (metal||tile ? 0.27 : 0.53)));
    if (lime) delta*=0.23;
    float emphasis=power*(1.0-coat*0.43);
    float tone=flora ? 0.58 : (fibre ? 0.36 : 0.12);
    s.color+=delta*(emphasis*(tone+0.21*(id-0.5)));
    s.color*=1.0+emphasis*(id-0.5)*(flora ? 0.46 : (tile ? 0.23 : 0.095));
    if (lime)
    {
        float l=sfLum(s.color);
        // A chalky highlight only on already light, weakly pigmented walls.
        float chroma=max(s.color.r,max(s.color.g,s.color.b))-min(s.color.r,min(s.color.g,s.color.b));
        float chalk=smoothstep(0.30,0.65,l)*(1.0-smoothstep(0.13,0.35,chroma));
        s.color=lerp(s.color,l*float3(1.015,1.0,0.974),0.52*chalk*saturate(power*15.0));
    }
    s.color=saturate(s.color);

    // A small normal-variance term damps sub-pixel glints on fittings and glazed tiles.
    float variance=min(0.18,0.085*(dot(nx,nx)+dot(ny,ny)));
    float dryR=lerp(s.roughness,min(s.roughness,0.225),coat*0.40);
    s.roughness=sqrt(saturate(dryR*dryR+variance));
    float quality=clamp(gsQuality.x,0.0,2.0);
    float reach=ground ? 2300.0 : (rock||snow ? 710.0 : (tile||bark ? 270.0 : 132.0));
    float fade=1.0-smoothstep(0.56*reach,reach,max(0.0,distanceM));
    if (fade*power<=0.00001 || (kind==0 && power<0.04)) return s;

    // A stationary solid chart for natural ground; rest space for moving instances.
    bool useWorld=fixedChart || dot(lx,lx)+dot(ly,ly)<1e-18;
    float3 p=useWorld ? world : local;
    float3 px=useWorld ? wx : lx;
    float3 py=useWorld ? wy : ly;
    float uvArea=abs(ux.x*uy.y-ux.y*uy.x);
    bool hasUV=uvArea>1e-14;
    bool lumberUV=timber && hasUV;
    // Batched timber exports use V along the board, with the original U/V spans
    // about 0.6 m and 1.6 m. Unwrapped fibres stay on the object as it moves.
    if (lumberUV)
    {
        p=float3(uv.x*0.612,0.0,uv.y*1.60);
        px=float3(ux.x*0.612,0.0,ux.y*1.60);
        py=float3(uy.x*0.612,0.0,uy.y*1.60);
    }
    else if (timber)
    {
        float3 face=cross(px,py);
        if (face.z*face.z>0.72*dot(face,face))
        {
            p=p.yzx; px=px.yzx; py=py.yzx;
        }
    }
    // Compressed longitudinal coordinates form grain without selecting a new
    // projection on each face of bark, lacquered posts or a cylindrical trunk.
    float along=timber ? 0.085 : (bark ? 0.213 : (paper ? 0.56 : (tile ? 0.72 : 1.0)));
    p.z*=along; px.z*=along; py.z*=along;

    // The asset's lowest frequency can refer to the broad finish rather than
    // the grain. Keep the detail pitch physically plausible even on those inputs.
    float density=clamp(m.misc.y,1.05,9.0);
    if (fibre || flora || metal) density=clamp(m.misc.y,3.7,13.0);
    if (lime) density=clamp(m.misc.y,1.9,4.6);
    if (paper) density=clamp(m.misc.y,18.0,42.0);
    if (ground) density=clamp(m.misc.y,0.39,3.3);
    float3 rates=float3(0.71,4.55,29.8);
    if (fibre) rates=timber ? float3(0.88,5.34,29.1) : float3(0.63,3.24,16.8);
    if (lime) rates=float3(0.59,9.75,69.0);
    if (rock) rates=float3(0.52,3.20,22.7);
    if (metal) rates=float3(0.57,3.35,19.4);
    if (paper) rates=float3(0.255,2.47,9.72);
    if (flora) rates=float3(0.21,3.53,21.8);
    if (ground) rates=float3(0.239,2.21,27.3);
    if (snow) rates=float3(0.29,3.76,40.5);
    float3 freq=min(density*rates,float3(16.0,86.0,315.0));

    float worldSize=max(abs(p.x),max(abs(p.y),abs(p.z)));
    float pixel=max(sqrt(dot(px,px)+dot(py,py)),worldSize*3.58e-7);
    float3 cycles=pixel*freq;
    float3 keep=1.0-smoothstep(0.105,0.47,cycles);
    // Transition continuously as the host changes quality or the footprint stretches.
    keep.z*=0.46+0.27*quality;
    if (keep.x<=0.0) return s;
    float3 offset=frac((id+0.173)*float3(19.419,43.531,29.677))*28.0;
    float4 big=sfField(p*freq.x+offset)*keep.x;
    float4 med=0.0, grain=0.0;
    [branch] if (keep.y>0.0)
        med=sfField(p*freq.y+offset.zxy+float3(4.81,11.395,7.61))*keep.y;
    [branch] if (keep.z>0.0)
        grain=sfField(p*freq.z+offset.yzx+float3(17.113,2.79,8.154))*keep.z;

    // .xyz of each octave is the slope of a relief of height 1/frequency.
    float3 f=float3(big.w,med.w,grain.w);
    float3 slope=0;
    float v=0.0,rough=0.0,occlusion=0.0;
    float3 pigment=0.0;
    float2 extra=0.0;

    [branch] if (fibre)
    {
        // Uneven spring wood, narrow darker late wood. Integrate each ring using
        // its warped phase gradient. The sharper harmonics disappear first.
        v=dot(f,float3(0.54,0.69,0.39));
        slope=0.030*big.xyz+0.073*med.xyz+0.091*grain.xyz;
        rough=-0.21*f.y+0.14*f.z;
        if (timber)
        {
            float2 radius=p.xy+float2(0.117+id*0.316,-0.257+id*0.522);
            float r=sqrt(dot(radius,radius)+0.00006);
            float3 across=lumberUV ? float3(1.0,0.0,0.0) : float3(radius/r,0.0);
            float rate=1.47*freq.y;
            float phase=(lumberUV ? p.x : r)*rate+1.12*f.x+0.162*f.y+id;
            float3 grad=rate*across+1.12*freq.x*big.xyz+0.162*freq.y*med.xyz;
            float2 dp=float2(dot(grad,px),dot(grad,py));
            float visible=keep.y*(1.0-smoothstep(0.125,0.47,length(dp)));
            float sn,cs;
            sincos(frac(phase)*6.28318531,sn,cs);
            float band=0.5+0.5*cs;
            float late=lerp(0.36*cs,band*band*band-0.3125,visible)*visible;
            v-=1.03*late;
            slope+=0.058*sn*visible*(grad/rate);
            rough+=0.17*late;
            pigment=float3(0.063,0.011,-0.039)*f.x;
        }
        else
        {
            // Fibrous bark splits, with the same vertical orientation all around a trunk.
            float valley=f.y+0.24*f.z+0.25*f.x;
            float open=keep.y*(1.0-smoothstep(0.05,0.29,cycles.y));
            float cut=(1.0-smoothstep(0.0,0.171,abs(valley)))*open;
            float broken=smoothstep(-0.32,0.28,f.x-0.19*f.z);
            v=0.58*f.x+0.37*f.z+0.48*abs(f.y)-0.42*cut-0.82*cut*broken;
            slope=0.103*big.xyz+0.184*grain.xyz+
                  (0.11+0.19*cut)*clamp(valley*10.0,-1.0,1.0)*med.xyz;
            occlusion=(0.16+0.48*broken)*cut;
            rough+=0.22*cut;
        }
    }
    else [branch] if (earth || tile)
    {
        // Cut stone keeps long mineral faces. Veins terminate inside a face;
        // neither edges nor cement courses are imposed on the authored tile mesh.
        float erosion=f.y+0.31*f.x;
        float seam=erosion+0.105*f.z;
        float fineGate=keep.y*(1.0-smoothstep(0.027,0.17,cycles.y));
        float pockets=smoothstep(-0.08,0.44,-f.x+0.28*f.z);
        float fracture=(1.0-smoothstep(0.006,0.089,abs(seam)))*fineGate*pockets;
        float3 cleave=med.xyz*clamp(seam*18.0,-1.0,1.0);
        if (tile)
        {
            v=dot(f,float3(0.29,0.57,0.39))-0.28*fracture;
            rough=0.23*f.y+0.16*f.z+0.16*fracture;
            slope=0.036*big.xyz+0.072*med.xyz+0.084*grain.xyz;
            occlusion=0.18*fracture;
        }
        else
        {
            v=dot(f,float3(0.78,0.64,0.59))-0.88*fracture;
            slope=0.096*big.xyz+0.158*med.xyz+0.172*grain.xyz+
                  0.285*fracture*cleave;
            rough=-0.27*f.y+0.18*f.z+0.31*fracture;
            occlusion=0.52*fracture+0.25*max(-0.85*erosion,0.0);
            // Earthy, localised growth on sheltered shoulders. Green-bearing
            // input palettes favour a broader carpet, with sparse iron stains on rock.
            float3 swatch=s.color+0.62*other;
            float green=saturate((1.23*swatch.g-swatch.r-0.15*swatch.b) /
                                 (sfLum(swatch)+0.035));
            float upward=saturate(n.z*0.95+0.08);
            float damp=saturate(gsGust.z);
            float bed=0.74*f.x+0.28*f.y+0.17*f.z+0.25*upward+0.18*green;
            float moss=smoothstep(0.26,0.51,bed)*keep.x*(0.18+0.82*green)*
                       (0.16+0.84*upward);
            float oxide=smoothstep(0.32,0.57,f.x-0.42*f.y)*keep.x*(1.0-green);
            pigment=oxide*float3(0.32,0.022,-0.21)+moss*float3(-0.64,0.23,-1.01);
            rough+=0.32*moss;
            slope+=moss*0.19*grain.xyz;
            if (ground)
            {
                v+=0.44*f.x+0.26*f.z;
                slope+=0.09*grain.xyz;
            }
            // Break up the moisture film, keeping the general wet response in the broad LOD.
            float film=damp*(0.47+0.46*upward)*saturate(0.35-1.22*f.y)*(1.0-moss);
            rough-=0.49*film*keep.x;
            v-=0.41*film*keep.x;
        }
    }
    else [branch] if (flora)
    {
        // The same family includes needle sprays and low moss. Only a readable
        // authored leaf or petal chart picks up a central fold.
        v=dot(f,float3(1.04,0.67,0.44));
        slope=0.063*big.xyz+0.108*med.xyz+0.089*grain.xyz;
        rough=0.21*f.y+0.13*f.z;
        float uvPixel=sqrt(dot(ux,ux)+dot(uy,uy));
        float readable=(hasUV ? 1.0 : 0.0)*(1.0-smoothstep(0.022,0.127,uvPixel))*keep.x;
        float t=saturate(uv.y);
        float blade=readable*saturate(min(uv.x,1.0-uv.x)*9.0)*
                     saturate(min(t,1.0-t)*9.0);
        float drift=0.5+0.038*(id-0.5)*(4.0*t*(1.0-t));
        float q=uv.x-drift;
        float radius=(petal ? 0.058 : 0.018)+0.54*uvPixel;
        float rib=blade*(1.0-smoothstep(0.0,radius,abs(q)));
        float tip=(t-0.5)*blade;
        extra=-float2(ux.x,uy.x)*rib*clamp(q/radius,-1.0,1.0)*0.0075;
        if (leaf)
        {
            // Preserve the species palette, including bronze, maple and red grass.
            v+=0.76*tip+0.87*rib;
            pigment=float3(0.47,0.18,-0.24)*(f.x+0.52*f.y+tip);
            rough-=0.17*rib;
            occlusion=0.19*max(-f.x,0.0);
        }
        else
        {
            // Pigment gathers towards the base of each petal. Cool silk at the rim.
            float blush=0.78*tip+0.47*f.y+0.32*f.x;
            pigment=float3(-0.20,0.98,0.46)*blush;
            v=0.41*v+0.33*rib+0.22*tip;
            slope*=0.54;
        }
    }
    else if (lime || paper)
    {
        // Fine calcite, trowel pressure and washi fibres. Low-frequency
        // modulation on light plaster is deliberately much weaker than the tooth.
        v=dot(f,lime ? float3(0.115,0.235,0.58) : float3(0.28,0.37,0.60));
        slope=0.013*big.xyz+0.108*med.xyz+0.365*grain.xyz;
        rough=0.19*f.y+0.37*f.z;
        if (paper)
        {
            float3 warp=float3(0.78,-0.62,0.20);
            float rate=0.75*freq.z;
            float phase=dot(warp,p)*rate+0.78*f.y+id;
            float3 g=rate*warp+0.78*freq.y*med.xyz;
            float2 dp=float2(dot(g,px),dot(g,py));
            float w=keep.z*(1.0-smoothstep(0.093,0.41,length(dp)));
            float sn,cs;
            sincos(6.28318531*frac(phase),sn,cs);
            v+=0.156*sn*w;
            slope+=0.093*cs*w*warp;
        }
    }
    else if (metal)
    {
        // Wear is mostly gloss variation. Never paint white highlights on metal.
        v=dot(f,float3(0.135,0.33,0.27));
        slope=0.014*big.xyz+0.065*med.xyz+0.12*grain.xyz;
        rough=0.73*f.x+0.52*f.y+0.33*f.z;
        pigment=float3(0.21,0.036,-0.10)*f.y;
    }
    else
    {
        // A quieter profile for ceramics, and a distinct grain for ice and snow.
        v=dot(f,float3(0.21,0.28,0.48));
        slope=0.035*big.xyz+0.093*med.xyz+0.123*grain.xyz;
        rough=0.14*f.x+0.34*f.y+0.19*f.z;
        if (frozen)
        {
            float bloom=smoothstep(0.23,0.51,f.x+0.22*f.z)*keep.x;
            pigment=bloom*float3(0.44,0.21,0.17);
            rough+=0.38*bloom;
        }
        if (snow)
        {
            slope+=0.23*grain.xyz;
            v+=0.19*f.y+0.24*f.z;
        }
    }

    float amount=emphasis*fade;
    float3 painted=s.color*(1.0+amount*(v+pigment));
    s.color=saturate(painted+delta*(amount*(0.67*f.x+0.33*f.y)));
    s.ao=saturate(1.0-amount*occlusion);
    s.roughness=clamp(s.roughness+amount*rough,0.045,1.0);
    float2 dh=float2(dot(slope,px),dot(slope,py))+extra;
    s.normal=sfPerturb(n,wx,wy,dh*amount);
    return s;
}
#endif
