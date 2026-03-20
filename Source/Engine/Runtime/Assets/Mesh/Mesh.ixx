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
    explicit CMeshAsset(const FString& name, core::CAssetId assetId, const core::CGpuMeshId& gpuMeshId)
      : m_name{name},
        m_assetId{assetId},
        m_gpuMeshId{gpuMeshId}
    {
    }

    CMeshAsset(const CMeshAsset&)            = delete;
    CMeshAsset& operator=(const CMeshAsset&) = delete;

    CMeshAsset(CMeshAsset&& rhs) noexcept
      : m_name{std::exchange(rhs.m_name, {})},
        m_assetId{std::exchange(rhs.m_assetId, core::CAssetId{})},
        m_gpuMeshId{std::exchange(rhs.m_gpuMeshId, core::CGpuMesh{})}
    {
    }

    CMeshAsset& operator=(CMeshAsset&& rhs) noexcept
    {
      m_name      = std::exchange(rhs.m_name, {});
      m_assetId   = std::exchange(rhs.m_assetId, core::CAssetId{});
      m_gpuMeshId = std::exchange(rhs.m_gpuMeshId, core::CGpuMesh{});
      return *this;
    }

    core::CAssetId assetId() const noexcept { return m_assetId; }
    core::CGpuMeshId gpuId() const noexcept { return m_gpuMeshId; }
    std::string_view name() const noexcept { return m_name; }

  private:
    FString m_name;
    core::CAssetId m_assetId;
    core::CGpuMeshId m_gpuMeshId;
    // TODO: add materialId
  };
}