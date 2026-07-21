module;
#include <Core/CheckMacros.h>

module Engine.Runtime.Assets.SceneManager;
import Engine.Runtime.Assets.MeshAsset;

import Engine.Runtime.Assets.MeshNames;

import Engine.Foundation.Logger;


asset::CSceneManager::CSceneManager(gfx::CRenderResourceManager& manager)
  : m_gfxResourceManager{manager},
    m_sceneLoader{manager}
{
  loadMesh(c_duckMeshName);
  loadMesh(c_helmetMeshName);
  loadMesh(c_suzanneMeshName);
}

bool asset::CSceneManager::contains(core::CAssetId id) const
{
  return m_primitiveMeshes.contains(id);
}

const asset::CMeshAsset* asset::CSceneManager::mesh(FStringView name) const
{
  // TODO: implement hash of string_view.
  if (auto it = m_meshes.find(FString{name}); it != m_meshes.end())
    return it->second.get();
  return nullptr;;
}

void asset::CSceneManager::loadMesh(FStringView name)
{
  auto pRes = m_sceneLoader.createMesh(name);
  if (pRes)
    m_meshes.emplace(FString{name}, std::move(pRes));
}

core::CAssetId asset::CSceneManager::emplaceNewPrimitive(FUniquePtr<CMeshAsset> pMesh)
{
  auto id = pMesh->assetId();
  m_primitiveMeshes.emplace(id, std::move(pMesh));
  return id;
}