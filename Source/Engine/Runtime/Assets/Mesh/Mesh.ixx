export module Engine.Runtime.Assets.MeshManager:Mesh;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;

import <string>;


namespace asset
{
  export class CMeshAsset
  {
  public:
    explicit CMeshAsset(const FString& name, core::CAssetId assetId, const core::CGpuMesh& gpuMesh)
      : m_name{name},
        m_assetId{assetId},
        m_gpuMesh{gpuMesh}
    {
    }

    CMeshAsset(const CMeshAsset&)            = delete;
    CMeshAsset& operator=(const CMeshAsset&) = delete;

    CMeshAsset(CMeshAsset&& rhs) noexcept
      : m_name{std::exchange(rhs.m_name, {})},
        m_assetId{std::exchange(rhs.m_assetId, core::CAssetId{})},
        m_gpuMesh{std::exchange(rhs.m_gpuMesh, core::CGpuMesh{})}
    {
    }

    CMeshAsset& operator=(CMeshAsset&& rhs) noexcept
    {
      m_name    = std::exchange(rhs.m_name, {});
      m_assetId = std::exchange(rhs.m_assetId, core::CAssetId{});
      m_gpuMesh = std::exchange(rhs.m_gpuMesh, core::CGpuMesh{});
      return *this;
    }

    core::CAssetId id() const noexcept { return m_assetId; }
    std::string_view name() const noexcept { return m_name; }

    const core::SMeshDrawingInfo& renderItem() const noexcept { return m_gpuMesh.renderItem(); }

    void setMeshletRenderItem(const core::SMeshletRenderItem& mri)
    {
      m_meshletRenderItem = mri;
    }

    const core::SMeshletRenderItem& meshletRenderItem() const noexcept { return m_meshletRenderItem; }

  private:
    FString m_name;
    core::CAssetId m_assetId;
    // TODO: Need refac this
    core::CGpuMesh m_gpuMesh;
    core::SMeshletRenderItem m_meshletRenderItem;
  };
}