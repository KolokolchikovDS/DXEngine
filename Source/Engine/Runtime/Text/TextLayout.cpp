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

  bool isInvisibleFormattingCharacter(core::Unicode character)
  {
    return (character >= 0x200B && character <= 0x200F) || // zero-width space, joiners, direction marks
           (character >= 0xFE00 && character <= 0xFE0F);   // variation selectors
  }
}

core::BakedTextLine text::bakeLine(const FU32String& line, std::span<const core::FontData*> fonts, TextLayoutOptions opt)
{
  core::BakedTextLine result;
  result.glyphs.reserve(line.size());

  float spaceOffset = opt.spaceOffset * opt.fontSize;

  struct PrevGlyph
  {
    const core::FontData* font;
    const core::GlyphRenderData* glyphData;
    core::Unicode unicode;
  };
  std::optional<PrevGlyph> prevGlyphInRow;

  Vec2 currentPos = opt.startPosition;

  for (const auto character : line)
  {
    if (isInvisibleFormattingCharacter(static_cast<core::Unicode>(character)))
      continue;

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

    if (!glyphData && character != ' ')
    {
      // Draw a stub for codepoints absent from all fonts
      font      = fonts.front();
      glyphData = &font->missingGlyph;
    }

    if (glyphData)
    {
      core::CharacterRenderPayload glyphResult;
      glyphResult.scale         = opt.fontSize;
      glyphResult.glyphIndex    = glyphData->index;
      glyphResult.glyphletCount = glyphData->glyphletCount;

      if (prevGlyphInRow.has_value())
      {
        const auto& prevGlyph = *prevGlyphInRow;

        float kerning = 0.0f;
        if (prevGlyph.font == font)
          kerning = kerningOffset(font->kerningTable, prevGlyph.unicode, static_cast<core::Unicode>(character));

        if (kerning > TEXT_KERNING_THRESHOLD)
        {
          currentPos.x() += -kerning * opt.fontSize;
          glyphResult.pos = currentPos;
        }
        else
        {
          currentPos.x() += (prevGlyph.glyphData->layout.advanceWidth + glyphData->layout.leftSideBearing) * opt.fontSize;
          glyphResult.pos = currentPos;
        }

        prevGlyphInRow = PrevGlyph{font, glyphData, static_cast<core::Unicode>(character)};
      }
      else
      {
        glyphResult.pos = currentPos;
        prevGlyphInRow  = PrevGlyph{font, glyphData, static_cast<core::Unicode>(character)};
      }

      result.glyphs.push_back(std::move(glyphResult));
    }
    else if (character == ' ')
    {
      if (prevGlyphInRow.has_value())
        currentPos.x() += prevGlyphInRow->glyphData->layout.advanceWidth * opt.fontSize + spaceOffset;
      else
        currentPos.x() += spaceOffset;
    }
  }
  result.width = currentPos.x() - opt.startPosition.x();
  return result;
}