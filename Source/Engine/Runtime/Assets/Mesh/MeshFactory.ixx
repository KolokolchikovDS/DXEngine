export module Engine.Runtime.Assets.MeshManager:MeshFactory;
import :PrimitiveCreationData;
import :PrimitiveGenerator;
import :Mesh;

import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Graphics.Resources.Buffers.GpuMesh;
import Engine.Graphics.MeshletBuffer;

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

  export class CMeshFactory
  {
  public:
    explicit CMeshFactory(gfx::CGpuMeshBuffer& resourceManager, gfx::CMeshletBuffer& meshletBuffer)
      : m_gpuMeshBuffer(resourceManager),
        m_meshletBuffer{meshletBuffer}
    {
    }

    FUniquePtr<CMeshAsset> createBox(const SBoxCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createSphere(const SSphereCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createGeosphere(const SGeosphereCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createCylinder(const SCylinderCreatingData&, const FString&) const;
    FUniquePtr<CMeshAsset> createGrid(const SGridCreatingData&, const FString&) const;

    FUniquePtr<CMeshAsset> createMesh(std::string_view name);

  private:
    FUniquePtr<CMeshAsset> createMesh(const core::SMeshRawData&, const FString&) const;
    FUniquePtr<CMeshAsset> createMesh(const core::MeshRawData&, const FString&) const;


    gfx::CGpuMeshBuffer& m_gpuMeshBuffer;
    gfx::CMeshletBuffer& m_meshletBuffer;
  };
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createBox(const SBoxCreatingData& data, const FString& name) const
{
  const auto meshRawData = createBoxGeometry(data.width, data.height, data.depth, data.numSubdivisions);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createSphere(const SSphereCreatingData& data, const FString& name) const
{
  const auto meshRawData = createSphereGeometry(data.radius, data.sliceCount, data.stackCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createGeosphere(const SGeosphereCreatingData& data, const FString& name) const
{
  const auto meshRawData = createGeosphereGeometry(data.radius, data.numSubdivisions);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createCylinder(const SCylinderCreatingData& data, const FString& name) const
{
  const auto meshRawData = createCylinderGeometry(data.bottomRadius, data.topRadius, data.height, data.sliceCount, data.stackCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createGrid(const SGridCreatingData& data, const FString& name) const
{
  const auto meshRawData = createGridGeometry(data.width, data.depth, data.widthPrimitivesCount, data.depthPrimitivesCount);
  return createMesh(meshRawData, name);
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createMesh(std::string_view name)
{
  auto standartMeshData = loadMeshFromGltfFile(name);

  auto meshletGeo = buildMeshlets(standartMeshData.front());
  auto meshletRI  = m_bufferManager.meshletBuffer().allocateMesh(std::move(meshletGeo));
  mesh->setMeshletRenderItem(meshletRI);
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createMesh(const core::SMeshRawData& meshRawData, const FString& name) const
{
  auto mesh      = m_gpuMeshBuffer.allocateMesh(meshRawData);
  auto assetMesh = makeUniquePtr<CMeshAsset>(name, core::CAssetId{}, mesh);
  assert(assetMesh);
  return assetMesh;
}

FUniquePtr<asset::CMeshAsset> asset::CMeshFactory::createMesh(const core::MeshRawData& meshRawData, const FString& name) const
{
  auto mesh      = m_gpuMeshBuffer.allocateMesh(meshRawData);
  auto assetMesh = makeUniquePtr<CMeshAsset>(name, core::CAssetId{}, mesh);
  assert(assetMesh);
  return assetMesh;
}