module Engine.Runtime.Assets.MeshManager;

asset::CMeshManager::CMeshManager(gfx::CResourceManager& gfxManager)
  : m_primitiveMeshFactory{gfxManager.allocatedMeshManager()}
{
  createBuiltInPrimitives();
}

std::optional<asset::CMeshHandle> asset::CMeshManager::createMesh(SMeshRawData , FString )
{
  // TODO: Implement - need 3d model mesh factory
  return std::nullopt;
}

std::optional<asset::CMeshHandle> asset::CMeshManager::createPrimitiveBoxMesh(const SBoxCreatingData& data, const FString& name)
{
  if (auto pBox = m_primitiveMeshFactory.createBox(data, name))
    return emplaceNewPrimitive(std::move((pBox)));
  return std::nullopt;
}

std::optional<asset::CMeshHandle> asset::CMeshManager::createPrimitiveSphereMesh(const SSphereCreatingData& data, const FString& name)
{
  if (auto pSphere = m_primitiveMeshFactory.createSphere(data, name))
    return emplaceNewPrimitive(std::move((pSphere)));
  return std::nullopt;
}

std::optional<asset::CMeshHandle> asset::CMeshManager::createPrimitiveGeosphereMesh(const SGeosphereCreatingData& data, const FString& name)
{
  if (auto pGeoSphere = m_primitiveMeshFactory.createGeosphere(data, name))
    return emplaceNewPrimitive(std::move((pGeoSphere)));
  return std::nullopt;
}

std::optional<asset::CMeshHandle> asset::CMeshManager::createPrimitiveCylinderMesh(const SCylinderCreatingData& data, const FString& name)
{
  if (auto pCylinder = m_primitiveMeshFactory.createCylinder(data, name))
    return emplaceNewPrimitive(std::move((pCylinder)));
  return std::nullopt;
}

std::optional<asset::CMeshHandle> asset::CMeshManager::createPrimitiveGridMesh(const SGridCreatingData& data, const FString& name)
{
  if (auto pGrid = m_primitiveMeshFactory.createGrid(data, name))
    return emplaceNewPrimitive(std::move((pGrid)));
  return std::nullopt;
}

bool asset::CMeshManager::contains(EntityId id) const
{
  return m_meshes.contains(id);
}

const asset::CMesh* asset::CMeshManager::mesh(EntityId id) const
{
  if (!contains(id))
    return nullptr;
  return m_meshes.at(id).get();
}

const asset::CMesh* asset::CMeshManager::builtInPrimitiveMesh(EPrimitiveType type) const
{
  if (const auto pMesh = findBuiltInPrimitiveMesh(type))
    return pMesh;
  return nullptr;
}

std::optional<asset::CMeshHandle> asset::CMeshManager::builtInPrimitiveMeshHandle(EPrimitiveType type) const
{
  if (const auto pMesh = findBuiltInPrimitiveMesh(type))
    return CMeshHandle{pMesh->id(), *this};
  return std::nullopt;
}

std::optional<asset::CMeshHandle> asset::CMeshManager::meshHandle(EntityId id) const
{
  if (const auto pMesh = mesh(id))
    return CMeshHandle{pMesh->id(), *this};
  return std::nullopt;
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

const asset::CMesh* asset::CMeshManager::findBuiltInPrimitiveMesh(EPrimitiveType type) const
{
  if (const auto it = m_builtInPrimitiveIds.find(type); it != m_builtInPrimitiveIds.end())
    if (const auto it2 = m_meshes.find(it->second); it2 != m_meshes.end())
      return it2->second.get();
  return nullptr;
}

void asset::CMeshManager::emplaceBuiltInPrimitive(FUniquePtr<CMesh> pMesh, EPrimitiveType type)
{
  const auto id = pMesh->id();
  m_builtInPrimitiveIds.emplace(type, id);
  m_meshes.emplace(id, std::move(pMesh));
}

std::optional<asset::CMeshHandle> asset::CMeshManager::emplaceNewPrimitive(FUniquePtr<CMesh> pMesh)
{
  const auto id = pMesh->id();
  m_meshes.emplace(id, std::move(pMesh));
  return asset::CMeshHandle{id, *this};
}

asset::CMeshHandle::CMeshHandle(EntityId id, const CMeshManager& meshManager)
  : m_id{id},
    m_meshManager{meshManager}
{
}

EntityId asset::CMeshHandle::id() const
{
  return m_id;
}

bool asset::CMeshHandle::exist() const
{
  return m_meshManager.contains(m_id);
}

const core::CEntity* asset::CMeshHandle::resource() const
{
  return m_meshManager.mesh(m_id);
}

core::EResourceType asset::CMeshHandle::type() const
{
  return core::EResourceType::AssetMesh;
}

void asset::CMeshHandle::clear()
{
  // TODO: Implement
}