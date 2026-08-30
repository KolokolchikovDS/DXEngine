
Texture2D<float4> g_textTexture : register(t0); 
SamplerState g_linearSampler : register(s0); 

struct PS_INPUT
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
};

PS_INPUT VS(uint vID : SV_VertexID)
{
    PS_INPUT output;
    output.uv = float2((vID << 1) & 2, vID & 2);
    output.pos = float4(output.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return output;
}

float4 PS(PS_INPUT ps_in) : SV_Target
{
  float4 color = g_textTexture.Sample(g_linearSampler, ps_in.uv);
  
  float fontGamma = 1.8f;
  color.a = pow(color.a, 1.0 / fontGamma); 

  return color; 
}