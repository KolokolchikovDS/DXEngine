module;
#include "CDT.h"
export module Engine.Runtime.Assets.Glyph.Manager;

import Engine.Runtime.Assets.Tools.TTFParser;

import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;


namespace asset
{
  export class CGlyphManager
  {
  public:
    CGlyphManager()
    {
      const auto fontsPath = efs::getDirectoryWithExecutable() / "Resources" / "Fonts";
      const auto path = fontsPath / "Roboto-Light.ttf";

      const auto res = ttf::parse_file(path.string().c_str(), &m_fontData);
      logWarning("Result parsing ttd file ", res);

      CDT::Triangulation<float> cdt;
      
    }

  private:
    ttf::FontData m_fontData;
  };
}