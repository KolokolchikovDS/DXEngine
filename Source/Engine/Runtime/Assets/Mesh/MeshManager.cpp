module Engine.Runtime.Assets.MeshManager;

asset::CMeshManager::CMeshManager(gfx::CResourceManager& gfxManager)
  : m_primitiveFactory{gfxManager.allocatedMeshManager()}
{
  createBuiltInPrimitives();
}

void asset::CMeshManager::createBuiltInPrimitives()
{
  if (const auto pBox = m_primitiveFactory.createBox(SBoxCreatingData{}, "baseBox"))
  {
    const auto id = pBox->id();
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Box, id);
    m_meshes.emplace(id, std::move(pBox));
  }

  if (const auto pSphere = m_primitiveFactory.createSphere(SSphereCreatingData{}, "baseSphere"))
  {
    const auto id = pSphere->id();
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Sphere, id);
    m_meshes.emplace(id, std::move(pSphere));
  }

  if (const auto pGeoSphere = m_primitiveFactory.createGeosphere(SGeosphereCreatingData{}, "baseGeosphere"))
  {
    const auto id = pGeoSphere->id();
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Geosphere, id);
    m_meshes.emplace(id, std::move(pGeoSphere));
  }

  if (const auto pCylinder = m_primitiveFactory.createCylinder(SCylinderCreatingData{}, "baseCylinder"))
  {
    const auto id = pCylinder->id();
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Cylinder, id);
    m_meshes.emplace(id, std::move(pCylinder));
  }

  if (const auto pGrid = m_primitiveFactory.createGrid(SGridCreatingData{}, "baseGrid"))
  {
    const auto id = pGrid->id();
    m_builtInPrimitiveIds.emplace(EPrimitiveType::Grid, id);
    m_meshes.emplace(id, std::move(pGrid));
  }
}