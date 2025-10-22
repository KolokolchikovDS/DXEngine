module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Graphics.GraphicsEngine.PrimitiveMeshFactory;
import Engine.Foundation.CoreTypes;
import <memory>;


gfx::CAllocatedMeshManager::CAllocatedMeshManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshAllocator = makeUniquePtr<CMeshBufferAllocator>(m_device);
  createBaseGeometryMeshes();
}

const gfx::CMesh* gfx::CAllocatedMeshManager::getMesh(const FString& name) const
{
  if (m_allocatedMeshes.contains(name))
    return m_allocatedMeshes.at(name).get();
  return nullptr;
}

bool gfx::CAllocatedMeshManager::createMesh(EPrimitiveType type, const SBaseCreationData* pData, const FString& name)
{
  if (m_allocatedMeshes.contains(name))
    return false;
  
  switch (type)
  {
  case EPrimitiveType::Box:
  {
    if (auto pConcreteData = dynamic_cast<const SBoxCreatingData*>(pData))
    {
      m_allocatedMeshes.emplace(name, createBoxMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  case EPrimitiveType::Sphere:
  {
    if (auto pConcreteData = dynamic_cast<const SSphereCreatingData*>(pData))
    {
      m_allocatedMeshes.emplace(name, createSphereMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  case EPrimitiveType::Geosphere:
  {
    if (auto pConcreteData = dynamic_cast<const SGeosphereCreatingData*>(pData))
    {
      m_allocatedMeshes.emplace(name, createGeosphereMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  case EPrimitiveType::Cylinder:
  {
    if (auto pConcreteData = dynamic_cast<const SCylinderCreatingData*>(pData))
    {
      m_allocatedMeshes.emplace(name, createCylinderMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  case EPrimitiveType::Grid:
  {
    if (auto pConcreteData = dynamic_cast<const SGridCreatingData*>(pData))
    {
      m_allocatedMeshes.emplace(name, createGridMesh(*m_meshAllocator, *pConcreteData));
      return true;
    }
    return false;
  }
  default:
    return false;
  }
}

void gfx::CAllocatedMeshManager::createBaseGeometryMeshes()
{
  m_allocatedMeshes.emplace(FString("baseBox"),      createBoxMesh(*m_meshAllocator, SBoxCreatingData{}));
  m_allocatedMeshes.emplace(FString("baseSphere"),   createSphereMesh(*m_meshAllocator, SSphereCreatingData{}));
  m_allocatedMeshes.emplace(FString("baseGeosphere"),createGeosphereMesh(*m_meshAllocator, SGeosphereCreatingData{}));
  m_allocatedMeshes.emplace(FString("baseCylinder"), createCylinderMesh(*m_meshAllocator, SCylinderCreatingData{}));
  m_allocatedMeshes.emplace(FString("baseGrid"),     createGridMesh(*m_meshAllocator, SGridCreatingData{}));
}