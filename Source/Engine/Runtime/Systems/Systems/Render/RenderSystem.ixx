export module Engine.Runtime.Systems.Render;

import Engine.Runtime.Systems.Render.MeshBatch;

import Engine.Runtime.Assets.MeshManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.InstanceId;
import Engine.Foundation.AssetId;

import <cassert>;


namespace sys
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

      if (const auto it = m_meshBatches.find(assetId); it != m_meshBatches.end())
        it->second.addInstance(data.instanceId);
      else
      {
        CMeshBatch batch{*data.pMeshAsset};
        batch.addInstance(data.instanceId);
        m_meshBatches.emplace(assetId, std::move(batch));
      }
    }

    void detachRenderData(core::CAssetId assetId, core::CInstanceId instanceId)
    {
      if (const auto it = m_meshBatches.find(assetId); it != m_meshBatches.end())
        it->second.removeInstance(instanceId);
    }

    const FHashFlatMap<core::CAssetId, CMeshBatch>& meshBatches() const noexcept
    {
      return m_meshBatches;
    }

  private:
    FHashFlatMap<core::CAssetId, CMeshBatch> m_meshBatches; // TODO: replace on BatchKey
  };
}