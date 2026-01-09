export module Engine.Runtime.Text.Layout;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;

import Engine.Runtime.Assets.Font.Manager;
import Engine.Foundation.Logger;

import <algorithm>;

namespace text
{
  struct SLineWord
  {
    size_t start;
    size_t len;
    float width;
  };

  export enum class EHorizontalAlign : uint8
  {
    Left,
    Right,
    Center,
  };

  export enum class ETextLayoutMode : uint8
  {
    StaticSizeWordWrap,
    DynamicSizeShrinkToFit
  };

  export struct STextLayoutOptions
  {
    float fontSize              = 32.0f;
    Vec2 textAreaSize           = {-1.0f, -1.0f};
    Vec2 startPosition          = {0.0f, 0.0f};
    EHorizontalAlign hAlign     = EHorizontalAlign::Left;
    ETextLayoutMode layoutMode  = ETextLayoutMode::StaticSizeWordWrap;
    float lineSpacingMultiplier = 1.0f;
  };

  export struct SBakedText
  {
    FVector<core::SCharacterRenderInfo> glyphs;
    Vec2 bounds;
  };

  struct SWordInfo
  {
    size_t startIndex;
    size_t length;
    float width;
  };

  const core::SGlyphRenderData* getGlyph(const core::SFontData& fontData, uint32 unicode)
  {
    if (auto it = fontData.glyphsRenderData.find(unicode); it != fontData.glyphsRenderData.end())
      return &it->second;
    return nullptr;
  }

  float measureTextWidth(const FU32String& text, size_t start, size_t len, const core::SFontData& fontData, float scale)
  {
    float width = 0.0f;
    for (size_t i = start; i < start + len && i < text.size(); ++i)
    {
      const uint32 unicode = static_cast<uint32>(text[i]);
      if (const auto* glyph = getGlyph(fontData, unicode))
        width += glyph->layout.advanceWidth * scale;
      else if (unicode == ' ')
        width += (fontData.metaData.unitsPerEm * 0.25f) * scale;
    }
    return width;
  }

  export SBakedText bakeText(const FVector<FU32String>& lines, const core::SFontData& fontData, STextLayoutOptions options)
  {
    SBakedText result;
    size_t totalChars = 0;
    for (const auto& line : lines)
      totalChars += line.size();
    result.glyphs.reserve(totalChars);

    const auto unitsPerEm     = static_cast<float>(fontData.metaData.unitsPerEm);
    const auto fontLineHeight = static_cast<float>(fontData.metaData.ascender - fontData.metaData.descender + fontData.metaData.lineGap);

    Vec2 cursor        = {0.0f, 0.0f};
    float maxLineWidth = 0.0f;

    for (const auto& lineText : lines)
    {
      if (options.layoutMode == ETextLayoutMode::StaticSizeWordWrap)
      {
        float currentScale     = options.fontSize / unitsPerEm;
        float scaledLineHeight = fontLineHeight * currentScale * options.lineSpacingMultiplier;

        size_t wordStart       = 0;
        float currentLineWidth = 0.0f;

        FVector<SLineWord> wordsInCurrentLine;

        auto flushLine = [&](bool newParagraph)
        {
          float xAlignOffset = 0.0f;
          if (options.textAreaSize.x > 0)
          {
            if (options.hAlign == EHorizontalAlign::Center)
              xAlignOffset = (options.textAreaSize.x - currentLineWidth) * 0.5f;
            else if (options.hAlign == EHorizontalAlign::Right)
              xAlignOffset = options.textAreaSize.x - currentLineWidth;
          }

          float xPos = 0.0f;
          for (const auto& word : wordsInCurrentLine)
          {
            for (size_t i = word.start; i < word.start + word.len; ++i)
            {
              uint32 unicode    = static_cast<uint32>(lineText[i]);
              const auto* glyph = getGlyph(fontData, unicode);

              float advance = 0.0f;
              if (glyph)
              {
                advance = glyph->layout.advanceWidth * currentScale;
                if (unicode != ' ')
                {
                  core::SCharacterRenderInfo renderInfo;
                  float xOffset = glyph->layout.leftSideBearing * currentScale;

                  renderInfo.pos = options.startPosition + cursor + Vec2{xAlignOffset + xPos + xOffset, 0.0f};
                  renderInfo.pos.y() += (fontData.metaData.ascender * currentScale);

                  renderInfo.scale      = options.fontSize;
                  renderInfo.glyphIndex = glyph->index;
                  result.glyphs.push_back(renderInfo);
                }
              }
              else if (unicode == ' ')
                advance = (unitsPerEm * 0.25f) * currentScale;

              xPos += advance;
            }
          }

          maxLineWidth = std::max(maxLineWidth, currentLineWidth);

          cursor.y += scaledLineHeight;
          cursor.x = 0.0f;
          wordsInCurrentLine.clear();
          currentLineWidth = 0.0f;

          if (options.textAreaSize.y > 0 && cursor.y > options.textAreaSize.y)
          {
            return false;
          }
          return true;
        };

        for (size_t i = 0; i <= lineText.size(); ++i)
        {
          bool isEnd   = (i == lineText.size());
          bool isSpace = !isEnd && (lineText[i] == ' ');

          if (isSpace || isEnd)
          {
            if (i > wordStart)
            {
              size_t len  = i - wordStart;
              float wordW = measureTextWidth(lineText, wordStart, len, fontData, currentScale);

              float spaceW = 0.0f;
              if (isSpace)
              {
                spaceW = measureTextWidth(lineText, i, 1, fontData, currentScale);
              }

              if (options.textAreaSize.x > 0 &&
                  wordsInCurrentLine.size() > 0 &&
                  (currentLineWidth + wordW) > options.textAreaSize.x)
                if (!flushLine(false))
                  break;

              wordsInCurrentLine.push_back({wordStart, len + (isSpace ? 1 : 0), wordW + spaceW});
              currentLineWidth += wordW + spaceW;
            }
            else if (isSpace)
            {
              float spaceW = measureTextWidth(lineText, i, 1, fontData, currentScale);
              wordsInCurrentLine.push_back({i, 1, spaceW});
              currentLineWidth += spaceW;
            }

            wordStart = i + 1;
          }
        }
        flushLine(true);
      }

      else if (options.layoutMode == ETextLayoutMode::DynamicSizeShrinkToFit)
      {
        float currentFontSize = options.fontSize;
        float scale           = currentFontSize / unitsPerEm;
        float lineWidth       = measureTextWidth(lineText, 0, lineText.size(), fontData, scale);

        if (options.textAreaSize.x > 0)
        {
          int iterations = 0;
          while (lineWidth > options.textAreaSize.x && iterations < 20 && currentFontSize > 1.0f)
          {
            currentFontSize *= 0.9f;
            scale     = currentFontSize / unitsPerEm;
            lineWidth = measureTextWidth(lineText, 0, lineText.size(), fontData, scale);
            iterations++;
          }
        }

        float scaledLineHeight = fontLineHeight * scale * options.lineSpacingMultiplier;

        float xOffset = 0.0f;
        if (options.textAreaSize.x > 0)
        {
          if (options.hAlign == EHorizontalAlign::Center)
            xOffset = (options.textAreaSize.x - lineWidth) * 0.5f;
          else if (options.hAlign == EHorizontalAlign::Right)
            xOffset = options.textAreaSize.x - lineWidth;
        }

        Vec2 lineCursor = cursor;
        lineCursor.x += xOffset;

        for (auto c : lineText)
        {
          uint32 unicode    = static_cast<uint32>(c);
          const auto* glyph = getGlyph(fontData, unicode);

          float advance = 0.0f;

          if (glyph)
          {
            advance = glyph->layout.advanceWidth * scale;
            if (unicode != ' ')
            {
              core::SCharacterRenderInfo renderInfo;
              renderInfo.pos = options.startPosition + lineCursor + Vec2{glyph->layout.leftSideBearing * scale, 0.0f};
              // Сдвиг базовой линии
              renderInfo.pos.y += (fontData.metaData.ascender * scale);

              renderInfo.scale      = currentFontSize;
              renderInfo.glyphIndex = glyph->index;
              result.glyphs.push_back(renderInfo);
            }
          }
          else if (unicode == ' ')
            advance = (unitsPerEm * 0.25f) * scale;

          lineCursor.x += advance;
        }

        maxLineWidth = std::max(maxLineWidth, lineWidth);
        cursor.y += scaledLineHeight;
      }
    }

    result.bounds = {maxLineWidth, cursor.y};
    return result;
  }
}