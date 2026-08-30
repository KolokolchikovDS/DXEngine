export module Engine.Runtime.Assets.SceneManager;
export import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.PrimitiveCreationData;
import Engine.Runtime.Assets.TextureDecoder;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.GpuTextureId;
import Engine.Foundation.MaterialId;
import Engine.Foundation.Math;


namespace asset
{
  struct MaterialData
  {
    core::RawMaterialData raw;
    core::CGpuTextureId baseColor         = core::CGpuTextureId::invalid();
    core::CGpuTextureId metallicRoughness = core::CGpuTextureId::invalid();
    core::CGpuTextureId normal            = core::CGpuTextureId::invalid();
    core::CGpuTextureId occlusion         = core::CGpuTextureId::invalid();
    core::CGpuTextureId emissive          = core::CGpuTextureId::invalid();
    int32 globalIndex = -1;
  };

  export class CSceneManager
  {
  public:
    explicit CSceneManager(gfx::CRenderResourceManager&);

    const CMeshAsset* loadMesh(FStringView name);
    const core::LoadedScene* loadScene(FStringView name);

    const CMeshAsset* mesh(FStringView name) const;
    const core::LoadedScene* scene(FStringView name) const;

  private:
    core::CGpuTextureId resolveTexture(
        const core::RawSceneData& raw,
        int32 imageIndex,
        core::ETextureSemantic semantic,
        FHashFlatMap<uint64, core::CGpuTextureId>& cache);

    core::CMaterialId createMaterial(
        const core::RawSceneData& raw,
        const core::RawMaterialData& material,
        FHashFlatMap<uint64, core::CGpuTextureId>& cache);

    Matrix computeWorldTransform(const core::RawSceneData& raw, int32 nodeIndex) const;


    gfx::CRenderResourceManager& m_gfxResourceManager;

    CTextureDecoder m_textureDecoder;

    FHashFlatMap<FString, FUniquePtr<CMeshAsset>> m_meshes;
    FHashFlatMap<FString, FUniquePtr<core::LoadedScene>> m_scenes;
    FHashFlatMap<core::CMaterialId, MaterialData> m_materials;
  };
}