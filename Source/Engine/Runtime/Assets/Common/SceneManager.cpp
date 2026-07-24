module;
#include <Core/CheckMacros.h>

module Engine.Runtime.Assets.SceneManager;
import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.MeshNames;
import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.Logger;



asset::CSceneManager::CSceneManager(gfx::CRenderResourceManager& manager)
  : m_gfxResourceManager{manager}
{
  loadMesh(c_duckMeshName);
  loadMesh(c_helmetMeshName);
  loadMesh(c_suzanneMeshName);
}

const asset::CMeshAsset* asset::CSceneManager::mesh(FStringView name) const
{

}

const asset::CMeshAsset* asset::CSceneManager::loadMesh(FStringView name)
{

}

const core::LoadedScene* asset::CSceneManager::loadScene(FStringView name)
{
  auto scene = loadGltfScene(name);
  auto meshletGeometry = buildMeshlets(scene.meshes);
}

const core::LoadedScene* asset::CSceneManager::scene(FStringView name) const
{
}

core::CGpuTextureId asset::CSceneManager::resolveTexture(
    const core::RawSceneData& raw,
    int32 imageIndex,
    bool srgb,
    FHashFlatMap<uint64, core::CGpuTextureId>& cache)
{
  if (imageIndex < 0 || imageIndex >= static_cast<int32>(raw.images.size()))
    return {};

  const uint64 key = (static_cast<uint64>(imageIndex) << 1) | (srgb ? 1u : 0u);
  if (auto it = cache.find(key); it != cache.end())
    return it->second;

  const auto decoded = m_textureDecoder.decode(raw.images[imageIndex], srgb);
  if (!decoded.valid)
    return {};

  const auto id = m_gfxResourceManager.allocateTexture(decoded);
  cache.emplace(key, id);
  return id;
}