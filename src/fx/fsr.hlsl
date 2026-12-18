#define A_GPU 1
#define A_HLSL 1
#include "ffx_a.h"
#define FSR_EASU_F 1
#define FSR_RCAS_F 1
#include "ffx_fsr1.h"

Texture2D<float4> src : register(t0);
SamplerState clampLinear : register(s0);
RWTexture2D<float4> target : register(u0);
cbuffer Parameters : register(b0) {
    uint2 inputSize, outputSize;
    float phase, sharpness;
    uint mode, padding;
};
AF4 FsrEasuRF(AF2 uv) { return src.GatherRed(clampLinear, uv); }
AF4 FsrEasuGF(AF2 uv) { return src.GatherGreen(clampLinear, uv); }
AF4 FsrEasuBF(AF2 uv) { return src.GatherBlue(clampLinear, uv); }
AF4 FsrRcasLoadF(ASU2 p) { return src.Load(int3(clamp(p, 0, int2(outputSize)-1),0)); }
void FsrRcasInputF(inout float r,inout float g,inout float b) {}

[numthreads(8,8,1)]
void easu(uint3 id : SV_DispatchThreadID) {
    if (any(id.xy >= outputSize)) return;
    uint4 a,b,c,d;
    FsrEasuCon(a,b,c,d,inputSize.x,inputSize.y,inputSize.x,inputSize.y,outputSize.x,outputSize.y);
    float3 rgb;
    FsrEasuF(rgb,id.xy,a,b,c,d);
    target[id.xy] = float4(rgb,1);
}

[numthreads(8,8,1)]
void rcas(uint3 id : SV_DispatchThreadID) {
    if (any(id.xy >= outputSize)) return;
    uint4 constants;
    FsrRcasCon(constants,2.0*(1.0-sharpness));
    float r,g,b;
    FsrRcasF(r,g,b,id.xy,constants);
    target[id.xy] = float4(r,g,b,1);
}
