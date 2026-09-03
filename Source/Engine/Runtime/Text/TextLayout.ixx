export module Engine.Runtime.Text.Layout;

import <span>;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.TextTypes;

import Engine.Foundation.Math;

namespace text
{
  export struct TextLayoutOptions
  {
    Vec2 startPosition = {0.0f, 0.0f};
    float fontSize     = 32.0f;
    float spaceOffset  = 0.4f;
    float staticPartWidth = 150.0f;
  };

  // Fonts are queried in priority order; the first font containing the character supplies its glyph
  export core::BakedTextLine bakeLine(const FU32String&, std::span<const core::FontData*>, TextLayoutOptions);
}