export module Engine.Graphics.GraphicsEngine.PrimitiveMeshFactory:CreationData;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export struct SBaseCreationData
  {
    virtual ~SBaseCreationData() = default;
  };
  
  export struct SBoxCreatingData : SBaseCreationData
  {
    float width           = 1.0f;
    float height          = 1.0f;
    float depth           = 1.0f;
    int32 numSubdivisions = 2;
  };

  export struct SSphereCreatingData : SBaseCreationData
  {
    float radius     = 1.0f;
    int32 sliceCount = 20;
    int32 stackCount = 20;
  };

  export struct SGeosphereCreatingData : SBaseCreationData
  {
    float radius          = 1.0f;
    int32 numSubdivisions = 6;
  };

  export struct SCylinderCreatingData : SBaseCreationData
  {
    float bottomRadius = 1.0f;
    float topRadius    = 1.0f;
    float height       = 1.0f;
    int32 sliceCount   = 20;
    int32 stackCount   = 20;
  };

  export struct SGridCreatingData : SBaseCreationData
  {
    float width                = 10.0f;
    float depth                = 10.0f;
    int32 widthPrimitivesCount = 2;
    int32 depthPrimitivesCount = 2;
  };
}