export module Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.InstanceId;
import Engine.Foundation.Math;


export namespace core
{
  struct alignas(16) SGpuInstanceData
  {
    Matrix world;
    Matrix mvp;
  };

  struct SWindowDimensions
  {
    int32 width;
    int32 height;
  };
  
  struct SPipelineStatistics
  {
    uint64 IAVertices{};
    uint64 IAPrimitives{};
    uint64 VSInvocations{};
    uint64 CInvocations{};
    uint64 CPrimitives{};
    uint64 PSInvocations{};
    uint64 CSInvocations{};
    uint64 ASInvocations{};
    uint64 MSInvocations{};
    uint64 MSPrimitives{};
  };
  
}