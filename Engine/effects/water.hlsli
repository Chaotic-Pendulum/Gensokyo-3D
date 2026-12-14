#ifndef wtLakeSurfaceIncluded
#define wtLakeSurfaceIncluded

// Metres, Z up. The wind basis follows the lake reeds (+.118, -.015).
// Use continuous world coordinates for every reach, including the inlet.
// The original mesh already carries swell and the local wakes at the piers.
float2 wtAlongAcross(float2 p)
{
    return float2(dot(p, float2(0.992017, -0.126104)),
                  dot(p, float2(0.126104,  0.992017)));
}

float2 wtGust(float2 p, float time)
{
    return sin(6.2831853 * frac(float2(
        dot(p, float2(0.0029, 0.0144)) - 0.058 * time,
        dot(p, float2(0.0091,-0.0336)) - 0.091 * time)));
}

float wtPixelM(float distanceM)
{
    // A conservative pixel angle for the flight camera. No screen derivatives
    // inside a potentially divergent water-material branch.
    return max(distanceM, 0.0) * clamp(1.18 * gsDim.w, 0.00032, 0.0032);
}

// Three directional derivatives of travelling height waves, evaluated together.
// k is in cycles/m, rates in Hz. Integrate away the unresolvable frequencies
// separately along the stretched (grazing view) and short axes of a pixel.
float2 wtTrain(float2 p, float time, float2 stretch, float pixel2,
               float3 kx, float3 ky, float3 rates, float3 phase, float3 amp)
{
    float3 alongRay = kx * stretch.x + ky * stretch.y;
    float3 cycles2 = pixel2 * (kx*kx + ky*ky) + alongRay*alongRay;
    float3 w = saturate(1.0 - 12.25 * cycles2);
    float3 f = frac(p.x*kx + p.y*ky) + phase - frac(time*rates);
    float3 slope = (6.2831853 * amp) * (w*w) * cos(6.2831853 * f);
    return float2(dot(slope, kx), dot(slope, ky));
}

float3 gsWaterNormal(float3 world, float3 n, float distanceM, float time)
{
    // Never ripple the vertical skirt, a downward cap or a steep rock face.
    if (n.z <= 0.50) return n;

    float2 p = wtAlongAcross(world.xy);
    float pixel = wtPixelM(distanceM);
    float3 eye = gsEyeTime.xyz - world;
    float2 stretch = wtAlongAcross(eye.xy) *
                     (pixel / max(abs(eye.z), max(0.036 * distanceM, 0.01)));
    float pixel2 = pixel * pixel;

    // Patches of smooth water alternate with elongated gusts. Modulating the
    // amplitudes instead of the clock avoids phase jumps during weather changes.
    float2 gust = wtGust(p, time);
    float wind = saturate(gsGust.x);
    float field = saturate(0.51 + 0.30 * gust.x + 0.19 * gust.y);
    float gain = (0.34 + 1.08 * wind) * (0.52 + 0.78 * field);
    p += gust * float2(0.18, 0.34);

    // Gravity waves 21.4, 12.6, 5.42 m. Frequencies use the finite-depth
    // dispersion relation in the parent lake, with broader angular spread below.
    float2 g = wtTrain(p, time, stretch, pixel2,
        float3(0.0457078, 0.0740937, 0.1327195),
        float3(0.0097155,-0.0284419,-0.1281658),
        float3(0.267657, 0.351893, 0.536719),
        float3(0.0653, 0.3151, 0.4966),
        float3(0.0093, 0.0067, 0.00247));

    // Skip whole bands only after even the longest train in them has died
    // away. The field bends the smaller crests without swimming with the eye.
    [branch] if (pixel < 0.51)
    {
        float2 chop = wtTrain(p, time, stretch, pixel2,
            float3(0.5457208, 0.8512970, 2.2281267),
            float3(0.1462254, 0.8815439,-0.4736029),
            float3(0.939244, 1.383551, 1.887309),
            float3(0.731, 0.159, 0.478),
            float3(0.00175, 0.00088, 0.00064));
        g += chop * (0.63 + 0.47 * field);

        [branch] if (pixel < 0.068 && gsQuality.x > 0.5)
        {
            float2 ripples = wtTrain(p + 1.75 * chop, time, stretch, pixel2,
                float3( 3.339029, 7.358602, 5.348775),
                float3(-2.608735, 2.973068,13.934036),
                float3(2.578879, 3.552554, 4.982787),
                float3(0.328, 0.694, 0.927),
                float3(0.00036, 0.00023, 0.000108));
            g += ripples * ((0.22 + 0.90 * field) * (0.42 + 0.58 * wind));
        }
    }

    float2 gradient = float2(0.992017*g.x + 0.126104*g.y,
                             0.992017*g.y - 0.126104*g.x);
    // Longer swell remains resolved in aerial views after short wavelengths
    // have been filtered out. Wind streaks are broken by the basin's fetch.
    float2 farTrain=wtTrain(p+gust*1.75,time,stretch,pixel2,
        float3(.0085,.019,-.0127),float3(.0045,-.0024,.0195),
        float3(.122,.173,.191),float3(.27,.127,.941),
        float3(.038,.026,.019));
    gradient+=farTrain*smoothstep(52.,410.,distanceM)*(1.31+.66*gust.y);
    float3 s = float3(gradient, 0.0);
    s -= n * dot(n, s);
    return normalize(n - s * (gain * smoothstep(0.50, 0.94, n.z)));
}

float wtFresnel(float nv)
{
    // Unpolarized air -> fresh water, n = 1.333.
    float ct = sqrt(0.437219 + 0.562781 * nv * nv);
    float2 a = float2(nv, 1.333 * nv);
    float2 b = float2(1.333 * ct, ct);
    float2 r = (a - b) / (a + b);
    return 0.5 * dot(r, r);
}

float wtSunLobe(float3 n, float3 V, float3 L, float nv, float nl, float alpha)
{
    float3 h = L + V;
    h *= rsqrt(max(dot(h,h), 1e-6));
    float nh = saturate(dot(n,h));
    float a2 = alpha*alpha;
    float d = (1.0 - nh*nh) + nh*nh*a2;
    float D = 0.31830989 * a2 / (d*d);
    float visibility = 0.5 * nl /
        max(0.0001, 2.0*(1.0-alpha)*nv*nl + alpha*(nv+nl));
    float x = 1.0 - saturate(dot(V,h));
    float F = 0.02037 + 0.97963 * (x*x)*(x*x)*x;
    // Limit only the unresolved solar peak. Keep the reflection in linear HDR.
    float lobe = D * visibility * F;
    return lobe / (1.0 + 0.11 * lobe);
}

float3 gsWater(float3 world, float3 n, float3 V, float3 base, float3 reflected,
               float3 under, float depthWater, float shadow, float roughness)
{
    // depthWater is already optical path length. No extra divide by N.V.
    float path = clamp(depthWater, 0.0, 192.0);
    float nv = saturate(dot(n, V));
    float3 L = gsSun.xyz;
    float nl = saturate(dot(n,L));
    // The reflection environment supplies broad sky glare. The surface adds
    // the direct disk, using the same cloud and night controls as the sky.
    float sunUp = smoothstep(0.0, 0.04, L.z) *
                  (1.0 - saturate(gsGust.w)) * (1.0 - 0.93 * saturate(gsGust.y));
    float3 sun = max(gsSunColor.rgb, 0.0) *
                 (max(gsSun.w, 0.0) * saturate(shadow) * sunUp);
    float pixel = wtPixelM(length(gsEyeTime.xyz - world));

    // sigma_a = (.303,.113,.089) /m plus .032 /m scattering.
    float3 T = exp2(-1.44269504 * path * float3(0.335, 0.145, 0.121));
    float3 albedo = float3(0.03735, 0.16199, 0.19253) *
                    (0.88 + 0.32 * saturate(3.0 * base));
    float backlight = saturate(-dot(V, L));
    float3 body = albedo * (0.76 * max(gsSky.rgb, 0.0) +
                    sun * (nl * (0.064 + 0.049 * backlight * backlight)));

    // Short refracted sun bands on the *visible bed* only. The gain multiplies
    // existing detail, dying away at the contact line, in shade and at depth.
    float bedPixel = pixel / max(0.1, V.z);
    float wind = saturate(gsGust.x);
    float focus = smoothstep(0.03, 0.36, path) * (1.0 - smoothstep(1.0, 3.6, path))
                * (1.0 - smoothstep(0.018, 0.073, bedPixel))
                * saturate(nl * dot(sun, float3(0.213,0.715,0.072)))
                * saturate(2.5 * n.z - 1.25) * (0.3 + 0.7 * wind);
    [branch] if (focus > 0.0 && gsQuality.x > 0.5)
    {
        float below = path * saturate(V.z);
        float2 bed = world.xy - path * V.xy;
        float2 entry = bed + L.xy * (below * rsqrt(0.777 + L.z*L.z));
        float2 p = wtAlongAcross(entry);
        p += wtGust(p, gsEyeTime.w) * float2(0.18, 0.34);
        float2 lens = sin(6.2831853 * (frac(float2(
            dot(p, float2(0.851297,0.881544)),
            dot(p, float2(2.228127,-0.473603)))) +
            float2(0.159,0.478) - frac(gsEyeTime.w * float2(1.383551,1.887309))));
        float crest = saturate(0.46*lens.x + 0.54*lens.y);
        under *= 1.0 + focus * (0.21 * crest*crest - 0.027);
    }

    if(gsQuality.x>2.5&&path>2.){
        float2 q=wtAlongAcross(world.xy);
        float2 windBands=wtGust(q*.185,gsEyeTime.w*.44);
        float coasts=.5+.24*windBands.x+.16*windBands.y+.1*sin(q.y*.108+2.*windBands.x);
        float3 deep=lerp(float3(.43,.71,.84),float3(.88,1.,.96),saturate(coasts));
        body*=lerp(1.,deep,smoothstep(2.,11.,path));
    }
    float3 through = lerp(body, max(under, 0.0), T);
    float film = smoothstep(0.0, 0.022, path);
    float alpha = min(0.58, 0.021 + 0.022*wind +
                      0.43*roughness*roughness + 0.018*smoothstep(0.01, 0.17, pixel));
    float F = wtFresnel(nv);
    F=lerp(F,min(1.,F*1.16+.013),saturate(waterPlane.y));
    float3 light = sun * wtSunLobe(n, V, L, nv, nl, alpha);
    return lerp(through, max(reflected, 0.0), F * film) + film * light;
}
#endif
