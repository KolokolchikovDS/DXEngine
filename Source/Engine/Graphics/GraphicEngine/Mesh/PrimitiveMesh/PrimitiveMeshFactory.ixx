
export module Engine.Graphics.GraphicsEngine.PrimitiveMeshFactory;
import :GeoGenerator;
import Engine.Graphics.GraphicsEngine.Mesh;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export struct SBoxCreatingData
  {
    float width           = 1.0f;
    float height          = 1.0f;
    float depth           = 1.0f;
    int32 numSubdivisions = 2;
  };

  export struct SSphereCreatingData
  {
    float radius     = 1.0f;
    int32 sliceCount = 20;
    int32 stackCount = 20;
  };

  export struct SGeosphereCreatingData
  {
    float radius          = 1.0f;
    int32 numSubdivisions = 6;
  };

  export struct SCylinderCreatingData
  {
    float bottomRadius = 1.0f;
    float topRadius    = 1.0f;
    float height       = 1.0f;
    int32 sliceCount   = 20;
    int32 stackCount   = 20;
  };

  export struct SGridCreatingData
  {
    float width                = 10.0f;
    float depth                = 10.0f;
    int32 widthPrimitivesCount = 2;
    int32 depthPrimitivesCount = 2;
  };


  export FUniquePtr<CMesh> createBoxMesh(const SBoxCreatingData&);
  export FUniquePtr<CMesh> createSphereMesh(const SSphereCreatingData&);
  export FUniquePtr<CMesh> createGeosphereMesh(const SGeosphereCreatingData&);
  export FUniquePtr<CMesh> createCylinderMesh(const SCylinderCreatingData&);
  export FUniquePtr<CMesh> createGridMesh(const SGridCreatingData&);
}


FUniquePtr<gfx::CMesh> gfx::createBoxMesh(const SBoxCreatingData& data)
{
  auto mesh = createBoxGeometry(data.width, data.height, data.depth, data.numSubdivisions);
}

FUniquePtr<gfx::CMesh> gfx::createSphereMesh(const SSphereCreatingData& data)
{
  auto mesh = createSphereGeometry(data.radius, data.sliceCount, data.stackCount);
}

FUniquePtr<gfx::CMesh> gfx::createGeosphereMesh(const SGeosphereCreatingData& data)
{
  auto mesh = createGeosphereGeometry(data.radius, data.numSubdivisions);
}

FUniquePtr<gfx::CMesh> gfx::createCylinderMesh(const SCylinderCreatingData& data)
{
  auto mesh = createCylinderGeometry(data.bottomRadius, data.topRadius, data.height, data.sliceCount, data.stackCount);
}

FUniquePtr<gfx::CMesh> gfx::createGridMesh(const SGridCreatingData& data)
{
  auto mesh = createGridGeometry(data.width, data.depth, data.widthPrimitivesCount, data.depthPrimitivesCount);
}
