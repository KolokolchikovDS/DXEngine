
static const uint SOLID = 0;
static const uint CONVEX = 1;
static const uint CONCAVE = 2;

struct GlyphletInfo {
  unsigned int vertexBaseIndex;  
  unsigned int triangleBaseIndex; 
  unsigned int vertexCount; 
  unsigned int primitiveCount; 
};

StructuredBuffer<float2> vertexBuffer         : register(t0);
StructuredBuffer<uint3> indexBuffer           : register(t1);
StructuredBuffer<uint> perPrimitiveBuffer     : register(t2);
StructuredBuffer<GlyphletInfo> glyphletBuffer : register(t3);

struct CharacterRenderInfo {
  float2 pos;       
  uint   character; 
};

StructuredBuffer<CharacterRenderInfo> textToRender : register(t4);


struct VertOut
{
    float4 position : SV_POSITION;
};

struct PrimOut
{
    uint triangleType : BLENDINDICES0;
};

struct PixelIn
{
    float4 position : SV_POSITION;
    float3 bary : SV_BARYCENTRICS;
    uint triangleType : BLENDINDICES0;
};

[NumThreads(128, 1, 1)]
[OutputTopology("triangle")]
void MS(
    uint tid : SV_GroupThreadID,
    out indices uint3 outputTriangles[128],
    out vertices VertOut outputVertices[64],
    out primitives PrimOut outputPrimAttr[128])
{
    const uint nVerts = sizeof(g_pos) / sizeof(float2);
    const uint nPrims = sizeof(g_tri) / sizeof(uint3);

    SetMeshOutputCounts(nVerts, nPrims);

    if (tid < nPrims)
    {
        outputTriangles[tid] = g_tri[tid];
        outputPrimAttr[tid].triangleType = primAttr[tid];
    }
    if (tid < nVerts)
    {
        outputVertices[tid].position = float4(0.9 * g_pos[tid].xy, 0.0f, 1.0f);
    }
}

float2 computeUV(const float3 bary)
{
    const float u = bary.x * 0 + bary.y * 0.5f + bary.z * 1;
    const float v = bary.x * 0 + bary.y * 0.0f + bary.z * 1;
    return float2(u, v);
}

float computeQuadraticBezierFunction(const float2 uv)
{
    return uv.x * uv.x - uv.y;
}

float4 PS(PixelIn p) : SV_TARGET
{
  const uint t = p.triangleType;
  const float2 uv = computeUV(p.bary);
  
  const float y = computeQuadraticBezierFunction(uv);
  
  float fw = fwidth(y);
  
  float edgeWidth = fw * 1.25; 

  float alpha = 1.0;

  if (t == CONVEX)
  {
    alpha = 1.0 - smoothstep(0.0, edgeWidth, y);
  }
  else if (t == CONCAVE)
  {
    alpha = smoothstep(-edgeWidth, 0.0, y);
  }
  else 
  {
    alpha = 1.0;
  }
  
  if (alpha <= 0.0f) discard; 
  
  return float4(1.0f, 0.0f, 0.0f, alpha);
}