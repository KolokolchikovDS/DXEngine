module;
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
#include <compare>
#include <tbb/parallel_sort.h>
export module Engine.Runtime.Gameplay.Ecs.RenderQueue;

import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.GpuMeshId;

import Engine.Foundation.EntityId;


namespace ecs
{
  struct RenderCommand
  {
    core::EntityId entity;
    Vec3 position;
    Quat rotation;
    float scale;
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

    void push(core::EntityId id, const Vec3& position, const Quat& rotation, float scale, const core::CGpuMeshId& meshId)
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
        m_instanceTransforms.push_back(
            {cmd.position,
             static_cast<uint32>(m_batches.size()),
             Vec4{cmd.rotation.x(), cmd.rotation.y(), cmd.rotation.z(), cmd.rotation.w()},
             Vec4{cmd.scale, cmd.scale, cmd.scale, 0.0f}});

        bool isLast     = (idx == size - 1);
        bool keyChanged = (idx < size - 1) && (m_commands[szIndex + 1].meshId != currentMeshId);

        if (keyChanged || isLast)
        {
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