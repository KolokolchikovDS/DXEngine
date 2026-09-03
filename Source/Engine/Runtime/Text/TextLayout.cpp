module;
#include <optional>
#include <span>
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

core::BakedTextLine text::bakeLine(const FU32String& line, std::span<const core::FontData*> fonts, TextLayoutOptions opt)
{
  core::BakedTextLine result;
  result.glyphs.reserve(line.size());

  float spaceOffset = opt.spaceOffset * opt.fontSize;

  Vec2 currentPos = opt.startPosition;
  std::optional<std::pair<const core::FontData*, core::Unicode>> prevGlyphInRow;

  for (const auto character : line)
  {
    const core::FontData* font       = nullptr;
    const core::GlyphRenderData* glyphData = nullptr;
    for (const auto* candidateFont : fonts)
    {
      if (const auto glyphIt = candidateFont->glyphsRenderData.find(static_cast<core::Unicode>(character));
          glyphIt != candidateFont->glyphsRenderData.end())
      {
        font      = candidateFont;
        glyphData = &glyphIt->second;
        break;
      }
    }

    if (glyphData)
    {
      core::CharacterRenderPayload glyphResult;
      glyphResult.scale         = opt.fontSize;
      glyphResult.glyphIndex    = glyphData->index;
      glyphResult.glyphletCount = glyphData->glyphletCount;

      if (prevGlyphInRow.has_value())
      {
        const auto [prevFont, prevUnicode] = *prevGlyphInRow;

        float kerning = 0.0f;
        if (prevFont == font)
          kerning = kerningOffset(font->kerningTable, prevUnicode, static_cast<core::Unicode>(character));

        if (kerning > TEXT_KERNING_THRESHOLD)
        {
          currentPos.x() += -kerning * opt.fontSize;
          glyphResult.pos = currentPos;
        }
        else
        {
          const auto prevGlyphIt = prevFont->glyphsRenderData.find(prevUnicode);
          currentPos.x() += (prevGlyphIt->second.layout.advanceWidth + glyphData->layout.leftSideBearing) * opt.fontSize;
          glyphResult.pos = currentPos;
        }

        prevGlyphInRow = {font, static_cast<core::Unicode>(character)};
      }
      else
      {
        glyphResult.pos = currentPos;
        prevGlyphInRow  = {font, static_cast<core::Unicode>(character)};
      }

      result.glyphs.push_back(std::move(glyphResult));
    }
    else if (character == ' ')
    {
      if (prevGlyphInRow.has_value())
      {
        const auto [prevFont, prevUnicode] = *prevGlyphInRow;
        const auto prevGlyphIt             = prevFont->glyphsRenderData.find(prevUnicode);
        currentPos.x() += prevGlyphIt->second.layout.advanceWidth * opt.fontSize + spaceOffset;
      }
      else
      {
        currentPos.x() += spaceOffset;
      }
    }
  }
  result.width = currentPos.x() - opt.startPosition.x();
  return result;
}