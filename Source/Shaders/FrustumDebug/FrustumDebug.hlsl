#include "SharedRenderTypes.h"
#include "SharedConstants.h"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

struct VSOut
{
  float4 position : SV_POSITION;
};

// The six frustum faces of the culling camera as two triangles each: near, far, left, right, top, bottom.
static const uint c_cornerTable[36] = {
    0, 1, 2, 0, 2, 3, // near
    4, 5, 6, 4, 6, 7, // far
    0, 4, 5, 0, 5, 1, // left
    2, 6, 7, 2, 7, 3, // right
    0, 3, 7, 0, 7, 4, // top
    1, 2, 6, 1, 6, 5, // bottom
};

VSOut VS(uint vid : SV_VertexID)
{
  VSOut result;
  float3 corner = g_frameData.camera.frustum.corners[c_cornerTable[vid]].xyz;
  result.position = mul(float4(corner, 1.0f), g_frameData.renderCamera.viewProj);
  return result;
}

struct PSOutput
{
  float4 color : SV_TARGET0;
  float2 motionVector : SV_TARGET1;
};

PSOutput PS(VSOut input)
{
  PSOutput output;
  output.color        = float4(0.0f, 1.0f, 1.0f, 0.5f);
  output.motionVector = 0.0f;
  return output;
}