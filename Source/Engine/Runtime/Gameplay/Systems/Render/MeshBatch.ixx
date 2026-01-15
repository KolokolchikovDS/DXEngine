export module Engine.Runtime.Gameplay.Systems.Render.MeshBatch;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.InstanceId;
import Engine.Foundation.RenderTypes;

import Engine.Runtime.Assets.MeshManager;

namespace gameplay
{
  export class CMeshBatch
  {
  public:
    using instances_type = FVector<core::CInstanceId>::value_type;


    explicit CMeshBatch(const asset::CMeshAsset& meshAsset)
      : m_relatedAssetId(meshAsset.id()),
        m_drawingInfo{meshAsset.renderItem()},
        m_meshletRenderItem{meshAsset.meshletRenderItem()}
    {
    }

    CMeshBatch(const CMeshBatch&)            = delete;
    CMeshBatch& operator=(const CMeshBatch&) = delete;

    CMeshBatch(CMeshBatch&&) noexcept            = default;
    CMeshBatch& operator=(CMeshBatch&&) noexcept = default;

    void addInstance(core::CInstanceId id)
    {
      m_instances.push_back(id);
    }

    // void removeInstance(core::CInstanceId id)
    // {
    //   m_instances.erase(id);
    // }

    const FVector<core::CInstanceId>& instanceIndexes() const noexcept { return m_instances; }
    core::SMeshDrawingInfo drawingInfo() const noexcept { return m_drawingInfo; }
    core::SMeshletRenderItem meshletInfo()  const noexcept { return m_meshletRenderItem; }

  private:
    FVector<core::CInstanceId> m_instances;
    core::CAssetId m_relatedAssetId;
    core::SMeshDrawingInfo m_drawingInfo;
    core::SMeshletRenderItem m_meshletRenderItem;
  };
}