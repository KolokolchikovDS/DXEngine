export module Engine.Runtime.Assets.MeshManager:Mesh;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.MeshId;
import <string>;

namespace asset
{
  export class CMeshAsset
  {
  public:
    explicit CMeshAsset(const FString& name, core::CAssetId assetId, core::CMeshId meshId)
      : m_name{name},
        m_assetId{assetId},
        m_meshId{meshId}
    {
    }

    core::CAssetId assetId() const noexcept { return m_assetId; }
    core::CMeshId meshId() const noexcept { return m_meshId; }
    std::string_view name() const noexcept { return m_name; }

  private:
    FString m_name;
    core::CAssetId m_assetId;
    core::CMeshId m_meshId;
  };
}