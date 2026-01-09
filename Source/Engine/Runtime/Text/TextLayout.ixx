export module Engine.Runtime.Text.Layout;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;

import Engine.Runtime.Assets.Font.Manager;
import Engine.Foundation.Logger;

import <algorithm>;

namespace text
{

  export core::SBakedText bakeText(const FVector<FU32String>& lines, const core::SFontData& fontData, core::STextLayoutOptions options);
}