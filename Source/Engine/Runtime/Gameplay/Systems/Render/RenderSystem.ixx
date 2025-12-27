export module Engine.Runtime.Gameplay.Systems.Render;

import Engine.Runtime.Gameplay.Systems.Render.MeshBatch;

import Engine.Runtime.Assets.MeshManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.InstanceId;
import Engine.Foundation.AssetId;

import <cassert>;


namespace gameplay
{
  export struct SRenderComponentData
  {
    core::CInstanceId instanceId;
    const asset::CMeshAsset* pMeshAsset;

    // TODO: isHidden, other flags, material data etc
  };


  export class CRenderSystem
  {
  public:
    CRenderSystem() = default;

    CRenderSystem(const CRenderSystem&)            = delete;
    CRenderSystem& operator=(const CRenderSystem&) = delete;
    CRenderSystem(CRenderSystem&&)                 = delete;
    CRenderSystem& operator=(CRenderSystem&&)      = delete;

    void attachRenderData(SRenderComponentData data)
    {
      assert(data.pMeshAsset != nullptr);

      const auto assetId = data.pMeshAsset->id();

      if (const auto it = m_assetIndexes.find(assetId); it != m_assetIndexes.end())
      {
        const auto index = it->second;
        assert(index >=0 && index < m_meshBatches.size());
        m_meshBatches[index].addInstance(data.instanceId);
      }
      else
      {
        CMeshBatch batch{*data.pMeshAsset};
        batch.addInstance(data.instanceId);
        m_meshBatches.push_back(std::move(batch));
        m_assetIndexes.emplace(assetId, m_nextIndex++);
      }
      ++m_objectCount;
    }

    int32 objectsCount() const noexcept { return m_objectCount; }

    // void detachRenderData(core::CAssetId assetId, core::CInstanceId instanceId)
    // {
    //   if (const auto it = m_indexes.find(assetId); it != m_indexes.end())
    //   {
    //     const auto index = it->second;
    //     assert(index >=0 && index < m_meshBatches.size());
    //     m_meshBatches[index].removeInstance(instanceId);
    //   }
    // }

    const FVector<CMeshBatch>& meshBatches() const noexcept
    {
      return m_meshBatches;
    }

  private:
    FVector<CMeshBatch> m_meshBatches; // TODO: replace on Strong Type
    FHashFlatMap<core::CAssetId, int32> m_assetIndexes; // TODO: replace on BatchKey
    int32 m_nextIndex   = 0;
    int32 m_objectCount = 0;
  };
}