export module Engine.Runtime.Assets.MeshManager:MeshFactory;
import :PrimitiveCreationData;
import :Mesh;

import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.Logger;
import <optional>;
import <cassert>;


namespace asset
{
  export class CMeshFactory
  {
  public:
    explicit CMeshFactory(gfx::CRenderResourceManager& renderResources)
      : m_renderResources{renderResources}
    {
    }

    FUniquePtr<CMeshAsset> createMesh(std::string_view name);

  private:
    gfx::CRenderResourceManager& m_renderResources;
  };
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createMesh(std::string_view name)
{
  auto meshData = loadMeshFromGltfFile(name);

  if (meshData.empty())
  {
    logError("Failed to load mesh from GLTF file", name);
    return nullptr;
  }

  auto meshletGeo = buildMeshlets(meshData.front());
  auto bounds     = meshletGeo.meshBounds;
  auto meshId     = m_renderResources.allocateMesh(std::move(meshletGeo));
  return makeUniquePtr<CMeshAsset>(name, bounds, core::CAssetId{}, meshId);
}