module;
#include <optional>
#include <charconv>
#include <algorithm>
#include <Shared/SharedRenderTypes.h>
export module Engine.Runtime.Debug.InfoBuilder;
import Engine.Runtime.Debug.Container;

import Engine.Runtime.Text.Layout;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Graphics.Renderer;
import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.Logger;
import Engine.Foundation.TextTypes;
import Engine.Foundation.ProcessMemory;


namespace debug
{
  CDebugRawString g_fps{U"FPS: ", U"90"};
  CDebugRawString g_mspf{U"MSPF: ", U"6.044"};
  CDebugRawString g_cpuTime{U"CPU: ", U"6.044"};
  CDebugRawString g_gpuTime{U"GPU: ", U"6.044"};
  CDebugRawString g_space0{U"", U""};
  CDebugRawString g_sceneObjects{U"Scene Objects: ", U"50'000"};
  CDebugRawString g_cpuRam{U"CPU RAM: ", U""};
  CDebugRawString g_gpuVram{U"VRAM: ", U""};
  CDebugRawString g_gpuEngineVram{U"VRAM Engine: ", U""};
  CDebugRawString g_resources{U"Resources: ", U""};
  CDebugRawString g_gpuStats{U"GPU Stats: ", U""};
  CDebugRawString g_passTimes{U"GPU Passes(ms): ", U""};
  CDebugRawString g_renderMode{U"Render Mode: ", U""};
  CDebugRawString g_space1{U"", U""};


  FU32String formatBytes(uint64 bytes)
  {
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    if (mb >= 1024.0)
    {
      auto s = utils::toU32String(mb / 1024.0, std::chars_format::fixed, 2);
      s += U" GB";
      return s;
    }
    auto s = utils::toU32String(mb, std::chars_format::fixed, 0);
    s += U" MB";
    return s;
  }

  FU32String formatBudget(uint64 usage, uint64 budget)
  {
    auto s = formatBytes(usage);
    s += U" / ";
    s += formatBytes(budget);
    return s;
  }

  FU32String asciiToU32(FStringView str)
  {
    FU32String out;
    out.reserve(str.size());
    for (const char c : str)
      out += static_cast<char32_t>(static_cast<unsigned char>(c));
    return out;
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
        const ecs::CScene& scene,
        const gfx::CRenderer& renderer)
      : m_fontManager{fm},
        m_scene{scene},
        m_renderer{renderer}
    {
      FVector<CDebugRawString> strings{
          g_fps,
          g_mspf,
          g_cpuTime,
          g_gpuTime,
          g_space0,
          g_sceneObjects,
          g_cpuRam,
          g_gpuVram,
          g_gpuEngineVram,
          g_resources,
          g_gpuStats,
          g_passTimes,
          g_renderMode,
          g_space1,
      };

      text::STextLayoutOptions opt;
      opt.fontSize        = 22.0f;
      opt.startPosition   = {100.0f, 100.0f};
      opt.staticPartWidth = 200.0f;
      opt.spaceOffset     = 0.3f;
      m_textContainer.initDebugInfo(strings, opt, m_fontManager.fontData(asset::c_defaultFont));
    }

    FVector<core::CharacterRenderPayload> debugText(std::optional<TimerResult> oTimer, uint32 renderMode)
    {
      if (oTimer.has_value())
      {
        const auto timer = oTimer.value();
        m_textContainer.setRowDynamicPart(g_fps.staticPart, utils::toU32String(timer.fps));
        m_textContainer.setRowDynamicPart(g_mspf.staticPart, utils::toU32String(timer.mspf));
        m_textContainer.setRowDynamicPart(g_cpuTime.staticPart, utils::toU32String(timer.cpuTime));
        m_textContainer.setRowDynamicPart(g_gpuTime.staticPart, utils::toU32String(timer.gpuTime));
      }
      m_textContainer.setRowDynamicPart(g_sceneObjects.staticPart, utils::toU32String(m_scene.entityCount()));

      const auto& resources = m_renderer.gpuBuffersManager();

      const auto cpu = core::getProcessMemoryInfo();
      m_textContainer.setRowDynamicPart(g_cpuRam.staticPart, formatBytes(cpu.privateBytes));

      const auto gpu = resources.gpuMemoryInfo();
      m_textContainer.setRowDynamicPart(g_gpuVram.staticPart, formatBudget(gpu.localUsageBytes, gpu.localBudgetBytes));

      const auto totalBuffers  = resources.bufferMemoryBytes();
      const auto transientBufs = resources.transientBufferMemoryBytes();
      const auto rtBytes       = resources.renderTargetMemoryBytes();
      const auto texBytes      = resources.textureMemoryBytes();

      auto engineLine = formatBytes(totalBuffers + rtBytes + texBytes);
      engineLine += U" (Buffers ";
      engineLine += formatBytes(totalBuffers);
      engineLine += U", Transient ";
      engineLine += formatBytes(transientBufs);
      engineLine += U", RT ";
      engineLine += formatBytes(rtBytes);
      engineLine += U", Tex ";
      engineLine += formatBytes(texBytes);
      engineLine += U")";
      m_textContainer.setRowDynamicPart(g_gpuEngineVram.staticPart, engineLine);

      auto resourcesLine = utils::toU32String(resources.meshCount());
      resourcesLine += U" Meshes / ";
      resourcesLine += utils::toU32String(resources.materialCount());
      resourcesLine += U" Materials / ";
      resourcesLine += utils::toU32String(resources.textureCount());
      resourcesLine += U" Textures";
      m_textContainer.setRowDynamicPart(g_resources.staticPart, resourcesLine);

      if (resources.gpuCountersValid())
      {
        const auto& counters = resources.gpuCounters();
        auto statsLine       = utils::toU32String(counters.visibleInstances);
        statsLine += U" Inst / ";
        statsLine += utils::toU32String(counters.visibleMeshlets);
        statsLine += U" Meshlets / ";
        statsLine += utils::toU32String(counters.triangles);
        statsLine += U" Tris / ";
        statsLine += utils::toU32String(counters.meshletCandidates);
        statsLine += U" Cand";
        m_textContainer.setRowDynamicPart(g_gpuStats.staticPart, statsLine);
      }

      if (m_renderer.passTimesValid())
      {
        const auto& names = m_renderer.passNames();
        const auto& times = m_renderer.passTimesMs();

        FU32String passesLine;
        const auto count = std::min(names.size(), times.size());
        for (size_t i = 0; i < count; ++i)
        {
          if (i > 0)
            passesLine += U"  ";
          passesLine += asciiToU32(names[i]);
          passesLine += U" ";
          auto timeStr = utils::toU32String(times[i], std::chars_format::fixed, 2);
          passesLine += timeStr;
        }
        m_textContainer.setRowDynamicPart(g_passTimes.staticPart, passesLine);
      }

      FU32String modeLine;
      switch (renderMode)
      {
        case RENDER_MODE_LIT:
          modeLine = U"1 (Lit)";
          break;
        case RENDER_MODE_MESHLET_COLOR:
          modeLine = U"2 (Meshlets)";
          break;
        case RENDER_MODE_WIREFRAME:
          modeLine = U"3 (Wireframe)";
          break;
        default:
          modeLine = U"?";
          break;
      }
      m_textContainer.setRowDynamicPart(g_renderMode.staticPart, modeLine);

      return m_textContainer.debugText();
    }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    const ecs::CScene& m_scene;
    const gfx::CRenderer& m_renderer;
  };
}