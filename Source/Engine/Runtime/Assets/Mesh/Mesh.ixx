export module Engine.Runtime.Assets.MeshManager:Mesh;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.MeshTypes;
import Engine.Foundation.IdExport;

import <string>;


namespace asset
{
  export class CMeshAsset
  {
  public:
    explicit CMeshAsset(std::string_view name, const core::BoundingSphere& bounds, core::CAssetId assetId, core::CGpuMeshId gpuMeshId)
      : m_name{name},
        m_bounds{bounds},
        m_assetId{assetId},
        m_gpuMeshId{gpuMeshId}
    {
    }

    CMeshAsset(const CMeshAsset&)            = delete;
    CMeshAsset& operator=(const CMeshAsset&) = delete;

    CMeshAsset(CMeshAsset&& rhs) noexcept
      : m_name{std::exchange(rhs.m_name, {})},
        m_bounds{std::exchange(rhs.m_bounds, {})},
        m_assetId{std::exchange(rhs.m_assetId, core::CAssetId{})},
        m_gpuMeshId{std::exchange(rhs.m_gpuMeshId, core::CGpuMeshId{})}
    {
    }

    CMeshAsset& operator=(CMeshAsset&& rhs) noexcept
    {
      m_name      = std::exchange(rhs.m_name, {});
      m_bounds    = std::exchange(rhs.m_bounds, {});
      m_assetId   = std::exchange(rhs.m_assetId, core::CAssetId{});
      m_gpuMeshId = std::exchange(rhs.m_gpuMeshId, core::CGpuMeshId{});
      return *this;
    }

    core::CAssetId assetId() const noexcept { return m_assetId; }
    core::BoundingSphere bounds() const noexcept { return m_bounds; }
    core::CGpuMeshId gpuId() const noexcept { return m_gpuMeshId; }
    std::string_view name() const noexcept { return m_name; }

  private:
    FString m_name;
    core::BoundingSphere m_bounds;
    core::CAssetId m_assetId;
    core::CGpuMeshId m_gpuMeshId;
    // TODO: add materialId
  };
}