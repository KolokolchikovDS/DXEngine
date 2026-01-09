export module Engine.Runtime.Text.Layout;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.TextTypes;


namespace text
{
  export core::SBakedText bakeText(const FVector<FU32String>& lines, const core::SFontData& font, core::STextLayoutOptions opt);
}