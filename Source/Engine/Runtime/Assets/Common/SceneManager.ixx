export module Engine.Runtime.Assets.SceneManager;
export import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.PrimitiveCreationData;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.RenderTypes;


namespace asset
{
  export class CSceneManager
  {
  public:
    explicit CSceneManager(gfx::CRenderResourceManager&);
    
    const CMeshAsset*  loadMesh(FStringView name);
    const core::LoadedScene* loadScene(FStringView name);

    const CMeshAsset*  mesh(FStringView name) const;
    const core::LoadedScene* scene(FStringView name) const;
    
  private:
    gfx::CRenderResourceManager& m_gfxResourceManager;
    

    
  };
}