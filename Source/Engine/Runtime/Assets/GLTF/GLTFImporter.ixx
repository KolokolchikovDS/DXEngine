
export module Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;


import <vector>;
import <filesystem>;
import <variant>;

namespace asset
{
  export struct SGltfImportOptions
  {
    bool optimizeVertexCache = true;
    bool optimizeOverdraw    = true;
    bool optimizeVertexFetch = true;
    bool generateTangents    = false;
  };

  export std::vector<core::SMeshRawData> loadMeshFromGltfFile(const FString& name);
  
}