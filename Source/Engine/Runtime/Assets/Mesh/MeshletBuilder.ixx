module;
#include <meshoptimizer.h>
export module Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace asset
{
  export core::SMeshletGeometry buildMeshlets(core::SMeshRawData& mesh);
}