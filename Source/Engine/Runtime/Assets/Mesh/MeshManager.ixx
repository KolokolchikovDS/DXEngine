export module Engine.Runtime.Assets.MeshManager;
export import :Mesh;
export import :MeshFactory;
export import :PrimitiveCreationData;

import Engine.Graphics.Resources.Buffers.GpuMesh;
import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.RenderTypes;


namespace asset
{
  export class CMeshManager
  {
  public:
    explicit CMeshManager(gfx::CGpuBuffersManager&);

    core::CAssetId createPrimitiveBoxMesh(const SBoxCreatingData&, const FString&);
    core::CAssetId createPrimitiveSphereMesh(const SSphereCreatingData&, const FString&);
    core::CAssetId createPrimitiveGeosphereMesh(const SGeosphereCreatingData&, const FString&);
    core::CAssetId createPrimitiveCylinderMesh(const SCylinderCreatingData&, const FString&);
    core::CAssetId createPrimitiveGridMesh(const SGridCreatingData&, const FString&);

    bool contains(core::CAssetId) const;

    const CMeshAsset* mesh(const FString& meshName) const;
    const CMeshAsset* builtInPrimitiveMesh(EPrimitiveType) const;

  private:
    void createBuiltInPrimitives();
    void loadMesh(FStringView);
    const CMeshAsset* findBuiltInPrimitiveMesh(EPrimitiveType) const;
    void emplaceBuiltInPrimitive(FUniquePtr<CMeshAsset>, EPrimitiveType);
    core::CAssetId emplaceNewPrimitive(FUniquePtr<CMeshAsset>);

    gfx::CGpuBuffersManager& m_bufferManager;
    
    FHashFlatMap<core::CAssetId, FUniquePtr<CMeshAsset>> m_primitiveMeshes;
    FHashFlatMap<FString, FUniquePtr<CMeshAsset>> m_meshes;
    
    FHashFlatMap<EPrimitiveType, core::CAssetId> m_builtInPrimitiveIds;
    CMeshFactory m_meshFactory;
  };
}