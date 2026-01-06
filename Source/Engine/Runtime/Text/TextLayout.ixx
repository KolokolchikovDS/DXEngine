export module Engine.Runtime.Text.Layout;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;

import Engine.Runtime.Assets.Font.Manager;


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
    float fontSize          = 16.0f;
    float maxWidth          = -1.0f;
    float lineHeight        = 1.2f;
    EHorizontalAlign hAlign = EHorizontalAlign::Left;
  };

  export struct SBakedText
  {
    FVector<core::SCharacterRenderInfo> glyphs;
    Vec2 bounds;
  };


  export SBakedText bakeText(const FVector<FString>& text, const core::SFontData& fontData, STextLayoutOptions options)
  {
    SBakedText result;

    return result;
  }
}