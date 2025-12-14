module;
#include <Core/CheckMacros.h>
export module Engine.Runtime.Systems.Transform;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.InstanceId;

import Engine.Graphics.InstanceDataManager;

import <cassert>;

namespace sys
{
  export class CTransformSystem
  {
  public:
    explicit CTransformSystem(gfx::CInstanceDataManager& instanceDataManager)
      : m_instanceDataManager{instanceDataManager}
    {
    }

    CTransformSystem(const CTransformSystem&)            = delete;
    CTransformSystem& operator=(const CTransformSystem&) = delete;
    CTransformSystem(CTransformSystem&&)                 = delete;
    CTransformSystem& operator=(CTransformSystem&&)      = delete;


    core::CInstanceId attachObject(const Transform& transform)
    {
      const auto id               = m_instanceDataManager.reserveInstanceIndex();
      const auto intId            = static_cast<int32>(id);
      const auto objTransformSize = static_cast<int32>(m_positions.size());
      const auto cashSize         = static_cast<int32>(m_gpuInstanceDataCash.size());

      assert(objTransformSize == cashSize);
      assert(intId <= objTransformSize);
      assert(intId <= cashSize);
      assert(m_positions.size() == m_rotations.size());
      assert(m_scales.size() == m_rotations.size());

      core::SGpuInstanceData instanceData{transform.worldMatrix().transpose()};

      if (intId == objTransformSize && intId == cashSize)
      {
        m_positions.push_back(transform.translation());
        m_rotations.push_back(transform.rotation());
        m_scales.push_back(transform.scale());
        m_gpuInstanceDataCash.push_back(std::move(instanceData));
      }
      else if (intId < objTransformSize && intId < cashSize)
      {
        m_positions[intId]           = transform.translation();
        m_rotations[intId]           = transform.rotation();
        m_scales[intId]              = transform.scale();
        m_gpuInstanceDataCash[intId] = std::move(instanceData);
      }
      else
        BROKEN_INVARIANT("unexpected id")

      return id;
    }

    void detachObject(core::CInstanceId id)
    {
      const auto intId = static_cast<int32>(id);

      assert(m_objectsTransformData.size() > 0);
      assert(intId >= 0 && intId < static_cast<int32>(m_objectsTransformData.size()));

      m_instanceDataManager.releaseIndex(id);
      m_positions[intId]           = {};
      m_rotations[intId]           = {};
      m_scales[intId]              = {};
      m_gpuInstanceDataCash[intId] = {};
    }

    Transform objectTransform(core::CInstanceId id) const
    {
      return objectTransform(static_cast<size_t>(id));
    }

    Transform objectTransform(size_t id) const
    {
      const auto intId   = static_cast<int32>(id);
      
      assert(m_objectsTransformData.size() > 0);
      assert(intId >= 0 && intId < static_cast<int32>(m_objectsTransformData.size()));

      return Transform{m_positions[id], m_rotations[id], m_scales[id]};
    }

    void updateDirtyInstanceData()
    {
      assert(m_objectsTransformData.size() == m_gpuInstanceDataCash.size());
      const auto size = m_positions.size();

      for (size_t i = 0; i < size; ++i)
      {
        //if (const auto& data                   = m_objectsTransformData[i]; data.isDirty)
          m_gpuInstanceDataCash[i].worldMatrix = objectTransform(i).worldMatrix().transpose();
      }
    }

    const FVector<core::SGpuInstanceData>& gpuInstanceData() const noexcept { return m_gpuInstanceDataCash; }

  private:
    FVector<int64> m_dirtyBits;
    FVector<Vec3> m_positions;
    FVector<Quat> m_rotations;
    FVector<Vec3> m_scales;

    FVector<Vec3> m_velocities;
    FVector<Quat> m_angularVelocities;

    FVector<core::SGpuInstanceData> m_gpuInstanceDataCash;
    gfx::CInstanceDataManager& m_instanceDataManager;
  };
}