
struct InstanceData
{
    float4x4 worldMatrix;
};

cbuffer CBFrame : register(b0)
{
    float4x4 g_view;
    float4x4 g_proj;
    float4x4 g_viewProj;
};

StructuredBuffer<InstanceData> instanceBuffer : register(t0);

StructuredBuffer<int> instaceIndexes : register(t1);


struct VSIn
{
    float3 posL : POSITION;
    float3 normL : NORMAL;
    float3 tangentL : TANGENT;
    float2 texC : TEXCOORD;
};

struct VSOut
{
    float3 posW : POSITION;
    float4 posH : SV_POSITION;
};


VSOut VSMain(VSIn vin, uint globalInstanceID : SV_InstanceID)
{
    VSOut res;
    int instanceIndex = instaceIndexes[globalInstanceID];
    float4 posW = mul(float4(vin.posL, 1.0f), instanceBuffer[instanceIndex].worldMatrix);
    res.posW = posW.xyz;
    res.posH = mul(posW, g_viewProj);
    return res;
}

float4 PSMain(VSOut vout) : SV_Target
{
    return float4(1.0f, 0.0f, 0.0f, 1.0f);
}