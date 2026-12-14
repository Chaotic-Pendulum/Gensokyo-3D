// Static, world-space visibility. Each dispatch adds one sample from a stratified
// upper hemisphere. R/G/B/A encode weight and three low-frequency direction moments.
Texture2D<float> skyDepth : register(t0);
RWTexture3D<uint> visibilityVolume : register(u0);
cbuffer Probe : register(b0){
    row_major float4x4 clip;
    float4 boxMin;
    float4 cell;
    float4 dims;
    float4 dir;
};
[numthreads(4,4,4)]
void SkyProbeCS(uint3 tid : SV_DispatchThreadID){
    if(any(tid>=uint3(dims.xyz)))return;
    float3 p=boxMin.xyz+(float3(tid)+.5)*cell.xyz;
    float3 q=mul(clip,float4(p,1.)).xyz;
    float2 uv=q.xy*float2(.5,-.5)+.5;
    float z=skyDepth.Load(int3(min(uv*dims.w,dims.w-1),0));
    uint slot=0;
    if(z>=q.z-boxMin.w){
        uint3 v=uint3(round(float3(2.*(dir.xy+1.),4.*dir.z)));
        slot=4u+(v.x<<8)+(v.y<<16)+(v.z<<24);
    }
    visibilityVolume[tid]=visibilityVolume[tid]+slot;
}
