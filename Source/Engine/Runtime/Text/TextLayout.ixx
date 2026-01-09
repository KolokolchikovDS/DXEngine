export module Engine.Runtime.Text.Layout;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;

import Engine.Runtime.Assets.Font.Manager;
import Engine.Foundation.Logger;

import <algorithm>;

namespace text
{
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
    Vec2 textAreaSize           = {100.0f, 100.0f};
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
  
  export SBakedText bakeText(const FVector<FU32String>& lines, const core::SFontData& fontData, STextLayoutOptions options);
}