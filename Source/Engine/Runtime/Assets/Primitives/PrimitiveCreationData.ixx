export module Engine.Runtime.Assets.PrimitiveMeshManager:PrimitiveCreationData;
import Engine.Foundation.CoreTypes;

namespace asset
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
}