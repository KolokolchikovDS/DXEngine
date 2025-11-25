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

    core::CAssetId id() const noexcept { return m_assetId; }
    std::string_view name() const noexcept { return m_name; }

    const core::SMeshDrawingInfo& drawingInfo() const noexcept { return m_gpuMesh.drawingInfo(); }

  private:
    FString m_name;
    core::CAssetId m_assetId;
    gfx::CGpuMesh m_gpuMesh;
  };
}