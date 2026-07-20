module;
#include <utility>
export module Engine.Runtime.Assets.MeshManager:MeshFactory;
import :PrimitiveCreationData;
import :Mesh;

import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.Logger;



namespace asset
{
  export class CMeshFactory
  {
  public:
    explicit CMeshFactory(gfx::CRenderResourceManager& renderResources)
      : m_renderResources{renderResources}
    {
    }

    FUniquePtr<CMeshAsset> createMesh(FStringView name);

  private:
    gfx::CRenderResourceManager& m_renderResources;
  };
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createMesh(FStringView name)
{
  auto sceneData = loadMeshFromGltfFile(name);
  
  auto meshletGeo = buildMeshlets(sceneData.meshes);
  auto bounds     = meshletGeo.meshBounds;
  auto meshId     = m_renderResources.allocateMesh(std::move(meshletGeo));
  return makeUniquePtr<CMeshAsset>(name, bounds, core::CAssetId{}, meshId);
}