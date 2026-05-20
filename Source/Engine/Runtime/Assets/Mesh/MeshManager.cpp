module;
#include <Core/CheckMacros.h>

module Engine.Runtime.Assets.MeshManager;
import :Mesh;

import Engine.Runtime.Assets.MeshNames;

import Engine.Foundation.Logger;


asset::CMeshManager::CMeshManager(gfx::CRenderResourceManager& manager)
  : m_bufferManager{manager},
    m_meshFactory{manager.meshletResources()}
{
  loadMesh(c_duckMeshName);
  loadMesh(c_helmetMeshName);
  loadMesh(c_suzanneMeshName);
}

bool asset::CMeshManager::contains(core::CAssetId id) const
{
  return m_primitiveMeshes.contains(id);
}

const asset::CMeshAsset* asset::CMeshManager::mesh(FStringView name) const
{
  // TODO: implement hash of string_view.
  if (auto it = m_meshes.find(FString{name}); it != m_meshes.end())
    return it->second.get();
  return nullptr;;
}

void asset::CMeshManager::loadMesh(FStringView name)
{
  auto pRes = m_meshFactory.createMesh(name);
  if (pRes)
    m_meshes.emplace(FString{name}, std::move(pRes));
}

core::CAssetId asset::CMeshManager::emplaceNewPrimitive(FUniquePtr<CMeshAsset> pMesh)
{
  const auto id = pMesh->assetId();
  m_primitiveMeshes.emplace(id, std::move(pMesh));
  return id;
}