export module Engine.Runtime.Assets.MeshManager:Mesh;

import Engine.Graphics.GeometryManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;

import <string>;


namespace asset
{
  export class CMeshAsset
  {
  public:
    explicit CMeshAsset(const FString& name, core::CAssetId assetId, const gfx::CGpuMesh& gpuMesh)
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
        m_gpuMesh{std::exchange(rhs.m_gpuMesh, gfx::CGpuMesh{})}
    {
    }

    CMeshAsset& operator=(CMeshAsset&& rhs) noexcept
    {
      m_name    = std::exchange(rhs.m_name, {});
      m_assetId = std::exchange(rhs.m_assetId, core::CAssetId{});
      m_gpuMesh = std::exchange(rhs.m_gpuMesh, gfx::CGpuMesh{});
      return *this;
    }

    core::CAssetId id() const noexcept { return m_assetId; }
    std::string_view name() const noexcept { return m_name; }

    const core::SMeshDrawingInfo& renderItem() const noexcept { return m_gpuMesh.renderItem(); }

  private:
    FString m_name;
    core::CAssetId m_assetId;
    gfx::CGpuMesh m_gpuMesh;
  };
}