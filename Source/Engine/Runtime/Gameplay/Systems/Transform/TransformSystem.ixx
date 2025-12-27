module;
#include <Core/CheckMacros.h>
#include "oneapi/tbb.h"
export module Engine.Runtime.Gameplay.Systems.Transform;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.InstanceId;

import Engine.Graphics.InstanceDataManager;

import <cassert>;

namespace gameplay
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

    void update(float dt)
    {
      updateVelocity(dt);
      updateAngularVelocity(dt);
      updateDirtyInstanceData();
    }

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
        m_velocities.emplace_back();
        m_angularVelocities.emplace_back();
        m_gpuInstanceDataCash.push_back(std::move(instanceData));
      }
      else if (intId < objTransformSize && intId < cashSize)
      {
        m_positions[intId]           = transform.translation();
        m_rotations[intId]           = transform.rotation();
        m_scales[intId]              = transform.scale();
        m_velocities[intId]          = {};
        m_angularVelocities[intId]   = {};
        m_gpuInstanceDataCash[intId] = std::move(instanceData);
      }
      else
        BROKEN_INVARIANT("unexpected id")

      return id;
    }

    void detachObject(core::CInstanceId id)
    {
      const auto intId = static_cast<int32>(id);

      assert(intId >= 0 && intId < static_cast<int32>(m_positions.size()));

      m_instanceDataManager.releaseIndex(id);
      m_positions[intId]           = {};
      m_rotations[intId]           = {};
      m_scales[intId]              = {};
      m_gpuInstanceDataCash[intId] = {};
    }

    void addObjectVelocity(core::CInstanceId id, Vec3 vel)
    {
      const auto sizeTId = static_cast<size_t>(id);
      assert(sizeTId < m_velocities.size());

      m_velocities[sizeTId] = std::move(vel);
    }

    void setObjectPosition(core::CInstanceId id, Vec3 pos)
    {
      const auto sizeTId   = static_cast<size_t>(id);
      m_positions[sizeTId] = std::move(pos);
    }

    void setObjectRotation(core::CInstanceId id, Quat rotation)
    {
      const auto sizeTId   = static_cast<size_t>(id);
      m_rotations[sizeTId] = std::move(rotation);
    }

    void setObjectScale(core::CInstanceId id, Vec3 scale)
    {
      const auto sizeTId = static_cast<size_t>(id);
      m_scales[sizeTId]  = std::move(scale);
    }

    void addObjectAngularVelocity(core::CInstanceId id, Rot angularVel)
    {
      const auto sizeTId = static_cast<size_t>(id);
      assert(sizeTId < m_angularVelocities.size());

      m_angularVelocities[sizeTId] = std::move(angularVel);
    }

    void updateVelocity(float dt)
    {
      tbb::parallel_for(
          tbb::blocked_range<size_t>(0, m_positions.size()),
          [this, dt](const tbb::blocked_range<size_t>& range)
          {
            for (size_t i = range.begin(); i != range.end(); ++i)
            {
              m_positions[i] += m_velocities[i] * dt;
            }
          });
    }

    void updateAngularVelocity(float dt)
    {
      tbb::parallel_for(
          tbb::blocked_range<size_t>(0, m_rotations.size()),
          [this, dt](const tbb::blocked_range<size_t>& range)
          {
            for (size_t i = range.begin(); i != range.end(); ++i)
            {
              m_rotations[i] *= Quat{m_angularVelocities[i] * dt};
            }
          });
    }

    Transform objectTransform(core::CInstanceId id) const
    {
      return objectTransform(static_cast<size_t>(id));
    }

    Transform objectTransform(size_t id) const
    {
      if (m_positions.size() == 0)
        return {};

      assert(static_cast<int32>(id) < static_cast<int32>(m_positions.size()));

      return Transform{m_positions[id], m_rotations[id], m_scales[id]};
    }

    const FVector<core::SGpuInstanceData>& gpuInstanceData() const noexcept { return m_gpuInstanceDataCash; }

  private:
    void updateDirtyInstanceData()
    {
      assert(m_positions.size() == m_gpuInstanceDataCash.size());

      tbb::parallel_for(
          tbb::blocked_range<size_t>(0, m_positions.size()),
          [this](const tbb::blocked_range<size_t>& range)
          {
            for (size_t i = range.begin(); i != range.end(); ++i)
            {
              m_gpuInstanceDataCash[i].worldMatrix = objectTransform(i).worldMatrix().transpose();
            }
          });
    }

    FVector<Vec3> m_positions;
    FVector<Quat> m_rotations;
    FVector<Vec3> m_scales;

    FVector<Vec3> m_velocities;
    FVector<Rot> m_angularVelocities;

    //FVector<int64> m_dirtyBits;
    FVector<core::SGpuInstanceData> m_gpuInstanceDataCash;

    gfx::CInstanceDataManager& m_instanceDataManager;
  };
}