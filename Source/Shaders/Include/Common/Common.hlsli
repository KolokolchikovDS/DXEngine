
struct FramePass
{
  float4x4 g_view;
  float4x4 g_proj;
  float4x4 g_viewProj;
};


struct PerInstancePass
{
  int g_colorId;
  int g_perInstanceOffset;
  float padding[2];
};