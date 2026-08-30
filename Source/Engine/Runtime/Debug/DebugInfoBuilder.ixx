module;
#include <optional>
#include <charconv>
#include <algorithm>
#include <Shared/SharedRenderTypes.h>
export module Engine.Runtime.Debug.InfoBuilder;
import Engine.Runtime.Debug.Container;
import Engine.Runtime.Debug.InfoRows;

import Engine.Runtime.Text.Layout;
import Engine.Runtime.Assets.Font.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.ProcessMemory;
import Engine.Foundation.RenderTypes;


namespace debug
{
  FU32String formatBytes(uint64 bytes)
  {
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    if (mb >= 1024.0)
    {
      auto result = utils::toU32String(mb / 1024.0, std::chars_format::fixed, 2);
      result += U" GB";
      return result;
    }
    auto result = utils::toU32String(mb, std::chars_format::fixed, 0);
    result += U" MB";
    return result;
  }

  FU32String formatBudget(uint64 usage, uint64 budget)
  {
    auto result = formatBytes(usage);
    result += U" / ";
    result += formatBytes(budget);
    return result;
  }

  FU32String asciiToU32(FStringView str)
  {
    FU32String out;
    out.reserve(str.size());
    for (const char character : str)
      out += static_cast<char32_t>(static_cast<unsigned char>(character));
    return out;
  }

  FU32String splitCamelCase(FStringView name)
  {
    FU32String out;
    out.reserve(name.size() + 4);
    for (size_t index = 0; index < name.size(); ++index)
    {
      const char character = name[index];
      if (index > 0 && character >= 'A' && character <= 'Z' && !(name[index - 1] >= 'A' && name[index - 1] <= 'Z'))
        out += U' ';
      out += static_cast<char32_t>(static_cast<unsigned char>(character));
    }
    return out;
  }

  FU32String formatMs(double ms)
  {
    auto result = utils::toU32String(ms, std::chars_format::fixed, 2);
    result += U" ms";
    return result;
  }


  // TODO: Use pool allocators including in all nested classes
  // TODO: Compare numeric values before converting them to strings.
  // TODO: Prepare debug information for Debug mode and ReleaseWithDebugInfo.
  // TODO: Replace all lines with U32 to char.
  export class CDebugInfoBuilder
  {
  public:
    explicit CDebugInfoBuilder(
        const asset::CFontManager& fm,
        const core::DebugInfoData& info)
      : m_fontManager{fm}
    {
      FVector<CDebugRawString> strings{
          g_headerFrame,
          g_fps,
          g_frameTime,
          g_cpuTime,
          g_gpuTime,
          g_space0,
          g_headerScene,
          g_sceneObjects,
          g_renderMode,
          g_space1,
          g_headerMemory,
          g_cpuRam,
          g_gpuVram,
          g_engineVram,
          g_engineVramBuffers,
          g_engineVramTransient,
          g_engineVramRt,
          g_engineVramTex,
          g_space2,
          g_headerResources,
          g_meshCount,
          g_materialCount,
          g_textureCount,
          g_space3,
          g_headerGpuStats,
          g_visibleInstances,
          g_visibleMeshlets,
          g_triangles,
          g_candidates,
          g_space4,
          g_headerGpuPasses,
      };

      m_passRowLabels.reserve(info.passNames.size());
      for (const auto& name : info.passNames)
      {
        auto label = splitCamelCase(name);
        label += U": ";
        m_passRowLabels.push_back(label);
        strings.push_back(CDebugRawString{label, U""});
      }

      text::TextLayoutOptions opt;
      opt.fontSize        = DEBUG_TEXT_FONT_SIZE;
      opt.startPosition   = {DEBUG_TEXT_START_X, DEBUG_TEXT_START_Y};
      opt.staticPartWidth = DEBUG_TEXT_STATIC_PART_WIDTH;
      opt.spaceOffset     = DEBUG_TEXT_SPACE_OFFSET;
      m_textContainer.initDebugInfo(strings, opt, m_fontManager.fontData(asset::c_defaultFont));
    }

    FVector<core::CharacterRenderPayload> debugText(const core::DebugInfoData& info, std::optional<TimerResult> oTimer, uint32 renderMode)
    {
      if (oTimer.has_value())
      {
        const auto timer = oTimer.value();
        m_textContainer.setRowDynamicPart(g_fps.staticPart, utils::toU32String(timer.fps));
        m_textContainer.setRowDynamicPart(g_frameTime.staticPart, formatMs(timer.mspf));
        m_textContainer.setRowDynamicPart(g_cpuTime.staticPart, formatMs(timer.cpuTime));
        m_textContainer.setRowDynamicPart(g_gpuTime.staticPart, formatMs(timer.gpuTime));
      }
      m_textContainer.setRowDynamicPart(g_sceneObjects.staticPart, utils::toU32String(info.entityCount));

      const auto cpu = core::getProcessMemoryInfo();
      m_textContainer.setRowDynamicPart(g_cpuRam.staticPart, formatBytes(cpu.privateBytes));

      m_textContainer.setRowDynamicPart(g_gpuVram.staticPart, formatBudget(info.gpuLocalUsageBytes, info.gpuLocalBudgetBytes));

      m_textContainer.setRowDynamicPart(g_engineVram.staticPart, formatBytes(info.bufferMemoryBytes + info.renderTargetMemoryBytes + info.textureMemoryBytes));
      m_textContainer.setRowDynamicPart(g_engineVramBuffers.staticPart, formatBytes(info.bufferMemoryBytes));
      m_textContainer.setRowDynamicPart(g_engineVramTransient.staticPart, formatBytes(info.transientBufferMemoryBytes));
      m_textContainer.setRowDynamicPart(g_engineVramRt.staticPart, formatBytes(info.renderTargetMemoryBytes));
      m_textContainer.setRowDynamicPart(g_engineVramTex.staticPart, formatBytes(info.textureMemoryBytes));

      m_textContainer.setRowDynamicPart(g_meshCount.staticPart, utils::toU32String(info.meshCount));
      m_textContainer.setRowDynamicPart(g_materialCount.staticPart, utils::toU32String(info.materialCount));
      m_textContainer.setRowDynamicPart(g_textureCount.staticPart, utils::toU32String(info.textureCount));

      if (info.gpuCountersValid)
      {
        m_textContainer.setRowDynamicPart(g_visibleInstances.staticPart, utils::toU32String(info.visibleInstances));
        m_textContainer.setRowDynamicPart(g_visibleMeshlets.staticPart, utils::toU32String(info.visibleMeshlets));
        m_textContainer.setRowDynamicPart(g_triangles.staticPart, utils::toU32String(info.triangles));
        m_textContainer.setRowDynamicPart(g_candidates.staticPart, utils::toU32String(info.meshletCandidates));
      }

      if (info.passTimesValid)
      {
        const auto count = std::min(info.passTimesMs.size(), m_passRowLabels.size());
        for (size_t index = 0; index < count; ++index)
          m_textContainer.setRowDynamicPart(m_passRowLabels[index], formatMs(info.passTimesMs[index]));
      }

      FU32String modeLine;
      switch (renderMode)
      {
        case RENDER_MODE_LIT:
          modeLine = U"1 - Lit";
          break;
        case RENDER_MODE_MESHLET_COLOR:
          modeLine = U"2 - Meshlet Colors";
          break;
        case RENDER_MODE_WIREFRAME:
          modeLine = U"3 - Wireframe";
          break;
        case RENDER_MODE_NORMALS:
          modeLine = U"4 - Normals";
          break;
        default:
          modeLine = U"?";
          break;
      }
      m_textContainer.setRowDynamicPart(g_renderMode.staticPart, modeLine);

      return m_textContainer.debugText();
    }

    Vec4 debugPanelRect() const noexcept { return m_textContainer.panelRect(); }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    FVector<FU32String> m_passRowLabels;
  };
}