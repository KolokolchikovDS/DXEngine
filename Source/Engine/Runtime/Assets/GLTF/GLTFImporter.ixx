export module Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;

import <vector>;
import <filesystem>;
import <string>;

namespace asset
{
  export FVector<core::RawMeshData> loadMeshFromGltfFile(std::string_view name);
}