module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.AccelStructManager;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  export enum class EAccelStructInstance
  {
    Undefined,

    // Top level acceleration structure of the scene: the geometry the ray tracing passes trace
    // against. Built by CRtScene from the mesh render items the scene uploaded.
    SceneTlas,
  };

  // Registry of the acceleration structures the passes bind: like the buffer and texture managers it
  // hands out a handle per instance and owns nothing itself, so whoever builds the structure decides
  // when it is replaced.
  export class CAccelStructManager
  {
  public:
    void set(EAccelStructInstance instance, nvrhi::rt::AccelStructHandle accelStruct)
    {
      m_accelStructs[instance] = std::move(accelStruct);
    }

    nvrhi::rt::AccelStructHandle handle(EAccelStructInstance instance) const
    {
      const auto found = m_accelStructs.find(instance);
      return found == m_accelStructs.end() ? nvrhi::rt::AccelStructHandle{} : found->second;
    }

  private:
    FHashFlatMap<EAccelStructInstance, nvrhi::rt::AccelStructHandle> m_accelStructs;
  };
}
