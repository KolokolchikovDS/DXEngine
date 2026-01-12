module;
#include <Core/CheckMacros.h>

module Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.Logger;


asset::CMeshManager::CMeshManager(gfx::CGpuMeshBuffer& geoManager)
  : m_primitiveMeshFactory{geoManager}
{
  createBuiltInPrimitives();

  auto res = loadMeshFromGltfFile("Duck");
}

core::CAssetId asset::CMeshManager::createPrimitiveBoxMesh(const SBoxCreatingData& data, const FString& name)
{
  auto pBox = m_primitiveMeshFactory.createBox(data, name);
  CHECK(pBox)
  return emplaceNewPrimitive(std::move((pBox)));
}

core::CAssetId asset::CMeshManager::createPrimitiveSphereMesh(const SSphereCreatingData& data, const FString& name)
{
  auto pSphere = m_primitiveMeshFactory.createSphere(data, name);
  CHECK(pSphere)
  return emplaceNewPrimitive(std::move((pSphere)));
}

core::CAssetId asset::CMeshManager::createPrimitiveGeosphereMesh(const SGeosphereCreatingData& data, const FString& name)
{
  auto pGeoSphere = m_primitiveMeshFactory.createGeosphere(data, name);
  CHECK(pGeoSphere)
  return emplaceNewPrimitive(std::move((pGeoSphere)));
}

core::CAssetId asset::CMeshManager::createPrimitiveCylinderMesh(const SCylinderCreatingData& data, const FString& name)
{
  auto pCylinder = m_primitiveMeshFactory.createCylinder(data, name);
  CHECK(pCylinder)
  return emplaceNewPrimitive(std::move((pCylinder)));
}

core::CAssetId asset::CMeshManager::createPrimitiveGridMesh(const SGridCreatingData& data, const FString& name)
{
  auto pGrid = m_primitiveMeshFactory.createGrid(data, name);
  CHECK(pGrid)
  return emplaceNewPrimitive(std::move((pGrid)));
}

bool asset::CMeshManager::contains(core::CAssetId id) const
{
  return m_meshes.contains(id);
}

const asset::CMeshAsset* asset::CMeshManager::mesh(core::CAssetId id) const
{
  if (contains(id))
    return m_meshes.at(id).get();
  return nullptr;
}

const asset::CMeshAsset* asset::CMeshManager::builtInPrimitiveMesh(EPrimitiveType type) const
{
  if (const auto pMesh = findBuiltInPrimitiveMesh(type))
    return pMesh;
  return nullptr;
}

void asset::CMeshManager::createBuiltInPrimitives()
{
  if (auto pBox = m_primitiveMeshFactory.createBox(SBoxCreatingData{}, "baseBox"))
    emplaceBuiltInPrimitive(std::move(pBox), EPrimitiveType::Box);

  if (auto pSphere = m_primitiveMeshFactory.createSphere(SSphereCreatingData{}, "baseSphere"))
    emplaceBuiltInPrimitive(std::move(pSphere), EPrimitiveType::Sphere);

  if (auto pGeoSphere = m_primitiveMeshFactory.createGeosphere(SGeosphereCreatingData{}, "baseGeosphere"))
    emplaceBuiltInPrimitive(std::move(pGeoSphere), EPrimitiveType::Geosphere);

  if (auto pCylinder = m_primitiveMeshFactory.createCylinder(SCylinderCreatingData{}, "baseCylinder"))
    emplaceBuiltInPrimitive(std::move(pCylinder), EPrimitiveType::Cylinder);

  if (auto pGrid = m_primitiveMeshFactory.createGrid(SGridCreatingData{}, "baseGrid"))
    emplaceBuiltInPrimitive(std::move(pGrid), EPrimitiveType::Grid);
}

const asset::CMeshAsset* asset::CMeshManager::findBuiltInPrimitiveMesh(EPrimitiveType type) const
{
  if (const auto it = m_builtInPrimitiveIds.find(type); it != m_builtInPrimitiveIds.end())
    if (const auto it2 = m_meshes.find(it->second); it2 != m_meshes.end())
      return it2->second.get();
  return nullptr;
}

void asset::CMeshManager::emplaceBuiltInPrimitive(FUniquePtr<CMeshAsset> pMesh, EPrimitiveType type)
{
  const auto id = pMesh->id();
  m_builtInPrimitiveIds.emplace(type, id);
  m_meshes.emplace(id, std::move(pMesh));
}

core::CAssetId asset::CMeshManager::emplaceNewPrimitive(FUniquePtr<CMeshAsset> pMesh)
{
  const auto id = pMesh->id();
  m_meshes.emplace(id, std::move(pMesh));
  return id;
}
