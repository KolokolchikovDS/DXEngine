export module Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;

namespace asset
{
  export core::MeshletGeometry buildMeshlets(core::RawMeshData&);
  export FVector<core::MeshletGeometry> buildMeshlets(FVector<core::RawMeshData>&);
}