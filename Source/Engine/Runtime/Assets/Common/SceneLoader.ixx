module;
#include <utility>
export module Engine.Runtime.Assets.SceneLoader;
import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.PrimitiveCreationData;

import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.Logger;


namespace asset
{
  export class CSceneLoader
  {
  public:
    explicit CSceneLoader(gfx::CRenderResourceManager& renderResources)
      : m_renderResources{renderResources}
    {
    }

    CGpuSceneHandle load(FStringView name);

  private:
    core::CGpuTextureId resolveTexture(const core::RawSceneData&, int32 imageIndex, bool srgb,
                                       FHashFlatMap<uint64, core::CGpuTextureId>& cache);
    void loadMaterials(const core::RawSceneData&, CGpuSceneHandle&);
    void loadMeshes(const core::RawSceneData&, CGpuSceneHandle&);
    void buildNodes(const core::RawSceneData&, CGpuSceneHandle&);

    gfx::CRenderResourceManager& m_renderResources;
    CGltfImporter   m_importer;
    CTextureDecoder m_decoder;
  };
}