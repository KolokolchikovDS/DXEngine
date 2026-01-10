export module Engine.Runtime.Debug.InfoBuilder:DebugLine;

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
        const text::STextLayoutOptions& opts,
        const core::SFontData& font)
      : m_options{opts},
        m_font{font}
    {
      m_spaceWidth = opts.spaceOffset * opts.fontSize;
      m_bakedGlyphs.reserve(staticPart.size() + dynamicPart.size());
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
      if (m_staticPart.c_str() == str.c_str())
        return false;
      m_staticPart = str;
      bakeStaticPart();
      return true;
    }

    bool setDynamicPart(const FU32String& str) noexcept
    {
      if (m_dynamicPart.c_str() == str.c_str())
        return false;
      m_dynamicPart = str;
      bakeDynamicPart();
      return true;
    }

    const FVector<core::SCharacterRenderInfo>& bakedGlyphs() const noexcept { return m_bakedGlyphs; }
    float lineWidth() const noexcept { return m_staticPartWidth + m_spaceWidth + m_dynamicPartWidth;}

  private:
    void bakeStaticPart()
    {
      auto bakedLine = text::bakeLine(m_staticPart, m_font, m_options);
      m_bakedGlyphs.insert_range(m_bakedGlyphs.begin(), std::move(bakedLine.glyphs));
      m_staticPartWidth = bakedLine.width;
    }

    void bakeDynamicPart()
    {
      auto dOpts = m_options;
      dOpts.startPosition += Vec2{m_staticPartWidth + m_spaceWidth, 0.0f};
      auto bakedLine = text::bakeLine(m_dynamicPart, m_font, dOpts);
      m_bakedGlyphs.insert_range(m_bakedGlyphs.begin() + m_staticPart.size(), std::move(bakedLine.glyphs));
      m_dynamicPartWidth = bakedLine.width;
    }

    FU32String m_staticPart;
    FU32String m_dynamicPart;
    text::STextLayoutOptions m_options;
    FVector<core::SCharacterRenderInfo> m_bakedGlyphs;
    const core::SFontData& m_font;
    float m_staticPartWidth  = 0.0f;
    float m_dynamicPartWidth = 0.0f;
    float m_spaceWidth = 1.0f;
  };
}