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
    Matrix world;
    Matrix mvp;
    core::CGpuMeshId meshId;
  };

  export class CRenderQueue
  {
  public:
    explicit CRenderQueue(size_t initCapacity)
    {
      m_commands.reserve(initCapacity);
      m_instanceData.reserve(initCapacity);
      m_batches.reserve(32);
    }

    void push(core::EntityId id, const Matrix& world, const Matrix& mvp, const core::CGpuMeshId& meshId)
    {
      m_commands.push_back({id, world, mvp, meshId});
    }

    void clear() noexcept
    {
      m_commands.clear();
      m_instanceData.clear();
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
        m_instanceData.push_back({cmd.world, cmd.mvp, static_cast<uint32>(m_batches.size())});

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


    const FVector<InstanceData>& instanceData() const noexcept { return m_instanceData; }
    const FVector<core::RenderBatch>& batches() const noexcept { return m_batches; }

  private:
    FVector<RenderCommand> m_commands;
    FVector<InstanceData> m_instanceData;
    FVector<core::RenderBatch> m_batches;
  };
}