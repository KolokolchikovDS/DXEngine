export module Engine.Runtime.Assets.SceneManager;
export import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.PrimitiveCreationData;
import Engine.Runtime.Assets.TextureDecoder;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.GpuTextureId;


namespace asset
{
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
        bool srgb,
        FHashFlatMap<uint64, core::CGpuTextureId>& cache);


    gfx::CRenderResourceManager& m_gfxResourceManager;

    CTextureDecoder m_textureDecoder;
  };
}