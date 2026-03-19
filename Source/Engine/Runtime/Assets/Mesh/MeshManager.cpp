module;
#include <Core/CheckMacros.h>

module Engine.Runtime.Assets.MeshManager;
import :Mesh;

import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;
import Engine.Runtime.Assets.MeshNames;

import Engine.Foundation.Logger;

import <optional>;


asset::CMeshManager::CMeshManager(gfx::CGpuBuffersManager& manager)
  : m_bufferManager{manager},
    m_meshFactory{manager.meshBuffer()}
{
  createBuiltInPrimitives();
  
  auto res             = loadMeshFromGltfFile(c_duckMeshName);

  auto mesh            = m_meshFactory.createMesh(res.front(), c_duckMeshName);

  // TODO: Need refactor this test code
  auto meshletGeo = buildMeshlets(res.front());
  auto meshletRI = m_bufferManager.meshletBuffer().allocateMesh(std::move(meshletGeo));
  mesh->setMeshletRenderItem(meshletRI);

  m_meshes.emplace(FString{c_duckMeshName}, std::move(mesh));
}

core::CAssetId asset::CMeshManager::createPrimitiveBoxMesh(const SBoxCreatingData& data, const FString& name)
{
  auto pBox = m_meshFactory.createBox(data, name);
  CHECK(pBox)
  return emplaceNewPrimitive(std::move((pBox)));
}

core::CAssetId asset::CMeshManager::createPrimitiveSphereMesh(const SSphereCreatingData& data, const FString& name)
{
  auto pSphere = m_meshFactory.createSphere(data, name);
  CHECK(pSphere)
  return emplaceNewPrimitive(std::move((pSphere)));
}

core::CAssetId asset::CMeshManager::createPrimitiveGeosphereMesh(const SGeosphereCreatingData& data, const FString& name)
{
  auto pGeoSphere = m_meshFactory.createGeosphere(data, name);
  CHECK(pGeoSphere)
  return emplaceNewPrimitive(std::move((pGeoSphere)));
}

core::CAssetId asset::CMeshManager::createPrimitiveCylinderMesh(const SCylinderCreatingData& data, const FString& name)
{
  auto pCylinder = m_meshFactory.createCylinder(data, name);
  CHECK(pCylinder)
  return emplaceNewPrimitive(std::move((pCylinder)));
}

core::CAssetId asset::CMeshManager::createPrimitiveGridMesh(const SGridCreatingData& data, const FString& name)
{
  auto pGrid = m_meshFactory.createGrid(data, name);
  CHECK(pGrid)
  return emplaceNewPrimitive(std::move((pGrid)));
}

bool asset::CMeshManager::contains(core::CAssetId id) const
{
  return m_primitiveMeshes.contains(id);
}

const asset::CMeshAsset* asset::CMeshManager::mesh(const FString& meshName) const
{
  if (auto it = m_meshes.find(meshName); it != m_meshes.end())
    return it->second.get();
  return nullptr;;
}

const asset::CMeshAsset* asset::CMeshManager::builtInPrimitiveMesh(EPrimitiveType type) const
{
  if (const auto pMesh = findBuiltInPrimitiveMesh(type))
    return pMesh;
  return nullptr;
}

void asset::CMeshManager::createBuiltInPrimitives()
{
  if (auto pBox = m_meshFactory.createBox(SBoxCreatingData{}, "baseBox"))
    emplaceBuiltInPrimitive(std::move(pBox), EPrimitiveType::Box);

  if (auto pSphere = m_meshFactory.createSphere(SSphereCreatingData{}, "baseSphere"))
    emplaceBuiltInPrimitive(std::move(pSphere), EPrimitiveType::Sphere);

  if (auto pGeoSphere = m_meshFactory.createGeosphere(SGeosphereCreatingData{}, "baseGeosphere"))
    emplaceBuiltInPrimitive(std::move(pGeoSphere), EPrimitiveType::Geosphere);

  if (auto pCylinder = m_meshFactory.createCylinder(SCylinderCreatingData{}, "baseCylinder"))
    emplaceBuiltInPrimitive(std::move(pCylinder), EPrimitiveType::Cylinder);

  if (auto pGrid = m_meshFactory.createGrid(SGridCreatingData{}, "baseGrid"))
    emplaceBuiltInPrimitive(std::move(pGrid), EPrimitiveType::Grid);
}

const asset::CMeshAsset* asset::CMeshManager::findBuiltInPrimitiveMesh(EPrimitiveType type) const
{
  if (const auto it = m_builtInPrimitiveIds.find(type); it != m_builtInPrimitiveIds.end())
    if (const auto it2 = m_primitiveMeshes.find(it->second); it2 != m_primitiveMeshes.end())
      return it2->second.get();
  return nullptr;
}

void asset::CMeshManager::emplaceBuiltInPrimitive(FUniquePtr<CMeshAsset> pMesh, EPrimitiveType type)
{
  const auto id = pMesh->id();
  m_builtInPrimitiveIds.emplace(type, id);
  m_primitiveMeshes.emplace(id, std::move(pMesh));
}

core::CAssetId asset::CMeshManager::emplaceNewPrimitive(FUniquePtr<CMeshAsset> pMesh)
{
  const auto id = pMesh->id();
  m_primitiveMeshes.emplace(id, std::move(pMesh));
  return id;
}