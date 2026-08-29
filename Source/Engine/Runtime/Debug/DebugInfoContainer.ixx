module;
#include <tbb/scalable_allocator.h>
#include <utility>
#include <vector>
export module Engine.Runtime.Debug.Container;
import Engine.Runtime.Debug.DebugLine;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Logger;
import Engine.Runtime.Text.Layout;


namespace debug
{
  constexpr float c_panelPadding = 8.0f;
  constexpr float c_panelMaxDynamicWidth = 160.0f;

  export struct CDebugRawString
  {
    FU32String staticPart;
    FU32String dynamicPart;

    bool operator==(const CDebugRawString& rhs) const noexcept
    {
      return staticPart.c_str() == rhs.staticPart.c_str();
    }
  };

  export class CDebugInfoContainer
  {
  public:
    CDebugInfoContainer() = default;

    void initDebugInfo(const FVector<CDebugRawString>& strs, const text::STextLayoutOptions& opts, const core::FontData& font)
    {
      m_perRowOffset = (font.metaData.ascender + font.metaData.descender) * opts.fontSize;
      m_debugStrings.reserve(strs.size());
      uint16 glyphsSize = 0;
      const auto strCount = static_cast<int32>(strs.size());
      for (int32 i = 0; i < strCount; ++i)
      {
        auto rowOpt = opts;
        rowOpt.startPosition += Vec2{0.0f, m_perRowOffset * static_cast<float>(i)};

        const auto& str = strs[static_cast<uint32>(i)];
        if (!m_stringIndexes.emplace(str.staticPart, static_cast<uint32>(m_debugStrings.size())).second)
          logWarning("Duplicate debug row static part: row will not be updated separately");
        m_debugStrings.emplace_back(str.staticPart, str.dynamicPart, rowOpt, font);
        glyphsSize += static_cast<uint16>(str.staticPart.size() + str.dynamicPart.size());
      }
      m_glyphsSize = glyphsSize + 10u;

      m_panelRect = Vec4{
          opts.startPosition.x() - c_panelPadding,
          opts.startPosition.y() - font.metaData.ascender * opts.fontSize - c_panelPadding,
          opts.staticPartWidth + c_panelMaxDynamicWidth + 2.0f * c_panelPadding,
          static_cast<float>(strCount) * m_perRowOffset + 2.0f * c_panelPadding};
    }

    FVector<core::CharacterRenderPayload> debugText() const
    {
      FVector<core::CharacterRenderPayload> res;
      res.reserve(m_glyphsSize);
      for (const auto& str : m_debugStrings)
        res.append_range(str.bakedGlyphs());
      return res;
    }

    void setRowDynamicPart(const FU32String& staticPart, const FU32String& newDynamicPart)
    {
      if (auto it = m_stringIndexes.find(staticPart); it != m_stringIndexes.end())
      {
        const auto& [_, index] = *it;
        if (index >= m_debugStrings.size())
          return;
        m_debugStrings[index].setDynamicPart(newDynamicPart);
      }
    }

    Vec4 panelRect() const noexcept { return m_panelRect; }

  private:
    FHashFlatMap<FU32String, uint32> m_stringIndexes;
    FVector<CDebugLine> m_debugStrings;
    uint16 m_glyphsSize  = 0;
    float m_perRowOffset = 10.0f;
    Vec4 m_panelRect{};
  };
}