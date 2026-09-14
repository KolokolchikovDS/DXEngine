module;
#include <Core/CheckMacros.h>
#include <Shared/EngineSettings.h>
#include <string_view>
#include <tbb/scalable_allocator.h>
#include <utility>
#include <vector>
export module Engine.Runtime.Debug.Container;
import Engine.Runtime.Debug.DebugLine;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.TextUtils;
import Engine.Foundation.Logger;
import Engine.Runtime.Text.Layout;


namespace debug
{
  export struct CDebugRawString
  {
    FU32String staticPart;
    FU32String dynamicPart;

    bool operator==(const CDebugRawString& rhs) const noexcept { return staticPart.compare(rhs.staticPart) == 0; }
  };

  export class CDebugInfoContainer
  {
  public:
    CDebugInfoContainer() = default;

    void initDebugInfo(const FVector<CDebugRawString>& strs, const text::TextLayoutOptions& opts, const core::FontData& font)
    {
      m_perRowOffset = (font.metaData.ascender + font.metaData.descender) * opts.fontSize;
      m_debugStrings.reserve(strs.size());
      uint16 glyphsSize   = 0;
      const auto strCount = static_cast<int32>(strs.size());
      for (int32 idx = 0; idx < strCount; ++idx)
      {
        auto rowOpt = opts;
        rowOpt.startPosition += Vec2{0.0f, m_perRowOffset * static_cast<float>(idx)};

        const auto& str = strs[static_cast<uint32>(idx)];
        if (!m_stringIndexes.emplace(str.staticPart, static_cast<uint32>(m_debugStrings.size())).second)
          logWarning("Duplicate debug row static part: row will not be updated separately");
        m_debugStrings.emplace_back(str.staticPart, str.dynamicPart, rowOpt, font);
        glyphsSize += static_cast<uint16>(str.staticPart.size() + str.dynamicPart.size());
      }
      m_glyphsSize = glyphsSize + 10u;

      m_panelRect = text::padRect(
          Vec4{
              opts.startPosition.x(),
              opts.startPosition.y() - font.metaData.ascender * opts.fontSize,
              opts.staticPartWidth + DEBUG_PANEL_MAX_DYNAMIC_WIDTH,
              static_cast<float>(strCount) * m_perRowOffset},
          DEBUG_PANEL_PADDING);
    }

    FVector<core::CharacterRenderPayload> debugText() const
    {
      FVector<core::CharacterRenderPayload> res;
      res.reserve(m_glyphsSize);
      for (const auto& str : m_debugStrings)
        res.append_range(str.bakedGlyphs());
      return res;
    }

    void setRowDynamicPart(size_t rowIndex, std::basic_string_view<char32_t> newDynamicPart)
    {
      if (rowIndex >= m_debugStrings.size())
        return;
      m_debugStrings[rowIndex].setDynamicPart(newDynamicPart);
    }

    void setRowStaticPart(size_t rowIndex, const FU32String& newStaticPart)
    {
      if (rowIndex >= m_debugStrings.size())
        return;
      m_debugStrings[rowIndex].setStaticPart(newStaticPart);
    }

    size_t rowIndex(const FU32String& staticPart) const
    {
      if (auto it = m_stringIndexes.find(staticPart); it != m_stringIndexes.end())
        return it->second;
      BROKEN_INVARIANT("Debug row not found");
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