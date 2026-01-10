export module Engine.Runtime.Debug.InfoBuilder:Container;
import :DebugLine;

import Engine.Foundation.CoreTypes;

import <utility>;

namespace debug
{
  export struct CDebugRawString
  {
    FU32String staticPart;
    FU32String dynamicPart;
  };

  export class CDebugInfoContainer
  {
  public:
    CDebugInfoContainer() = default;

    void initDebugInfo(const FVector<CDebugRawString>& strs, const text::STextLayoutOptions& opts, const core::SFontData& font)
    {
      m_perRowOffset = (font.metaData.ascender + font.metaData.descender) * opts.fontSize;
      m_debugStrings.reserve(strs.size());
      int32 glyphsSize = 0;
      for (int i = 0; i < strs.size(); ++i)
      {
        auto rowOpt = opts;
        rowOpt.startPosition += Vec2{0.0f, m_perRowOffset * i};
        
        const auto& str = strs[i];
        m_debugStrings.emplace_back(str.staticPart, str.dynamicPart, rowOpt, font);
        glyphsSize += str.staticPart.size() + str.dynamicPart.size();
      }
      m_glyphsSize = glyphsSize + 10;
    }
    
    FVector<core::SCharacterRenderInfo> debugText() const
    {
      FVector<core::SCharacterRenderInfo> res;
      res.reserve(m_glyphsSize);
      for (const auto& str : m_debugStrings)
        res.append_range(str.bakedGlyphs());
      return res;
    }

    void setRowDynamicPart(uint16 row, const FU32String& str)
    {
      if (row >= m_debugStrings.size())
        return;
      m_debugStrings[row].setDynamicPart(str);
    }

  private:
    FVector<CDebugLine> m_debugStrings;
    uint16 m_glyphsSize  = 0;
    float m_perRowOffset = 10.0f;
  };
}