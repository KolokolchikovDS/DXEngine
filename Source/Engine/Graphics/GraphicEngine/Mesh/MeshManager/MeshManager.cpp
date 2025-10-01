module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.MeshManager;
import Engine.Graphics.GraphicsEngine.PrimitiveMeshFactory;
import Engine.Foundation.CoreTypes;
import <memory>;


gfx::CMeshManager::CMeshManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshAllocator = makeUniquePtr<CMeshBufferAllocator>(m_device);
  createBaseGeometryMeshes();
}

const gfx::CMesh* gfx::CMeshManager::getMesh(const FString& name) const
{
  if (m_meshes.contains(name))
    return m_meshes.at(name).get();
  return nullptr;
}

bool gfx::CMeshManager::createMesh(EPrimitiveType type, const SBaseCreationData* pData, const FString& name)
{
  if (m_meshes.contains(name))
    return false;
  
  switch (type)
  {
  case EPrimitiveType::Box:
  {
    if (auto pConcreteData = dynamic_cast<const SBoxCreatingData*>(pData))
    {
      m_meshes.emplace(name, createBoxMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  case EPrimitiveType::Sphere:
  {
    if (auto pConcreteData = dynamic_cast<const SSphereCreatingData*>(pData))
    {
      m_meshes.emplace(name, createSphereMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  case EPrimitiveType::Geosphere:
  {
    if (auto pConcreteData = dynamic_cast<const SGeosphereCreatingData*>(pData))
    {
      m_meshes.emplace(name, createGeosphereMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  case EPrimitiveType::Cylinder:
  {
    if (auto pConcreteData = dynamic_cast<const SCylinderCreatingData*>(pData))
    {
      m_meshes.emplace(name, createCylinderMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  case EPrimitiveType::Grid:
  {
    if (auto pConcreteData = dynamic_cast<const SGridCreatingData*>(pData))
    {
      m_meshes.emplace(name, createGridMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  default:
    return false;
  }
}

void gfx::CMeshManager::createBaseGeometryMeshes()
{
  m_meshes.emplace(FString("baseBox"),      createBoxMesh(*m_meshAllocator, SBoxCreatingData{}));
  m_meshes.emplace(FString("baseSphere"),   createSphereMesh(*m_meshAllocator, SSphereCreatingData{}));
  m_meshes.emplace(FString("baseGeosphere"),createGeosphereMesh(*m_meshAllocator, SGeosphereCreatingData{}));
  m_meshes.emplace(FString("baseCylinder"), createCylinderMesh(*m_meshAllocator, SCylinderCreatingData{}));
  m_meshes.emplace(FString("baseGrid"),     createGridMesh(*m_meshAllocator, SGridCreatingData{}));
}