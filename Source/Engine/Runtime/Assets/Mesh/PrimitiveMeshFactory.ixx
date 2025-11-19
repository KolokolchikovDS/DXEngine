export module Engine.Runtime.Assets.MeshManager:PrimitiveMeshFactory;
import :PrimitiveCreationData;
import :PrimitiveGenerator;
import :Mesh;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.Logger;
import <optional>;
import <cassert>;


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

    FUniquePtr<CMeshAsset> createBox(const SBoxCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createSphere(const SSphereCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createGeosphere(const SGeosphereCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createCylinder(const SCylinderCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createGrid(const SGridCreatingData&, const FString&) const;

    FUniquePtr<CMeshAsset> createMesh(const SMeshRawData&, const FString&) const;

  private:
    gfx::CAllocatedMeshManager& m_allocatedMeshManager;
  };
}

asset::CPrimitiveMeshFactory::CPrimitiveMeshFactory(gfx::CAllocatedMeshManager& resourceManager)
  : m_allocatedMeshManager(resourceManager)
{
}

FUniquePtr<asset::CMeshAsset> asset::CPrimitiveMeshFactory::createBox(const SBoxCreatingData& data, const FString& name) const
{
  const auto meshRawData = createBoxGeometry(data.width, data.height, data.depth, data.numSubdivisions);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CPrimitiveMeshFactory::createSphere(const SSphereCreatingData& data, const FString& name) const
{
  const auto meshRawData = createSphereGeometry(data.radius, data.sliceCount, data.stackCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CPrimitiveMeshFactory::createGeosphere(const SGeosphereCreatingData& data, const FString& name) const
{
  const auto meshRawData = createGeosphereGeometry(data.radius, data.numSubdivisions);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CPrimitiveMeshFactory::createCylinder(const SCylinderCreatingData& data, const FString& name) const
{
  const auto meshRawData = createCylinderGeometry(data.bottomRadius, data.topRadius, data.height, data.sliceCount, data.stackCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CPrimitiveMeshFactory::createGrid(const SGridCreatingData& data, const FString& name) const
{
  const auto meshRawData = createGridGeometry(data.width, data.depth, data.widthPrimitivesCount, data.depthPrimitivesCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CPrimitiveMeshFactory::createMesh(const SMeshRawData& meshRawData, const FString& name) const
{
  auto meshId = m_allocatedMeshManager.registerMesh(meshRawData);
  auto mesh = makeUniquePtr<CMeshAsset>(name, core::CAssetId{}, meshId);
  assert(mesh);
  return mesh;
}