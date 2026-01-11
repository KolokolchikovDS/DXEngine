module;
#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>
#include <meshoptimizer.h>

export module Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

import <vector>;
import <filesystem>;
import <variant>;

namespace assets
{
  export struct SGltfImportOptions
  {
    bool optimizeVertexCache = true;
    bool optimizeOverdraw    = true;
    bool optimizeVertexFetch = true;
    bool generateTangents    = false; 
  };

  export class CGltfImporter
  {
  public:
    CGltfImporter() = default;
    
   std::vector<core::SMeshRawData> loadFromFile(const std::filesystem::path& path, SGltfImportOptions options = {})
    {
      constexpr auto extensions = fastgltf::Extensions::None; 
      fastgltf::Parser parser(extensions);
      
      auto data = fastgltf::GltfDataBuffer::FromPath(path);
      if (data.error() != fastgltf::Error::None)
      {
        logError("Failed to load Gltf file");
        return {};
      }
     
      auto asset = parser.loadGltf(data.get(), path.parent_path(), fastgltf::Options::LoadExternalBuffers);
      if (asset.error() != fastgltf::Error::None)
      {
        logError(fastgltf::getErrorMessage(asset.error()));
        return {};
      }

      return std::vector<core::SMeshRawData>{};
    }
    
  };
}