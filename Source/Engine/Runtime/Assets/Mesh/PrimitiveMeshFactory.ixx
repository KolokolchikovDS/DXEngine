export module Engine.Runtime.Assets.MeshManager:PrimitiveMeshFactory;
import :PrimitiveCreationData;
import :PrimitiveGenerator;
import :Mesh;
import Engine.Graphics.GeometryManager;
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
    explicit CPrimitiveMeshFactory(gfx::CGeometryManager& resourceManager);

    FUniquePtr<CMeshAsset> createBox(const SBoxCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createSphere(const SSphereCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createGeosphere(const SGeosphereCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createCylinder(const SCylinderCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createGrid(const SGridCreatingData&, const FString&) const;

    FUniquePtr<CMeshAsset> createMesh(const core::SMeshRawData&, const FString&) const;

  private:
    gfx::CGeometryManager& m_allocatedMeshManager;
  };
}

asset::CPrimitiveMeshFactory::CPrimitiveMeshFactory(gfx::CGeometryManager& resourceManager)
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

FUniquePtr<asset::CMeshAsset> asset::CPrimitiveMeshFactory::createMesh(const core::SMeshRawData& meshRawData, const FString& name) const
{
  auto mesh = m_allocatedMeshManager.registerStaticMesh(meshRawData);
  auto assetMesh = makeUniquePtr<CMeshAsset>(name, core::CAssetId{}, mesh);
  assert(assetMesh);
  return assetMesh;
}