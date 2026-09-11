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

// The twelve frustum edges of the culling camera as line pairs: near rect, far rect,
// four sides. Edges (not solid faces): with far clips in the kilometers the solid
// faces would fill the whole screen from any nearby viewpoint.
static const uint c_cornerTable[24] = {
    0, 1, 1, 2, 2, 3, 3, 0, // near
    4, 5, 5, 6, 6, 7, 7, 4, // far
    0, 4, 1, 5, 2, 6, 3, 7, // sides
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
  float4 normal : SV_TARGET2;
};

PSOutput PS(VSOut input)
{
  PSOutput output;
  output.color        = float4(0.0f, 1.0f, 1.0f, 0.5f);
  output.motionVector = 0.0f;
  output.normal       = float4(0.5f, 0.5f, 1.0f, 1.0f);
  return output;
}