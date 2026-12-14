#ifndef GS_COMMON
#define GS_COMMON
struct GMaterial {
    float4 base;  // linear RGB + opacity
    float4 tint;  // secondary linear RGB + roughness
    float4 emission; // linear RGB irradiance + metallic
    float4 misc;  // type, pattern density (per metre), strength, coat
};
// type 0 generic, 1 wood, 2 plaster, 3 stone, 4 slate/tile, 5 metal, 6 paper or textile,
// 7 bark, 8 leaves/grass, 9 petal, 10 soil or natural ground, 11 water, 12 glass,
// 13 light source, 14 artistic decal, 15 air volume (skipped), 16 ice, 17 snow.
struct GShade {float3 color;float3 normal;float roughness;float metallic;float ao;};
cbuffer View:register(b0) {
 row_major float4x4 gsVP;
 row_major float4x4 gsInvVP;
 row_major float4x4 gsPrevVP;
 row_major float4x4 gsLightVP[4];
 float4 gsEyeTime; // xyz, seconds
 float4 gsSun; // direction TO sun, intensity
 float4 gsSunColor; // linear rgb, exposure multiplier
 float4 gsSky; // linear ambient color, fog coefficient 1/m
 float4 gsDim; // pixel w,h,1/w,1/h
 float4 gsForward; // camera forward, near clip
 float4 gsGust; // wind, overcast, global wetness, night 0..1
 float4 gsQuality; // lighting preset, camera far, camera altitude above terrain, world id (01=1, W11=21 ... W27=37)
 float4 gsEtc[6];
};
#endif
