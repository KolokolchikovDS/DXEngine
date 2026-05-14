module;
#include <Shared/SharedRenderTypes.h>
export module Engine.Foundation.Render.Queue;

import Engine.Foundation.Render.Batch;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.GpuMeshId;

import Engine.Foundation.EntityId;

import <algorithm>;

namespace core
{
  struct SRenderCommand
  {
    EntityId entity;
    Matrix world;
    Matrix mvp;
    CGpuMeshId meshId;
  };

  export class CRenderQueue
  {
  public:
    explicit CRenderQueue(size_t initCapacity)
    {
      m_commands.reserve(initCapacity);
      m_instanceData.reserve(initCapacity);
      m_entities.reserve(initCapacity);
      m_batches.reserve(32);
    }

    void push(EntityId id, const Matrix& world, const Matrix& mvp, const CGpuMeshId& meshId)
    {
      m_commands.push_back({id, world, mvp, meshId});
    }

    void clear() noexcept
    {
      m_commands.clear();
      m_instanceData.clear();
      m_entities.clear();
      m_batches.clear();
    }

    void build()
    {
      if (m_commands.empty())
        return;

      std::sort(
          m_commands.begin(),
          m_commands.end(),
          [](const SRenderCommand& a, const SRenderCommand& b)
          {
            return a.meshId < b.meshId;
          });

      auto currentFirstInstance = 0;
      auto currentMeshId          = m_commands[0].meshId;
      auto size = static_cast<int>(m_commands.size());
      
      for (int i = 0; i < size; ++i)
      {
        auto szIndex = static_cast<size_t>(i);
        const auto& cmd = m_commands.at(szIndex);
        m_instanceData.push_back({cmd.world, cmd.mvp, static_cast<uint32>(m_batches.size())});
        m_entities.push_back(cmd.entity);

        bool isLast     = (i == size - 1);
        bool keyChanged = (i < size - 1) && (m_commands[szIndex + 1].meshId != currentMeshId);

        if (keyChanged || isLast)
        {
          auto instanceCount = (i - currentFirstInstance) + 1;

          m_batches.push_back(
              RenderBatch{
                  cmd.meshId,
                  static_cast<uint32>(currentFirstInstance),
                  static_cast<uint32>(instanceCount)
              });

          if (!isLast)
          {
            currentFirstInstance = i + 1;
            currentMeshId        = m_commands[szIndex + 1].meshId;
          }
        }
      }
    }


    const FVector<InstanceData>& matrices() const noexcept { return m_instanceData; }
    const FVector<RenderBatch>& batches() const noexcept { return m_batches; }

  private:
    FVector<SRenderCommand> m_commands;
    FVector<InstanceData> m_instanceData;
    FVector<EntityId> m_entities;
    FVector<RenderBatch> m_batches;
  };
}