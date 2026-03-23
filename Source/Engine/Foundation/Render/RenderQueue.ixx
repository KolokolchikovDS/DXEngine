export module Engine.Foundation.Render.Queue;

import Engine.Foundation.Render.Batch;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.MeshTypes;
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
    CGpuMeshId  meshId;

    uint32 getSortKey() const
    {
      return meshId.lodsOffset;
    }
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

    void push(EntityId id, const Matrix& world, const Matrix& mvp, const SMeshletRenderItem& item)
    {
      m_commands.push_back({id, world, mvp, item});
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
            return a.getSortKey() < b.getSortKey();
          });

      uint32 currentFirstInstance = 0;
      uint32 currentKey           = m_commands[0].getSortKey();

      for (int i = 0; i < m_commands.size(); ++i)
      {
        const auto& cmd = m_commands[i];
        m_instanceData.push_back({cmd.world, cmd.mvp});
        m_entities.push_back(cmd.entity);

        bool isLast     = (i == m_commands.size() - 1);
        bool keyChanged = (i < m_commands.size() - 1) && (m_commands[i + 1].getSortKey() != currentKey);

        if (keyChanged || isLast)
        {
          uint32_t instanceCount = (i - currentFirstInstance) + 1;

          m_batches.push_back(
              RenderBatch{
                  cmd.meshId,
                  currentFirstInstance,
                  instanceCount
              });

          if (!isLast)
          {
            currentFirstInstance = i + 1;
            currentKey           = m_commands[i + 1].getSortKey();
          }
        }
      }
    }


    const FVector<SGpuInstanceData>& matrices() const noexcept { return m_instanceData; }
    const FVector<RenderBatch>& batches()  const noexcept { return m_batches; }

  private:
    FVector<SRenderCommand> m_commands;
    FVector<SGpuInstanceData> m_instanceData;
    FVector<EntityId> m_entities;
    FVector<RenderBatch> m_batches;
  };
}