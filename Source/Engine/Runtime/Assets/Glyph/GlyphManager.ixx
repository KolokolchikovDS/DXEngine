export module Engine.Runtime.Assets.Glyph.Manager;

import Engine.Runtime.Assets.Tools.TTFParser;

import Engine.Foundation.FileSystem;

namespace asset
{
  class CGlyphManager
  {
  public:
    CGlyphManager()
    {
      
    }

  private:
    ttf::FontData m_fontData;
  };
}