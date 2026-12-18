Texture2D<float4> inputTexture : register(t0);
SamplerState linearClamp : register(s0);
cbuffer Input : register(b0) {
    uint2 sourceSize, renderSize;
    float2 jitter;
    uint reset, unused;
};
RWTexture2D<float4> color : register(u0);
RWTexture2D<float2> velocity : register(u0);

[numthreads(8,8,1)]
void prepareColor(uint3 p:SV_DispatchThreadID) {
    if (any(p.xy>=renderSize)) return;
    float2 uv=(p.xy+0.5+jitter)/renderSize;
    color[p.xy]=float4(inputTexture.SampleLevel(linearClamp,uv,0).rgb,1);
}

[numthreads(8,8,1)]
void prepareMotion(uint3 p:SV_DispatchThreadID) {
    if (any(p.xy>=renderSize)) return;
    if (reset) { velocity[p.xy]=0; return; }
    float2 pixel=(p.xy+0.5)*sourceSize/renderSize;
    float2 grid=((sourceSize+7)/8)*8;
    float4 match=inputTexture.SampleLevel(linearClamp,pixel/grid,0);
    // Convert midpoint block displacements into approximate current-to-previous pixels.
    match=inputTexture.SampleLevel(linearClamp,(pixel-0.5*match.xy)/grid,0);
    velocity[p.xy]=-match.xy*match.z*renderSize/sourceSize;
}
