export module Engine.Runtime.Text.Layout;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;

import Engine.Runtime.Assets.Font.Manager;
import Engine.Foundation.Logger;

namespace text
{
  export enum class EHorizontalAlign : uint8
  {
    Left,
    Right,
    Middle,
  };

  export struct STextLayoutOptions
  {
    float fontSize = 16.0f;
    float maxWidth = -1.0f;
    Vec2 startPosition;
    EHorizontalAlign hAlign = EHorizontalAlign::Left;
  };

  export struct SBakedText
  {
    FVector<core::SCharacterRenderInfo> glyphs;
    Vec2 bounds;
  };


  export SBakedText bakeText(const FU32String& text, const core::SFontData& fontData, STextLayoutOptions options)
  {
    SBakedText result;
    result.glyphs.reserve(text.size());

    for (auto c : text)
    {
      const auto unicode = static_cast<uint32>(c);

      if (auto it = fontData.glyphsRenderData.find(unicode); it != fontData.glyphsRenderData.end())
      {
        auto& [_, glyph] = *it;
        
        core::SCharacterRenderInfo renderInfo;
        // TODO: remove this Test code, need to implement right bake text
        renderInfo.pos = options.startPosition + Vec2{glyph.layout.advanceWidth, 0.0};
        renderInfo.scale = options.fontSize;
        renderInfo.glyphIndex = glyph.index;

        result.glyphs.push_back(std::move(renderInfo));
      }
      else
        logWarning("bakeText: character ", c, " was not found");
    }

    return result;
  }
}