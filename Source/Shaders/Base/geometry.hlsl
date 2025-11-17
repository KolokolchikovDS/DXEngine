


cbuffer CBFrame : register(b0)
{
    float4x4 g_view;
    float4x4 g_proj;
    float4x4 g_viewProj;
};

cbuffer CBObject : register(b1)
{
    float4x4 g_world;
}




struct VertexIn
{
    float3 posL : POSITION;
    float3 normL : NORMAL;
    float3 tangentL : TANGENT;
    float2 texC : TEXCOORD;
};

struct VertexOut
{
    float3 posW : POSITION;
    float4 posH : SV_POSITION;
};


VertexOut VS(VertexIn vin)
{
    
}

float4 PS(VertexOut vout)
{
    
}
