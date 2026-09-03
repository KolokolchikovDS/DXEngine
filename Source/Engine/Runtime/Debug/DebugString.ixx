module;
#include <utility>
#include <string_view>
#include <span>
export module Engine.Runtime.Debug.DebugLine;

import Engine.Foundation.TextTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;

import Engine.Runtime.Text.Layout;


namespace debug
{
  export class CDebugLine
  {
  public:
    explicit CDebugLine(
        const FU32String& staticPart,
        const FU32String& dynamicPart,
        const text::TextLayoutOptions& opts,
        const core::FontData& font)
      : m_options{opts},
        m_font{&font}
    {
      setStaticPart(staticPart);
      setDynamicPart(dynamicPart);
    }

    bool setPosition(const Vec2& pos) noexcept
    {
      if (m_options.startPosition.isNearEqual(pos))
        return false;
      m_options.startPosition = pos;
      bakeStaticPart();
      bakeDynamicPart();
      return true;
    }

    bool setStaticPart(const FU32String& str) noexcept
    {
      if (m_staticPart.compare(str) == 0)
        return false;
      m_staticPart = str;
      bakeStaticPart();
      return true;
    }

    bool setDynamicPart(std::basic_string_view<char32_t> str) noexcept
    {
      if (m_dynamicPart.compare(str) == 0)
        return false;
      m_dynamicPart = str;
      bakeDynamicPart();
      return true;
    }

    FVector<core::CharacterRenderPayload> bakedGlyphs() const noexcept
    {
      FVector<core::CharacterRenderPayload> res;
      res.reserve(m_staticGlyphs.size() + m_dynamicGlyphs.size());
      res.append_range(m_staticGlyphs);
      res.append_range(m_dynamicGlyphs);
      return res;
    }

    float lineWidth() const noexcept { return m_staticPartWidth + m_dynamicPartWidth; }

  private:
    void bakeStaticPart()
    {
      m_staticGlyphs.clear();
      auto bakedLine = text::bakeLine(m_staticPart, std::span<const core::FontData*>{&m_font, 1}, m_options);
      m_staticGlyphs.append_range(std::move(bakedLine.glyphs));
      m_staticPartWidth = bakedLine.width;
    }

    void bakeDynamicPart()
    {
      m_dynamicGlyphs.clear();
      auto dOpts = m_options;
      dOpts.startPosition += Vec2{m_options.staticPartWidth, 0.0f};
      auto bakedLine = text::bakeLine(m_dynamicPart, std::span<const core::FontData*>{&m_font, 1}, dOpts);
      m_dynamicGlyphs.append_range(std::move(bakedLine.glyphs));
      m_dynamicPartWidth = bakedLine.width;
    }

    FU32String m_staticPart;
    FU32String m_dynamicPart;
    text::TextLayoutOptions m_options;
    FVector<core::CharacterRenderPayload> m_staticGlyphs;
    FVector<core::CharacterRenderPayload> m_dynamicGlyphs;
    const core::FontData* m_font;
    float m_staticPartWidth  = 0.0f;
    float m_dynamicPartWidth = 0.0f;
  };
}