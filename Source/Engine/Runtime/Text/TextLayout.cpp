module Engine.Runtime.Text.Layout;

import <cmath>;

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

core::SBakedText text::bakeText(const FVector<FU32String>& lines, const core::SFontData& fontData, core::STextLayoutOptions options)
{
  core::SBakedText result;

  return result;
}