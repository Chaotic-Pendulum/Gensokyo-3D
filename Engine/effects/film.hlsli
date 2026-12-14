#ifndef GS_FILM
#define GS_FILM
// The ray data is defined in world coordinates. No camera identifiers enter the lighting.
cbuffer Exposure : register(b3){
    row_major float4x4 rayProjection;
    float4 rayParams;      // radius, depth span, angular radius, texel size in metres
    float4 raySun;
    float4 rayColor;
    float4 rayMin;
    float4 rayInv;
    float4 rayCell;
    float4 rayEnable;      // sun texel span, indirect amount, haze amplitude, shaft amplitude
    float4 lens;           // EV, frame sequence, photographic response, optional perspective
    float4 reflections;
    float4 captureOrigin[4];
    float4 hazeMin;
    float4 hazeInv;
    float4 hazeParams; // density, in-scatter, adjacent lamp bounce, speed preset
    float4 waterPlane;
    float4 observer;  // exposure bias, handheld lantern, automatic adaptation, sun blend
    float4 weather;   // blended sunlight when entering a neighbouring region
};
TextureCubeArray<float4> worldReflections:register(t24);
Texture2D<float4> lakeView:register(t28);
Texture3D<float4> lampGrid:register(t25);
Texture2D<float4> hazeTexture:register(t26);
cbuffer SourceRegion:register(b4){uint4 zoneTag;};
Texture3D<float4> diffuseIrradiance:register(t20);
Texture3D<float4> incomingDirection:register(t21);
Texture2D<float> deepSun:register(t22);
Texture3D<float4> agxCube:register(t23);
float3 displayAgX(float3 c,SamplerState linearSampler){
    float3 uv=(log2(max(c,0.)+0.000244140625)+12.)*.05;
    return agxCube.SampleLevel(linearSampler,saturate(uv)*(64./65.)+.5/65.,0).rgb;
}
#endif
