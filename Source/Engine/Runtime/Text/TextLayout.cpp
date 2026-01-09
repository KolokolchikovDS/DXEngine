module Engine.Runtime.Text.Layout;

import Engine.Foundation.Math;

import Engine.Runtime.Assets.Font.Manager;
import Engine.Foundation.Logger;

import <optional>;

namespace
{
  float kerningOffset(const FHashFlatMap<uint64, float>& kerningTable, uint32 leftGlyph, uint32 rightGlyph)
  {
    if (!kerningTable.empty())
    {
      uint64 key = (uint64(leftGlyph) << 32) | uint64(rightGlyph);
      auto it    = kerningTable.find(key);
      return (it == kerningTable.end()) ? 0.0f : it->second;
    }
    return 0.0f;
  }
}

core::SBakedText text::bakeText(const FVector<FU32String>& lines, const core::SFontData& font, core::STextLayoutOptions opt)
{
  core::SBakedText result;
  result.leftUpCorner = opt.startPosition;
  float right = opt.startPosition.x();
  
  const auto& glyphsData = font.glyphsRenderData;

  float spaceOffset = opt.spaceOffset * opt.fontSize;
  float rowsOffset  = (font.metaData.ascender + font.metaData.descender) * opt.fontSize;

  Vec2 currentPos = opt.startPosition;
  std::optional<core::Unicode> prevGlyphInRow;

  for (const FU32String& line : lines)
  {
    for (const auto c : line)
    {
      if (const auto glyphIt = glyphsData.find(static_cast<core::Unicode>(c)); glyphIt != glyphsData.end())
      {
        const auto& [unicode, glyphData] = *glyphIt;
        core::SCharacterRenderInfo glyphResult;
        glyphResult.scale      = opt.fontSize;
        glyphResult.glyphIndex = glyphData.index;

        if (prevGlyphInRow.has_value())
        {
          float offset = kerningOffset(font.kerningTable, *prevGlyphInRow, unicode);
          if (offset > 0.05f)
          {
            currentPos.x() += -offset * opt.fontSize;
            glyphResult.pos = currentPos;
          }
          else
          {
            currentPos.x() += (glyphsData.at(*prevGlyphInRow).layout.advanceWidth + glyphData.layout.leftSideBearing) * opt.fontSize;
            glyphResult.pos = currentPos;
          }

          prevGlyphInRow = unicode;
        }
        else
        {
          glyphResult.pos = currentPos;
          prevGlyphInRow  = unicode;
        }

        result.glyphs.push_back(std::move(glyphResult));
      }
      else if (c == ' ')
      {
        if (prevGlyphInRow.has_value())
        {
          currentPos.x() += glyphsData.at(*prevGlyphInRow).layout.advanceWidth * opt.fontSize + spaceOffset;
        }
        else
          currentPos.x() += spaceOffset;
      }
    }
    right = currentPos.x() > right ? currentPos.x() : right;
    
    currentPos.x() = opt.startPosition.x();
    currentPos.y() += rowsOffset;
    prevGlyphInRow = std::nullopt;
  }

  result.rightBottomCorner ={right, currentPos.y()};
  return result;
}