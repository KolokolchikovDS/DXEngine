module;
#include <optional>
#include <Shared/EngineSettings.h>
module Engine.Runtime.Text.Layout;

import Engine.Foundation.Math;

import Engine.Runtime.Assets.Font.Manager;
import Engine.Foundation.Logger;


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

core::BakedTextLine text::bakeLine(const FU32String& line, const core::FontData& font, TextLayoutOptions opt)
{
  core::BakedTextLine result;
  result.glyphs.reserve(line.size());

  const auto& glyphsData = font.glyphsRenderData;

  float spaceOffset = opt.spaceOffset * opt.fontSize;

  Vec2 currentPos = opt.startPosition;
  std::optional<core::Unicode> prevGlyphInRow;

  for (const auto character : line)
  {
    if (const auto glyphIt = glyphsData.find(static_cast<core::Unicode>(character)); glyphIt != glyphsData.end())
    {
      const auto& [unicode, glyphData] = *glyphIt;
      core::CharacterRenderPayload glyphResult;
      glyphResult.scale         = opt.fontSize;
      glyphResult.glyphIndex    = glyphData.index;
      glyphResult.glyphletCount = glyphData.glyphletCount;

      if (prevGlyphInRow.has_value())
      {
        float offset = kerningOffset(font.kerningTable, *prevGlyphInRow, unicode);
        if (offset > TEXT_KERNING_THRESHOLD)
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
    else if (character == ' ')
    {
      if (prevGlyphInRow.has_value())
        currentPos.x() += glyphsData.at(*prevGlyphInRow).layout.advanceWidth * opt.fontSize + spaceOffset;
      else
        currentPos.x() += spaceOffset;
    }
  }
  result.width = currentPos.x() - opt.startPosition.x();
  return result;
}