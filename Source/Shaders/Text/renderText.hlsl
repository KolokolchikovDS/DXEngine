
static const uint SOLID = 0;
static const uint CONVEX = 1;
static const uint CONCAVE = 2;

struct GlyphletInfo
{
    unsigned int vertexBaseIndex;
    unsigned int triangleBaseIndex;
    unsigned int vertexCount;
    unsigned int primitiveCount;
};

StructuredBuffer<float2> vertexBuffer : register(t0);
StructuredBuffer<uint> indexBuffer : register(t1);
StructuredBuffer<uint> perPrimitiveBuffer : register(t2);
StructuredBuffer<GlyphletInfo> glyphletBuffer : register(t3);

struct CharacterRenderInfo
{
    float2 pos;
    float scale;
    uint character;
};

StructuredBuffer<CharacterRenderInfo> textToRender : register(t4);

cbuffer PushConstants : register(b0)
{
    float4x4 projMatrix;
};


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
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 outputTriangles[128],
    out vertices VertOut outputVertices[128],
    out primitives PrimOut outputPrimAttr[128])
{
    const uint glyphIndex = textToRender[gid].character;
    const GlyphletInfo glyphletInfo = glyphletBuffer[glyphIndex];
    
    SetMeshOutputCounts(glyphletInfo.vertexCount, glyphletInfo.primitiveCount);

    if (gtid < glyphletInfo.primitiveCount)
    {
        uint baseIdx = (glyphletInfo.triangleBaseIndex + gtid) * 3;

        outputTriangles[gtid] = uint3(
        indexBuffer[baseIdx + 0],
        indexBuffer[baseIdx + 1],
        indexBuffer[baseIdx + 2]);
        outputPrimAttr[gtid].triangleType = perPrimitiveBuffer[glyphletInfo.triangleBaseIndex + gtid];
    }
    if (gtid < glyphletInfo.vertexCount)
    {
        float2 position = textToRender[gid].pos + vertexBuffer[glyphletInfo.vertexBaseIndex + gtid] * textToRender[gid].scale;
        outputVertices[gtid].position = mul(float4(position, 0.0f, 1.0f), projMatrix);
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

   // float edgeWidth = min(fw * 2.0, 0.5);

   float edgeWidth = fw * 0.8;
    float alpha = 1.0;

    if (t == CONVEX)
    {
        alpha = 1.0 - smoothstep(0.0, edgeWidth, y);
    }
    else if (t == CONCAVE)
    {
        alpha = smoothstep(-edgeWidth, 0.0, y);
    }
    
    if (alpha <= 0.001f)
        discard;

    return float4(0.0f, 0.0f, 0.0f, alpha);
}