module Engine.Runtime.Assets.PrimitiveMeshManager;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.Logger;
import <optional>;


asset::CPrimitiveMeshManager::CPrimitiveMeshManager(gfx::CAllocatedMeshManager& resourceManager)
  : m_meshManager(resourceManager)
{
  createBuiltInPrimitives();
}

std::optional<gfx::CAllocatedMeshHandle> asset::CPrimitiveMeshManager::createBox(const SBoxCreatingData& data)
{
  const auto mesh = createBoxGeometry(data.width, data.height, data.depth, data.numSubdivisions);
  return emplaceHandle(m_meshManager.registerMesh(mesh));
}

std::optional<gfx::CAllocatedMeshHandle> asset::CPrimitiveMeshManager::createSphere(const SSphereCreatingData& data)
{
  const auto mesh = createSphereGeometry(data.radius, data.sliceCount, data.stackCount);
  return emplaceHandle(m_meshManager.registerMesh(mesh));
}

std::optional<gfx::CAllocatedMeshHandle> asset::CPrimitiveMeshManager::createGeosphere(const SGeosphereCreatingData& data)
{
  const auto mesh = createGeosphereGeometry(data.radius, data.numSubdivisions);
  return emplaceHandle(m_meshManager.registerMesh(mesh));
}

std::optional<gfx::CAllocatedMeshHandle> asset::CPrimitiveMeshManager::createCylinder(const SCylinderCreatingData& data)
{
  const auto mesh = createCylinderGeometry(data.bottomRadius, data.topRadius, data.height, data.sliceCount, data.stackCount);
  return emplaceHandle(m_meshManager.registerMesh(mesh));
}

std::optional<gfx::CAllocatedMeshHandle> asset::CPrimitiveMeshManager::createGrid(const SGridCreatingData& data)
{
  const auto mesh = createGridGeometry(data.width, data.depth, data.widthPrimitivesCount, data.depthPrimitivesCount);
  return emplaceHandle(m_meshManager.registerMesh(mesh));
}

std::optional<gfx::CAllocatedMeshHandle> asset::CPrimitiveMeshManager::builtInPrimitive(EPrimitiveType type)
{
  if (auto it = m_builtInPrimitiveIds.find(type); it != m_builtInPrimitiveIds.end())
    if (auto it2 = m_meshHandles.find(it->second); it2 != m_meshHandles.end())
      return it2->second;
  return std::nullopt;
}

std::optional<gfx::CAllocatedMeshHandle> asset::CPrimitiveMeshManager::primitive(EntityId id)
{
  if (auto it = m_meshHandles.find(id); it != m_meshHandles.end())
    return it->second;
  return std::nullopt;
}

void asset::CPrimitiveMeshManager::createBuiltInPrimitives()
{
  if (const auto oBox = createBox(SBoxCreatingData{}); oBox.has_value())
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Box, oBox.value().id());

  if (const auto oSphere = createSphere(SSphereCreatingData{}); oSphere.has_value())
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Sphere, oSphere.value().id());

  if (const auto oGeoSphere = createGeosphere(SGeosphereCreatingData{}); oGeoSphere.has_value())
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Geosphere, oGeoSphere.value().id());

  if (const auto oCylinder = createCylinder(SCylinderCreatingData{}); oCylinder.has_value())
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Cylinder, oCylinder.value().id());

  if (const auto oGrid = createGrid(SGridCreatingData{}); oGrid.has_value())
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Grid, oGrid.value().id());
}

std::optional<gfx::CAllocatedMeshHandle> asset::CPrimitiveMeshManager::emplaceHandle(std::optional<gfx::CAllocatedMeshHandle> oHandle)
{
  if (!oHandle.has_value())
  {
    logError("asset::CPrimitiveMeshManager - Allocate primitive mesh failed");
    return std::nullopt;
  }
  if (m_meshHandles.contains(oHandle.value().id()))
  {
    logError("asset::CPrimitiveMeshManager - m_meshHandles already contains handle with id ", oHandle.value().id());
    return std::nullopt;
  }
  m_meshHandles.emplace(oHandle.value().id(), oHandle.value());
  return oHandle;
}