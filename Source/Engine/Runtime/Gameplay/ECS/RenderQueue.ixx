module;
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
#include <DirectXPackedVector.h>
#include <algorithm>
#include <cmath>
#include <compare>
#include <tbb/parallel_sort.h>
export module Engine.Runtime.Gameplay.Ecs.RenderQueue;

import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.IdsExport;

import Engine.Foundation.EntityId;


namespace ecs
{
  constexpr uint16 c_maxBatchCount = 65535;

  struct RenderCommand
  {
    core::EntityId entity;
    Vec3 position;
    Quat rotation;
    Vec3 scale;
    core::CGpuMeshId meshId;
  };

  export class CRenderQueue
  {
  public:
    explicit CRenderQueue(size_t initCapacity)
    {
      m_commands.reserve(initCapacity);
      m_instanceTransforms.reserve(initCapacity);
      m_batches.reserve(32);
    }

    void push(core::EntityId id, const Vec3& position, const Quat& rotation, const Vec3& scale, const core::CGpuMeshId& meshId)
    {
      m_commands.push_back({id, position, rotation, scale, meshId});
    }

    void clear() noexcept
    {
      m_commands.clear();
      m_instanceTransforms.clear();
      m_batches.clear();
    }

    void build()
    {
      if (m_commands.empty())
        return;

      std::sort(
          m_commands.begin(),
          m_commands.end(),
          [](const RenderCommand& lhs, const RenderCommand& rhs)
          {
            return lhs.meshId < rhs.meshId;
          });

      auto currentFirstInstance = 0;
      auto currentMeshId        = m_commands[0].meshId;
      auto size                 = static_cast<int>(m_commands.size());

      for (int idx = 0; idx < size; ++idx)
      {
        auto szIndex = static_cast<size_t>(idx);
        const auto& cmd = m_commands.at(szIndex);

        auto rotation = cmd.rotation;
        if (rotation.w() < 0.0f)
        {
          rotation.x() = -rotation.x();
          rotation.y() = -rotation.y();
          rotation.z() = -rotation.z();
          rotation.w() = -rotation.w();
        }

        InstanceTransform transform;
        transform.position    = cmd.position;
        transform.batchIndex  = static_cast<uint16>(m_batches.size());
        transform.scaleX      = static_cast<uint16>(DirectX::PackedVector::XMConvertFloatToHalf(cmd.scale.x()));
        transform.scaleY      = static_cast<uint16>(DirectX::PackedVector::XMConvertFloatToHalf(cmd.scale.y()));
        transform.scaleZ      = static_cast<uint16>(DirectX::PackedVector::XMConvertFloatToHalf(cmd.scale.z()));
        transform.rotX        = math::quantizeQuatComponent(rotation.x());
        transform.rotY        = math::quantizeQuatComponent(rotation.y());
        transform.rotZ        = math::quantizeQuatComponent(rotation.z());
        m_instanceTransforms.push_back(transform);

        bool isLast     = (idx == size - 1);
        bool keyChanged = (idx < size - 1) && (m_commands[szIndex + 1].meshId != currentMeshId);

        if (keyChanged || isLast)
        {
          CHECK_MSG(m_batches.size() < c_maxBatchCount, "Instanced batch count exceeds uint16 range")

          auto instanceCount = (idx - currentFirstInstance) + 1;

          m_batches.push_back(
              core::RenderBatch{
                  cmd.meshId,
                  static_cast<uint32>(currentFirstInstance),
                  static_cast<uint32>(instanceCount)
              });

          if (!isLast)
          {
            currentFirstInstance = idx + 1;
            currentMeshId        = m_commands[szIndex + 1].meshId;
          }
        }
      }
    }


    const FVector<InstanceTransform>& instanceTransforms() const noexcept { return m_instanceTransforms; }
    const FVector<core::RenderBatch>& batches() const noexcept { return m_batches; }

  private:
    FVector<RenderCommand> m_commands;
    FVector<InstanceTransform> m_instanceTransforms;
    FVector<core::RenderBatch> m_batches;
  };
}