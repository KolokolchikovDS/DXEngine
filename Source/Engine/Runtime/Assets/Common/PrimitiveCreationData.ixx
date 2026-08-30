export module Engine.Runtime.Assets.PrimitiveCreationData;
import Engine.Foundation.CoreTypes;

namespace asset
{
  export struct BoxCreatingData
  {
    float width           = 1.0f;
    float height          = 1.0f;
    float depth           = 1.0f;
    int32 numSubdivisions = 0;
  };

  export struct SphereCreatingData
  {
    float radius     = 1.0f;
    int32 sliceCount = 10;
    int32 stackCount = 10;
  };

  export struct GeosphereCreatingData
  {
    float radius          = 1.0f;
    int32 numSubdivisions = 2;
  };

  export struct CylinderCreatingData
  {
    float bottomRadius = 1.0f;
    float topRadius    = 1.0f;
    float height       = 1.0f;
    int32 sliceCount   = 20;
    int32 stackCount   = 20;
  };

  export struct GridCreatingData
  {
    float width                = 10.0f;
    float depth                = 10.0f;
    int32 widthPrimitivesCount = 2;
    int32 depthPrimitivesCount = 2;
  };
}