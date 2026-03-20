module;
#include <meshoptimizer.h>
export module Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.MeshletTypes;

namespace asset
{
  export core::MeshletGeometry buildMeshlets(core::MeshRawData& mesh);
}