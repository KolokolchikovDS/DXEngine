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


VSOut VSMain(VSIn vin) 
{
  VSOut res;
  float4 posW = mul(float4(vin.posL, 1.0f), g_world);
  res.posW = posW.xyz;
  res.posH = mul(posW, g_viewProj);
  return res;
}

float4 PSMain(VSOut vout) : SV_Target
{
  return float4(0.0f, 0.0f, 0.0f, 1.0f);
}