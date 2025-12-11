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
  struct SObjectTransformData
  {
    bool isDirty = false;
    core::CInstanceId instanceId{};
    Transform transform{};
  };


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
      const auto objTransformSize = static_cast<int32>(m_objectsTransformData.size());
      const auto cashSize         = static_cast<int32>(m_gpuInstanceDataCash.size());

      assert(objTransformSize == cashSize);
      assert(intId <= objTransformSize);
      assert(intId <= cashSize);

      SObjectTransformData data{};
      data.isDirty    = false;
      data.transform  = transform;
      data.instanceId = id;

      core::SGpuInstanceData instanceData{transform.worldMatrix()};

      if (intId == objTransformSize && intId == cashSize)
      {
        m_objectsTransformData.push_back(std::move(data));
        m_gpuInstanceDataCash.push_back(std::move(instanceData));
      }
      else if (intId < objTransformSize && intId < cashSize)
      {
        m_objectsTransformData[intId] = std::move(data);
        m_gpuInstanceDataCash[intId]  = std::move(instanceData);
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
      m_objectsTransformData[intId] = {};
      m_gpuInstanceDataCash[intId]  = {};
    }

    Transform& objectTransform(core::CInstanceId id)
    {
      const auto intId = static_cast<int32>(id);

      assert(m_objectsTransformData.size() > 0);
      assert(intId >= 0 && intId < static_cast<int32>(m_objectsTransformData.size()));

      m_objectsTransformData[intId].isDirty = true;
      return m_objectsTransformData[intId].transform;
    }

    const Transform& objectTransform(core::CInstanceId id) const
    {
      const auto intId = static_cast<int32>(id);

      assert(m_objectsTransformData.size() > 0);
      assert(intId >= 0 && intId < static_cast<int32>(m_objectsTransformData.size()));

      return m_objectsTransformData[intId].transform;
    }

    void updateDirtyInstanceData()
    {
      assert(m_objectsTransformData.size() == m_gpuInstanceDataCash.size());
      const auto size = m_objectsTransformData.size();

      for (size_t i = 0; i < size; ++i)
      {
        if (const auto& data                   = m_objectsTransformData[i]; data.isDirty) // TODO: implement bit field with dirty flags
          m_gpuInstanceDataCash[i].worldMatrix = data.transform.worldMatrix();
      }
    }

    const FVector<core::SGpuInstanceData>& gpuInstanceData() const noexcept { return m_gpuInstanceDataCash; }

  private:
    FVector<SObjectTransformData> m_objectsTransformData;
    FVector<core::SGpuInstanceData> m_gpuInstanceDataCash;
    gfx::CInstanceDataManager& m_instanceDataManager;
  };
}