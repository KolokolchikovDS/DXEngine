export module Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.MeshTypes;
import Engine.Foundation.CoreTypes;


import <vector>;
import <filesystem>;
import <string>;

namespace asset
{
  export std::vector<core::StandardMeshData> loadMeshFromGltfFile(std::string_view name);
}