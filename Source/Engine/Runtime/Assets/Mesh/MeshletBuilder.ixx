module;
#include <meshoptimizer.h>
export module Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.MeshTypes;

namespace asset
{
  export core::MeshletGeometry buildMeshlets(core::StandardMeshData& mesh);
}