export module Engine.Foundation.Color;

import Engine.Foundation.CoreTypes;

namespace core
{
  export class CColor
  {
  public:
    uint8 m_red;
    uint8 m_green;
    uint8 m_blue;
    uint8 m_alpha;

    CColor()
      : m_red(0),
        m_green(0),
        m_blue(0),
        m_alpha(255)
    {
    }

    CColor(uint8 r, uint8 g, uint8 b, uint8 a = 255)
      : m_red{r},
        m_green(g),
        m_blue{b},
        m_alpha(a)
    {
    }

    explicit CColor(uint32 hexValue)
    {
      m_red   = (hexValue >> 24) & 0xFF;
      m_green = (hexValue >> 16) & 0xFF;
      m_blue  = (hexValue >> 8) & 0xFF;
      m_alpha = (hexValue) & 0xFF;
    }

    uint32 packRGBA() const
    {
      return (static_cast<uint32>(m_red) << 24) |
             (static_cast<uint32>(m_green) << 16) |
             (static_cast<uint32>(m_blue) << 8) |
             (static_cast<uint32>(m_alpha));
    }

    uint32 packABGR() const
    {
      return (static_cast<uint32>(m_alpha) << 24) |
             (static_cast<uint32>(m_blue) << 16) |
             (static_cast<uint32>(m_green) << 8) |
             (static_cast<uint32>(m_red));
    }

    void toFloatArray(float outColor[4]) const
    {
      outColor[0] = m_red / 255.0f;
      outColor[1] = m_green / 255.0f;
      outColor[2] = m_blue / 255.0f;
      outColor[3] = m_alpha / 255.0f;
    }

    bool operator==(const CColor& other) const = default;
    bool operator!=(const CColor& other) const = default;

    static CColor white() { return CColor(255, 255, 255); }
    static CColor black() { return CColor(0, 0, 0); }
    static CColor red() { return CColor(255, 0, 0); }
    static CColor green() { return CColor(0, 255, 0); }
    static CColor blue() { return CColor(0, 0, 255); }
    static CColor yellow() { return CColor(255, 255, 0); }
    static CColor cyan() { return CColor(0, 255, 255); }
    static CColor magenta() { return CColor(255, 0, 255); }
    static CColor gray() { return CColor(128, 128, 128); }
    static CColor orange() { return CColor(255, 165, 0); }
    static CColor transparent() { return CColor(0, 0, 0, 0); }
  };
}