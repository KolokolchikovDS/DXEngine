export module Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;

namespace asset
{
  export core::MeshletGeometry buildMeshlets(core::RawMeshData&);
  export FVector<core::MeshletGeometry> buildMeshlets(FVector<core::RawMeshData>&);

  // LOD0 as a flat float32 triangle list for the acceleration structures. Called by buildMeshlets and by
  // the cached-asset reader: the data is a pure function of the meshlet arrays, so a container only has
  // to store those and the RT geometry is rebuilt here instead of being cached.
  export void buildRayTracingGeometry(core::MeshletGeometry& geometry);
}