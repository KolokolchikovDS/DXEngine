module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.PrimitiveMeshFactory;
import :GeoGenerator;
import Engine.Graphics.RHI.DX12.DeviceManager;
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


  export FUniquePtr<CMesh> createBoxMesh(dx12::CD3D12DeviceManager& deviceManager, SBoxCreatingData);
  export FUniquePtr<CMesh> createSphereMesh(dx12::CD3D12DeviceManager& deviceManager, SSphereCreatingData);
  export FUniquePtr<CMesh> createGeosphereMesh(dx12::CD3D12DeviceManager& deviceManager, SGeosphereCreatingData);
  export FUniquePtr<CMesh> createCylinderMesh(dx12::CD3D12DeviceManager& deviceManager, SCylinderCreatingData);
  export FUniquePtr<CMesh> createGridMesh(dx12::CD3D12DeviceManager& deviceManager, SGridCreatingData);
}


FUniquePtr<gfx::CMesh> gfx::createBoxMesh(dx12::CD3D12DeviceManager& deviceManager, SBoxCreatingData data)
{
  auto mesh = createBoxGeometry(data.width, data.height, data.depth, data.numSubdivisions);
}

FUniquePtr<gfx::CMesh> gfx::createSphereMesh(dx12::CD3D12DeviceManager& deviceManager, SSphereCreatingData data)
{
  auto mesh = createSphereGeometry(data.radius, data.sliceCount, data.stackCount);
}

FUniquePtr<gfx::CMesh> gfx::createGeosphereMesh(dx12::CD3D12DeviceManager& deviceManager, SGeosphereCreatingData data)
{
  auto mesh = createGeosphereGeometry(data.radius, data.numSubdivisions);
}

FUniquePtr<gfx::CMesh> gfx::createCylinderMesh(dx12::CD3D12DeviceManager& deviceManager, SCylinderCreatingData data)
{
  auto mesh = createCylinderGeometry(data.bottomRadius, data.topRadius, data.height, data.sliceCount, data.stackCount);
}

FUniquePtr<gfx::CMesh> gfx::createGridMesh(dx12::CD3D12DeviceManager& deviceManager, SGridCreatingData data)
{
  auto mesh = createGridGeometry(data.width, data.depth, data.widthPrimitivesCount, data.depthPrimitivesCount);
}
