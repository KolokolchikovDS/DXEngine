
export module Engine.Graphics.GraphicsEngine.PrimitiveMeshFactory;
import :GeoGenerator;
export import :CreationData;
import Engine.Graphics.GraphicsEngine.Mesh;
import Engine.Graphics.GraphicsEngine.MeshBufferAllocator;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export FUniquePtr<CMesh> createBoxMesh(CMeshBufferAllocator&, const SBoxCreatingData&);
  export FUniquePtr<CMesh> createSphereMesh(CMeshBufferAllocator&, const SSphereCreatingData&);
  export FUniquePtr<CMesh> createGeosphereMesh(CMeshBufferAllocator&, const SGeosphereCreatingData&);
  export FUniquePtr<CMesh> createCylinderMesh(CMeshBufferAllocator&, const SCylinderCreatingData&);
  export FUniquePtr<CMesh> createGridMesh(CMeshBufferAllocator&, const SGridCreatingData&);
}


FUniquePtr<gfx::CMesh> gfx::createBoxMesh(CMeshBufferAllocator& meshAllocator, const SBoxCreatingData& data)
{
  const auto& mesh = createBoxGeometry(data.width, data.height, data.depth, data.numSubdivisions);
  return meshAllocator.allocateMesh(mesh);
}

FUniquePtr<gfx::CMesh> gfx::createSphereMesh(CMeshBufferAllocator& meshAllocator, const SSphereCreatingData& data)
{
  const auto& mesh = createSphereGeometry(data.radius, data.sliceCount, data.stackCount);
  return meshAllocator.allocateMesh(mesh);
}

FUniquePtr<gfx::CMesh> gfx::createGeosphereMesh(CMeshBufferAllocator& meshAllocator, const SGeosphereCreatingData& data)
{
  const auto& mesh = createGeosphereGeometry(data.radius, data.numSubdivisions);
  return meshAllocator.allocateMesh(mesh);
}

FUniquePtr<gfx::CMesh> gfx::createCylinderMesh(CMeshBufferAllocator& meshAllocator, const SCylinderCreatingData& data)
{
  const auto& mesh= createCylinderGeometry(data.bottomRadius, data.topRadius, data.height, data.sliceCount, data.stackCount);
  return meshAllocator.allocateMesh(mesh);
}

FUniquePtr<gfx::CMesh> gfx::createGridMesh(CMeshBufferAllocator& meshAllocator, const SGridCreatingData& data)
{
  const auto& mesh = createGridGeometry(data.width, data.depth, data.widthPrimitivesCount, data.depthPrimitivesCount);
  return meshAllocator.allocateMesh(mesh);
}
