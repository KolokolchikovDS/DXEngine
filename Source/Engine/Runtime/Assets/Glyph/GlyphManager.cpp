module;
#include "CDT.h"
module Engine.Runtime.Assets.Glyph.Manager;
import Engine.Foundation.TextTypes;
import Engine.Foundation.FileSystem;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

namespace 
{
  using Glyph = asset::ttf::Glyph;

  core::SGlyphMeshData buildGlyphMesh(const Glyph& glyph)
  {
    core::SGlyphMeshData res;

    std::vector<CDT::V2d<float>> cdtPoints;
    std::vector<CDT::Edge> cdtEdges;


    for (const auto& path : glyph.path_list)
    {
      
    }

    return res;
  }
  
}





asset::CGlyphManager::CGlyphManager()
{
  const auto fontsPath = efs::getDirectoryWithExecutable() / "Resources" / "Fonts";
  const auto path = fontsPath / "Roboto-Light.ttf";

  ttf::FontData fontData;
      
  const auto parseResult = ttf::parse_file(path.string().c_str(), &fontData);
  logInfo("Result parsing ttf file ", parseResult);

  FHashFlatMap<uint32, core::SGlyphMeshData> glyphMeshes;

  for (const auto& [key, glyph] : fontData.glyphs)
  {
    glyphMeshes.emplace(glyph.character, buildGlyphMesh(glyph));
  }
      

      

  CDT::Triangulation<float> cdt;
      
}