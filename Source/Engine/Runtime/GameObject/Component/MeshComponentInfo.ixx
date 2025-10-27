export module Engine.Runtime.GameObject.MeshComponent:Info;
import Engine.Foundation.CoreTypes;

namespace gameObj
{
  export enum class EAlphaMode : uint8
  {
    Opaque,
    AlphaTested,
    Transparent
  };

  export struct SMeshInfo
  {
    uint32 meshId        = 0;
    uint32 materialId    = 0;
    bool isVisible       = true;
    EAlphaMode alphaMode = EAlphaMode::Opaque;
  };

}