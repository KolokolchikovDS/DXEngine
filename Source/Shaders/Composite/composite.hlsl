

Texture2D<float4> tText : register(t0); 
SamplerState sLinear : register(s0); 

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
  float4 color = tText.Sample(sLinear, ps_in.uv);
  
  float fontGamma = 1.4f;
  color.a = pow(color.a, 1.0 / fontGamma); 

  return color; 
}