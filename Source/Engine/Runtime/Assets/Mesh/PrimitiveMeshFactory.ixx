export module Engine.Runtime.Assets.MeshManager:PrimitiveMeshFactory;
import :PrimitiveCreationData;
import :PrimitiveGenerator;
import :Mesh;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;
import Engine.Foundation.EntityIdGenerator;
import Engine.Foundation.Logger;
import <optional>;


namespace asset
{
  export enum class EPrimitiveType : int32
  {
    Box,
    Sphere,
    Geosphere,
    Cylinder,
    Grid,
  };

  export class CPrimitiveMeshFactory
  {
  public:
    explicit CPrimitiveMeshFactory(gfx::CAllocatedMeshManager& resourceManager);

    FUniquePtr<CMesh> createBox(const SBoxCreatingData&, const FString&) const;
    FUniquePtr<CMesh> createSphere(const SSphereCreatingData&, const FString&) const;
    FUniquePtr<CMesh> createGeosphere(const SGeosphereCreatingData&, const FString&) const;
    FUniquePtr<CMesh> createCylinder(const SCylinderCreatingData&, const FString&) const;
    FUniquePtr<CMesh> createGrid(const SGridCreatingData&, const FString&) const;

  private:
    FUniquePtr<CMesh> createMesh(const SMeshRawData&, const FString&) const;

    gfx::CAllocatedMeshManager& m_allocatedMeshManager;
  };
}


asset::CPrimitiveMeshFactory::CPrimitiveMeshFactory(gfx::CAllocatedMeshManager& resourceManager)
  : m_allocatedMeshManager(resourceManager)
{
}

FUniquePtr<asset::CMesh> asset::CPrimitiveMeshFactory::createBox(const SBoxCreatingData& data, const FString& name) const
{
  const auto meshRawData = createBoxGeometry(data.width, data.height, data.depth, data.numSubdivisions);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMesh> asset::CPrimitiveMeshFactory::createSphere(const SSphereCreatingData& data, const FString& name) const
{
  const auto meshRawData = createSphereGeometry(data.radius, data.sliceCount, data.stackCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMesh> asset::CPrimitiveMeshFactory::createGeosphere(const SGeosphereCreatingData& data, const FString& name) const
{
  const auto meshRawData = createGeosphereGeometry(data.radius, data.numSubdivisions);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMesh> asset::CPrimitiveMeshFactory::createCylinder(const SCylinderCreatingData& data, const FString& name) const
{
  const auto meshRawData = createCylinderGeometry(data.bottomRadius, data.topRadius, data.height, data.sliceCount, data.stackCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMesh> asset::CPrimitiveMeshFactory::createGrid(const SGridCreatingData& data, const FString& name) const
{
  const auto meshRawData = createGridGeometry(data.width, data.depth, data.widthPrimitivesCount, data.depthPrimitivesCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMesh> asset::CPrimitiveMeshFactory::createMesh(const SMeshRawData& meshRawData, const FString& name) const
{
  const auto id = generateEntityId();

  auto oGfxHandle = m_allocatedMeshManager.registerMesh(meshRawData, id);
  if (!oGfxHandle.has_value())
  {
    logError("CPrimitiveMeshFactory::createBox - Can't allocate mesh");
    return nullptr;
  }

  auto mesh = makeUniquePtr<CMesh>(name, id, oGfxHandle.value());
  return mesh;
}