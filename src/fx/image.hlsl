Texture2D<float4> current : register(t0);
Texture2D<float4> previous : register(t1);
Texture2D<float4> vectors : register(t2);
RWTexture2D<float4> target : register(u0);
SamplerState linearClamp : register(s0);
cbuffer Parameters : register(b0) {
    uint2 inputSize, outputSize;
    float phase, sharpness;
    uint mode, padding;
};

float luma(float3 c) { return dot(c,float3(.299,.587,.114)); }

// Search symmetric displacements around the midpoint of each 8x8 tile.
// The cost favours static screen elements when two candidates are similar.
float errorAt(float2 center, float2 delta) {
    float cost = 0;
    [loop] for (int y=-3; y<=3; y+=3)
    [loop] for (int x=-3; x<=3; x+=3) {
        float2 p = center + float2(x,y);
        float a = luma(previous.SampleLevel(linearClamp,(p-.5*delta)/inputSize,0).rgb);
        float b = luma(current.SampleLevel(linearClamp,(p+.5*delta)/inputSize,0).rgb);
        cost += abs(a-b);
    }
    return cost/9 + .0007*length(delta);
}

[numthreads(8,8,1)]
void motion(uint3 id : SV_DispatchThreadID) {
    if (any(id.xy*8 >= inputSize)) return;
    float2 center = id.xy*8+4;
    float2 best = 0;
    float initial = errorAt(center,0);
    float cost = initial;
    if (initial > .008) {
        [loop] for (int stepSize=8; stepSize>=1; stepSize>>=1) {
            float2 base = best;
            [loop] for (int j=-1; j<=1; ++j)
            [loop] for (int i=-1; i<=1; ++i) {
                if (i==0 && j==0) continue;
                float2 delta = base + float2(i,j)*stepSize;
                float candidate = errorAt(center,delta);
                if (candidate < cost) { cost=candidate; best=delta; }
            }
        }
    }
    target[id.xy] = float4(best, saturate((initial-cost)*18)*(1-smoothstep(.04,.16,cost)),cost);
}

[numthreads(8,8,1)]
void interpolate(uint3 id : SV_DispatchThreadID) {
    if (any(id.xy >= inputSize)) return;
    float2 uv = (id.xy+.5)/inputSize;
    float3 a = previous[id.xy].rgb, b = current[id.xy].rgb;
    float3 rgb = lerp(a,b,phase);
    if (mode == 2) {
        float2 grid = (inputSize+7)/8;
        float4 v = vectors.SampleLevel(linearClamp,(id.xy+.5)/(8*grid),0);
        float2 offset = v.xy/inputSize;
        float3 x = previous.SampleLevel(linearClamp,uv-phase*offset,0).rgb;
        float3 y = current.SampleLevel(linearClamp,uv+(1-phase)*offset,0).rgb;
        float diff = length(a-b);
        float confidence = v.z * smoothstep(.015,.09,diff) * (1-smoothstep(.12,.42,length(x-y)));
        // Avoid blending across large discontinuities and likely occlusions.
        float3 fallback = lerp(rgb, phase < .5 ? a : b,smoothstep(.12,.35,v.w));
        rgb = lerp(fallback,lerp(x,y,phase),confidence);
    }
    target[id.xy] = float4(rgb,1);
}

float kernel(float x) {
    x=abs(x);
    if (mode==2) {
        if (x<1) return ((1.5*x-2.5)*x)*x+1;
        return x<2 ? ((-.5*x+2.5)*x-4)*x+2 : 0;
    }
    float p = x*3.14159265;
    return x < .0001 ? 1 : (x<3 ? 3*sin(p)*sin(p/3)/(p*p) : 0);
}

[numthreads(8,8,1)]
void resize(uint3 id : SV_DispatchThreadID) {
    if (any(id.xy>=outputSize)) return;
    float2 uv=(id.xy+.5)/outputSize;
    float2 p=uv*inputSize-.5;
    float3 rgb=0;
    if (mode==0) rgb=current.SampleLevel(linearClamp,uv,0).rgb;
    else if (mode==1) rgb=current.Load(int3(min(uint2(uv*inputSize),inputSize-1),0)).rgb;
    else {
        int2 base=int2(floor(p));
        int radius=mode==2 ? 2 : 3;
        float total=0;
        [loop] for (int j=1-radius;j<=radius;j++)
        [loop] for (int i=1-radius;i<=radius;i++) {
            int2 pos=base+int2(i,j);
            float weight=kernel(p.x-pos.x)*kernel(p.y-pos.y);
            rgb+=weight*current.Load(int3(clamp(pos,0,int2(inputSize)-1),0)).rgb;
            total+=weight;
        }
        rgb/=max(total,.0001);
    }
    target[id.xy]=float4(rgb,1);
}
