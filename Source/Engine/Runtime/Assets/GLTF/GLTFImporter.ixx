
export module Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;


import <vector>;
import <filesystem>;
import <string>;

namespace asset
{
  export struct SGltfImportOptions
  {
    bool optimizeVertexCache = true;
    bool optimizeOverdraw    = true;
    bool optimizeVertexFetch = true;
    bool generateTangents    = false;
  };

  export std::vector<core::MeshRawData> loadMeshFromGltfFile(std::string_view name);
  
}