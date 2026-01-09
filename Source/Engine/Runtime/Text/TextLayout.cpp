module Engine.Runtime.Text.Layout;

import Engine.Foundation.Math;

import Engine.Runtime.Assets.Font.Manager;
import Engine.Foundation.Logger;


namespace
{
  int16 kerningOffset(const FHashFlatMap<uint64, int16>& kerningTable, uint32_t leftGlyph, uint32_t rightGlyph)
  {
    if (!kerningTable.empty())
    {
      auto it = kerningTable.find((uint64_t(leftGlyph) << 32) | uint64_t(rightGlyph));
      return (it == kerningTable.end()) ? 0 : it->second;
    }
    return 0;
  }
}

core::SBakedText text::bakeText(const FVector<FU32String>& lines, const core::SFontData& font, core::STextLayoutOptions opt)
{
  core::SBakedText result;

  const auto& glyphsData = font.glyphsRenderData;

  Vec2 currenPos = opt.startPosition;
 

  for (const FU32String& line : lines)
  {
      for (auto c : line)
      {
        if (auto glyphIt = glyphsData.find(static_cast<core::Unicode>(c)); glyphIt != glyphsData.end())
        {
          
        }
        else if (c == ' ')
        {
          
        }
        
      }

    
  }
  
  return result;
}