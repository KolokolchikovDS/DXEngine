export module Engine.Runtime.Debug.InfoBuilder:DebugString;

import Engine.Foundation.TextTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;

import Engine.Runtime.Text.Layout;

namespace debug
{
  class CDebugString
  {
  public:
    CDebugString() = default;

    explicit CDebugString(const text::STextLayoutOptions& opts, const FU32String& staticPart, const FU32String& dynamicPart)
      : m_options{opts}
    {
      setStaticPart(staticPart);
      setDynamicPart(dynamicPart);
    }

    void setPosition(const Vec2& pos) noexcept
    {
      m_options.startPosition = pos;
    }

    void setStaticPart(const FU32String& str) noexcept
    {
      m_staticPart     = str;
      m_haveStaticPart = true;
    }

    void setDynamicPart(const FU32String& str) noexcept
    {
      m_dynamicPart     = str;
      m_haveDynamicPart = true;
    }

  private:
    void bakeStaticPart()
    {
      m_bakedStaticPart = text::bakeText()
    }
    
    FU32String m_staticPart;
    FU32String m_dynamicPart;
    text::STextLayoutOptions m_options;
    core::AABB2D m_aabb;
    FVector<core::SCharacterRenderInfo> m_bakedStaticPart;
    FVector<core::SCharacterRenderInfo> m_bakedDynamicPart;
    float m_fontSize       = 32.0f;
    float m_spaceOffset    = 0.3f;
    bool m_haveStaticPart  = false;
    bool m_haveDynamicPart = false;
  };
}