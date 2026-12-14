#ifndef GS_AIR_HLSLI
#define GS_AIR_HLSLI

// Z-up, metres, linear radiance. Both paths use the same asymptotic horizon.
// The host owns exposure, the final display transform and all surface lighting.
float airY(float3 c)
{
    return dot(c, float3(0.2126, 0.7152, 0.0722));
}

float3 airSunLight()
{
    float sunUp = smoothstep(-0.125, 0.075, gsSun.z);
    return max(gsSunColor.rgb, 0.0) * (max(gsSun.w, 0.0) * sunUp * (1.0 - saturate(gsGust.w)));
}

float3 airHorizon(float3 ambient, float3 sun, float facing, float cover)
{
    // Broad forward lobe. Preserve coloured skylight in dim, enclosed realms.
    float f = saturate(0.5 + 0.5 * facing);
    f *= f;
    float low = saturate(1.0 - 2.3 * gsSun.z);
    float3 warm = lerp(float3(1.04, 1.0, 0.938), float3(1.46, 0.856, 0.62), low * low);
    float neutral = 0.67 - 0.43 * saturate(gsGust.w);
    float3 mist = ambient * 1.58 + (airY(ambient) - ambient) * neutral;
    return mist + sun * warm * ((0.032 + 0.062 * f * f) * (1.0 - 0.66 * cover));
}

float airDirect(float cover)
{
    return (1.0 - 0.93 * cover) * smoothstep(-0.016, 0.034, gsSun.z);
}

float airGlare(float d2)
{
    return 0.103 / (1.0 + 18.0 * d2) + 0.191 / (1.0 + 329.0 * d2);
}

// Four adjacent lattice vertices. Integer hashes do not depend on trigonometric
// range reduction or on the frame number. Signed cells also work west of x=0.
float4 airLattice(float2 cell)
{
    uint2 k = asuint(int2(cell));
    uint seed = k.x * 0x8da6b343u + k.y * 0xd8163841u;
    uint4 h = seed + uint4(0u, 0x8da6b343u, 0xd8163841u, 0x65bceb84u);
    h = (h ^ (h >> 16)) * 0x7feb352du;
    return float4(h >> 8) * (1.0 / 16777216.0);
}

float airValue(float2 p)
{
    float4 v = airLattice(floor(p));
    float2 t = frac(p);
    float2 s = t * t * (3.0 - 2.0 * t);
    float2 row = lerp(v.xz, v.yw, s.x);
    return lerp(row.x, row.y, s.y);
}

// Value and its two analytic partials. The cloud lighting reuses these slopes.
float3 airField(float2 p)
{
    float4 v = airLattice(floor(p));
    float2 t = frac(p);
    float2 s = t * t * (3.0 - 2.0 * t);
    float2 d = v.yz - v.xx;
    float twist = v.w - v.z - d.x;
    float value = v.x + dot(s, d) + twist * s.x * s.y;
    return float3(value, (d + twist * s.yx) * (6.0 * t * (1.0 - t)));
}

float2 airTurn(float2 v)
{
    return float2(0.8 * v.x - 0.6 * v.y, 0.6 * v.x + 0.8 * v.y);
}

// Finite vertical transition around a cloud deck. Both the projected travel
// and the horizon mask stay continuous during climbs, dives and level flight.
// Returns distance along the view, visibility, and the ground footprint in m.
float3 airDeck(float z, float level, float halfDepth)
{
    float dh = level - gsEyeTime.z;
    float inv = rsqrt(z * z + 0.0025);
    float toward = dh * z * inv;
    float rangeM = sqrt(dh * dh + halfDepth * halfDepth) * inv;
    float visible = smoothstep(-halfDepth, halfDepth, toward);
    visible *= smoothstep(0.016, 0.127, abs(z));
    float footprint = rangeM * inv * max(gsDim.w, 0.00001);
    return float3(rangeM, visible, footprint);
}

// RGB carries the scattered sky. A carries the unattenuated solar contribution.
float4 airCirrus(float4 sky, float3 ray, float3 ambient, float3 sun, float cover)
{
    float3 deck = airDeck(ray.z, 6720.0, 570.0);
    float fade = deck.y * saturate(1.0 - deck.x / 102000.0);
    [branch] if (fade >= 0.001)
    {
        float2 worldXY = gsEyeTime.xy + ray.xy * deck.x;
        float2 q = airTurn(worldXY - gsEyeTime.w * float2(9.2, -3.1));
        q *= float2(0.000176, 0.000633);
        float curl = airValue(q * float2(0.92, 0.46) + float2(7.25, 19.31));
        q.y += 1.68 * curl;
        float streak = airValue(q + float2(-34.7, 4.19));
        if (gsQuality.x > 1.5)
        {
            float sub = airValue(q * float2(1.78, 4.16) + 13.17);
            streak += (sub - 0.5) * (0.28 * saturate(1.0 - 0.004 * deck.z));
        }
        float veil = smoothstep(0.46, 0.89, streak) * smoothstep(0.20, 0.67, curl);
        float3 ice = ambient * 1.15 + sun * (0.238 - 0.12 * cover);
        sky = lerp(sky, float4(ice, 0.0), veil * fade * (0.31 - 0.14 * cover));
    }
    return sky;
}

float4 airClouds(float4 sky, float3 ray, float3 ambient, float3 sun, float cover, float sunDist2)
{
    float3 deck = airDeck(ray.z, 1640.0, 195.0);
    float haze = 0.000027 + min(max(gsSky.w, 0.0), 0.002) * 0.072;
    float fade = deck.y * exp2(-deck.x * haze);
    [branch] if (fade >= 0.001)
    {
        // Fixed advection with bounded gust displacement. A changing wind strength
        // must never multiply the entire elapsed time and teleport the sky.
        float2 wind = float2(3.17, 0.94) * gsEyeTime.w + float2(1.8, -0.45) * gsGust.x;
        float2 p = (gsEyeTime.xy + ray.xy * deck.x - wind) * (1.0 / 946.0);
        p += float2(14.813, -26.371);
        float field = airValue(p * 0.455 + 6.52);
        p += float2(0.91, -0.57) * (field - 0.5);

        float3 bank = airField(p);
        float2 q = airTurn(p) * 2.17 + float2(-2.3, 18.7);
        float3 billow = airField(q);
        float mass = dot(float3(field, bank.x, billow.x), float3(0.265, 0.476, 0.259));
        float threshold = lerp(0.576, 0.225, cover);
        float pixel = deck.z * (1.0 / 946.0);
        float soft = 0.081 + 0.080 * saturate(pixel * 6.0);

        [branch] if (mass >= threshold - soft - 0.140)
        {
            if (gsQuality.x > 0.5)
            {
                q = airTurn(q) * 2.14 + float2(8.6, -11.8);
                float fine = airValue(q);
                mass += (fine - 0.5) * (0.15 * saturate(1.1 - 6.0 * pixel));
                if (gsQuality.x > 1.5)
                {
                    q = airTurn(q) * 2.28 + float2(-15.1, 2.95);
                    mass += (airValue(q) - 0.5) * (0.083 * saturate(1.1 - 13.5 * pixel));
                    mass += (airValue(airTurn(q) * 2.11) - 0.5) * (0.046 * saturate(1.1 - 29.0 * pixel));
                }
            }

            float alpha = smoothstep(threshold - soft, threshold + soft, mass);
            float depth = smoothstep(threshold - 0.009, threshold + 0.253, mass);
            float2 gradient = bank.yz + float2(0.8 * billow.y + 0.6 * billow.z,
                                              0.8 * billow.z - 0.6 * billow.y) * 0.76;
            float slope = -dot(gradient, gsSun.xy) * rsqrt(0.26 + dot(gradient, gradient));
            float above = smoothstep(1410.0, 1870.0, gsEyeTime.z);
            float light = saturate(0.67 + 0.43 * slope + 0.32 * above - 0.56 * depth);
            float silver = (1.0 - depth) * (0.031 + 0.32 / (1.0 + 39.0 * sunDist2));
            float3 diffuse = ambient * (0.89 + 0.34 * light) + (0.18 * airY(ambient));
            float3 cloud = diffuse + sun * ((0.039 + 0.234 * light + silver) * (1.0 - 0.79 * cover));
            sky.rgb = lerp(sky.rgb, cloud, alpha * fade);
            // A distant cloud loses contrast in the intervening air but still
            // occults the disc. The two paths meet continuously at the horizon.
            sky.a *= 1.0 - alpha * deck.y * saturate(512.0 * (fade - 0.001));
        }
    }
    return sky;
}

float3 airStars(float3 ray, float amount)
{
    // Stereographic coordinates have no azimuth seam or polar singularity.
    float density = 118.0 / (1.0 + max(0.0, ray.z));
    float2 p = ray.xy * density;
    float4 h = airLattice(floor(p) + float2(71.0, -119.0));
    float2 d = frac(p) - (0.25 + h.xy * 0.5);
    float radius = clamp(1.28 * density * gsDim.w, 0.064, 0.153);
    float r2 = dot(d, d) / (radius * radius);
    float spot = saturate(1.0 - 0.40 * r2);
    float star = spot * spot * spot * smoothstep(0.972, 1.0, h.z);
    float3 color = lerp(float3(0.65, 0.79, 1.0), float3(1.0, 0.84, 0.71), h.w);
    return color * (amount * star * (0.0021 / (radius * radius)));
}

float3 gsAtmosphere(float3 dir, bool clouds)
{
    float3 ray = dir * rsqrt(max(dot(dir, dir), 1.e-12));
    if(abs(gsQuality.w-26.)<.1){
        float3 polar=float3(.00023,.00072,.0036);
        float3 daybreak=float3(.019,.052,.104);
        float3 skyline=lerp(polar,daybreak,exp2(-11.*max(0.,ray.z)));
        skyline+=float3(.067,.057,.074)*exp2(-48.*abs(ray.z));
        if(clouds){
            float skyband=dot(ray,normalize(float3(.69,.27,.461)));
            float lane=exp2(-173.*skyband*skyband);
            skyline+=airStars(ray,2.74+lane*2.6)*smoothstep(-.02,.059,ray.z);
            skyline+=airStars(ray.yzx,1.13)*smoothstep(.0,.084,ray.z);
            skyline+=float3(.004,.005,.007)*lane;
        }
        return skyline;
    }
    float3 ambient = max(gsSky.rgb, 0.0);
    float3 sun = airSunLight();
    float cover = saturate(gsGust.y);
    float facing = dot(ray, gsSun.xyz);
    float3 horizon = airHorizon(ambient, sun, facing, cover);
    float3 tint = lerp(float3(0.39, 0.78, 1.225), float3(0.66, 0.81, 1.0), saturate(gsGust.w));
    float3 clearSky = ambient * tint
                    + airY(sun) * float3(0.012, 0.025, 0.047);
    clearSky *= 0.93 + 0.16 * facing * facing;
    float3 greySky = ambient * 0.70 + airY(ambient) * 0.54 + sun * 0.042;
    float3 upper = lerp(clearSky, greySky, cover);
    float3 sky = lerp(upper, horizon, exp2(-5.68 * max(0.0, ray.z)));
    float3 lower = ambient * 0.391 + airY(ambient) * 0.129 + sun * 0.014;
    sky = lerp(sky, lower, smoothstep(0.0, 0.39, -ray.z));

    float3 offset = ray - gsSun.xyz;
    float d2 = dot(offset, offset);
    float direct = airDirect(cover);
    sky += sun * (direct * airGlare(d2));
    // No procedural fields or subpixel solar disc in the specular environment.
    [branch] if (clouds)
    {
        float edge = clamp(gsDim.w * 0.82, 0.00038, 0.0036);
        float inner = 0.00465 - edge;
        float outer = 0.00465 + edge;
        float disk = 1.0 - smoothstep(inner * inner, outer * outer, d2);
        float stars = saturate(gsGust.w) * smoothstep(0.065, 0.246, ray.z)
                    * (1.0 - cover) * saturate(105.0 * airY(ambient));
        [branch] if (stars > 0.001) sky += airStars(ray, stars);
        float4 layer = float4(sky, disk * 8.4 * direct * direct);
        if (gsQuality.x > 0.5) layer = airCirrus(layer, ray, ambient, sun, cover);
        layer = airClouds(layer, ray, ambient, sun, cover, d2);
        sky = layer.rgb + sun * layer.a;
    }
    if(gsQuality.w>=20.5&&gsQuality.x>2.5){
        float altitude=saturate(ray.z);
        float below=exp2(-5.7*altitude);
        float3 blue=float3(.096,.186,.419);
        float3 base;
        float bright=airY(sky);
        float softness=clamp(.79+bright*.52,.81,1.21);
        if(gsQuality.w==21.){
            base=lerp(float3(.019,.035,.121),float3(.292,.37,.56),below);
            sky=lerp(sky*float3(.4,.54,.83),base*softness,.52);
        }else if(gsQuality.w==23.){
            float3 pearl=lerp(float3(.243,.426,.745),float3(1.03,.681,.651),below);
            sky=lerp(sky,pearl*softness,.42);
        }else if(gsQuality.w==25.){
            base=lerp(float3(.042,.076,.16),float3(.535,.148,.096),exp2(-10.*altitude));
            sky=lerp(sky*float3(.138,.175,.257),base*softness,.81);
        }else if(gsQuality.w==27.||gsQuality.w==28.||gsQuality.w==31.){
            float3 dark=lerp(float3(.004,.01,.044),blue*.65,below);
            sky=lerp(sky*float3(.129,.22,.46),dark*softness,.61);
            if(clouds)sky+=airStars(ray,1.82)*smoothstep(.01,.13,ray.z);
        }else if(gsQuality.w==29.||gsQuality.w==34.||gsQuality.w==36.){
            float3 afterglow=gsQuality.w==29.?float3(1.29,.338,.23):float3(1.07,.512,.431);
            base=lerp(float3(.068,.063,.213),afterglow,exp2(-7.4*altitude));
            sky=lerp(sky*float3(.79,.659,.67),base*softness,.731);
        }else if(gsQuality.w==37.){
            float3 eclipse=lerp(float3(.015,.01,.024),float3(.269,.055,.029),exp2(-6.*altitude));
            sky=lerp(sky*float3(.19,.064,.085),eclipse*softness,.78);
        }
    }
    if(abs(gsQuality.w-6.)<.125 && gsQuality.x>2.5){
        // Lunar disk centre and radius measured in the bamboo-grove scene.
        float3 toMoon=float3(2001.0168,-3732.0964,366.1173)-gsEyeTime.xyz;
        float separation=length(normalize(toMoon)-ray);
        float angle=max(.0001,31./max(1.,length(toMoon)));
        float rings=max(0.,separation/angle-1.);
        sky=sky*float3(.38,.64,.92)+float3(.003,.009,.031);
        sky+=float3(.18,.28,.47)*exp2(-rings*1.56)+float3(.039,.077,.135)*exp2(-rings*.435);
    }
    return sky;
}

// Path means of two density profiles. Integrating from the lower endpoint
// avoids overflow on steep descents. The trapezoid is stable on horizontal rays.
float2 airColumns(float a, float b)
{
    float2 invHeight = float2(1.0 / 1540.0, 1.0 / 108.0);
    float lo = max(min(a,b), -92.0);
    float span = max(max(a,b), -92.0) - lo;
    float2 u = span * invHeight;
    float2 farRatio = exp2(-1.442695 * u);
    float2 mean = (1.0 - farRatio) / max(u, 0.001);
    mean = lerp(0.5 * (1.0 + farRatio), mean, step(0.012, u));
    return exp2(-1.442695 * lo * invHeight) * mean;
}

float3 gsAerial(float3 lit, float3 eye, float3 world, float shadow)
{
    float3 path = world - eye;
    if(gsQuality.w==26.){
        float mist=1.-exp2(-.00019*length(path));
        return lerp(lit,float3(.036,.071,.126),mist);
    }
    float length2 = dot(path,path);
    float inv = rsqrt(max(length2, 1.e-10));
    float meters = length2 * inv;
    float facing = dot(path, gsSun.xyz) * inv;
    float cover = saturate(gsGust.y);
    float2 column = airColumns(eye.z, world.z);
    float valley = column.y * (0.37 + 0.39 * saturate(gsGust.z) + 0.18 * cover);
    float optical = meters * max(gsSky.w, 0.0) * (0.14 + 0.49 * column.x + valley);
    // Above the boundary layer a steep ray goes through a short column of
    // dense air. Keep the ground readable all the way to survey altitude.
    if(gsQuality.w<=17.&&gsQuality.w!=9.&&gsQuality.w!=16.&&gsQuality.w!=10.){
        float aerial=smoothstep(37.,448.,gsQuality.z);
        float columnLimit=.000047*meters+.035*(1.-exp2(-.004*meters));
        optical=lerp(optical,min(optical,columnLimit),aerial);
        if(gsQuality.w!=4.&&gsQuality.w!=6.){
            float remote=smoothstep(365.,1580.,meters);
            optical=lerp(optical,min(optical,.266+.000074*meters),remote*.88);
        }
    }
    float3 trans = exp2(-optical * float3(1.338, 1.442695, 1.574));
    float3 sun = airSunLight();
    float3 haze = airHorizon(max(gsSky.rgb,0.0), sun, facing, cover);
    // Share the sky's forward scatter at optical infinity. The second factor
    // of (1 - T) keeps the solar aureole from veiling nearby silhouettes.
    float angular2 = max(0.0, 2.0 - 2.0 * facing);
    haze += sun * (airDirect(cover) * airGlare(angular2) * (1.0 - trans.y));
    // The receiver shadow says little about the sunlit column kilometres away.
    // Fade its influence out with distance and leave the surface irradiance intact.
    float localShade = (1.0 - saturate(shadow)) * saturate(1.0 - optical * 0.68);
    haze *= 1.0 - localShade * (0.13 + 0.13 * saturate(valley));
    if(gsQuality.z>30.){
        float air=smoothstep(38.,430.,gsQuality.z);
        haze=lerp(haze,haze*float3(.281,.418,.656),air);
    }
    return lerp(lit, haze, 1.0 - trans);
}

#endif
