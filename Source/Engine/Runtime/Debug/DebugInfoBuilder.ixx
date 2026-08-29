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
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.ProcessMemory;


namespace debug
{
  // Headers
  CDebugRawString g_headerFrame{U"=== Frame Info ===", U""};
  CDebugRawString g_headerScene{U"=== Scene Info ===", U""};
  CDebugRawString g_headerMemory{U"=== Memory Info ===", U""};
  CDebugRawString g_headerResources{U"=== Resources Info ===", U""};
  CDebugRawString g_headerGpuStats{U"=== GPU Stats Info ===", U""};
  CDebugRawString g_headerGpuPasses{U"=== GPU Passes Info ===", U""};

  // Frame
  CDebugRawString g_fps{U"FPS: ", U""};
  CDebugRawString g_frameTime{U"Frame Time: ", U""};
  CDebugRawString g_cpuTime{U"CPU Time: ", U""};
  CDebugRawString g_gpuTime{U"GPU Time: ", U""};
  CDebugRawString g_space0{U"", U""};

  // Scene
  CDebugRawString g_sceneObjects{U"Scene Objects: ", U""};
  CDebugRawString g_renderMode{U"Render Mode: ", U""};
  CDebugRawString g_space1{U"", U""};

  // Memory
  CDebugRawString g_cpuRam{U"CPU RAM: ", U""};
  CDebugRawString g_gpuVram{U"VRAM (used / budget): ", U""};
  CDebugRawString g_engineVram{U"Engine VRAM: ", U""};
  CDebugRawString g_engineVramBuffers{U"  Buffers: ", U""};
  CDebugRawString g_engineVramTransient{U"  Transient: ", U""};
  CDebugRawString g_engineVramRt{U"  Render Targets: ", U""};
  CDebugRawString g_engineVramTex{U"  Textures: ", U""};
  CDebugRawString g_space2{U"", U""};

  // Resources
  CDebugRawString g_meshes{U"Meshes: ", U""};
  CDebugRawString g_materials{U"Materials: ", U""};
  CDebugRawString g_textures{U"Textures: ", U""};
  CDebugRawString g_space3{U"", U""};

  // GPU stats
  CDebugRawString g_visibleInstances{U"Visible Instances: ", U""};
  CDebugRawString g_visibleMeshlets{U"Visible Meshlets: ", U""};
  CDebugRawString g_triangles{U"Triangles Rendered: ", U""};
  CDebugRawString g_candidates{U"Meshlet Candidates: ", U""};
  CDebugRawString g_space4{U"", U""};

  // GPU passes (dynamic rows inserted after g_headerGpuPasses)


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

  FU32String splitCamelCase(FStringView name)
  {
    FU32String out;
    out.reserve(name.size() + 4);
    for (size_t i = 0; i < name.size(); ++i)
    {
      const char c = name[i];
      if (i > 0 && c >= 'A' && c <= 'Z' && !(name[i - 1] >= 'A' && name[i - 1] <= 'Z'))
        out += U' ';
      out += static_cast<char32_t>(static_cast<unsigned char>(c));
    }
    return out;
  }

  FU32String formatMs(double ms)
  {
    auto s = utils::toU32String(ms, std::chars_format::fixed, 2);
    s += U" ms";
    return s;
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
          g_meshes,
          g_materials,
          g_textures,
          g_space3,
          g_headerGpuStats,
          g_visibleInstances,
          g_visibleMeshlets,
          g_triangles,
          g_candidates,
          g_space4,
          g_headerGpuPasses,
      };

      m_passRowLabels.reserve(renderer.passNames().size());
      for (const auto& name : renderer.passNames())
      {
        auto label = splitCamelCase(name);
        label += U": ";
        m_passRowLabels.push_back(label);
        strings.push_back(CDebugRawString{label, U""});
      }

      text::STextLayoutOptions opt;
      opt.fontSize        = 15.0f;
      opt.startPosition   = {20.0f, 20.0f};
      opt.staticPartWidth = 200.0f;
      opt.spaceOffset     = 0.25f;
      m_textContainer.initDebugInfo(strings, opt, m_fontManager.fontData(asset::c_defaultFont));
    }

    FVector<core::CharacterRenderPayload> debugText(std::optional<TimerResult> oTimer, uint32 renderMode)
    {
      if (oTimer.has_value())
      {
        const auto timer = oTimer.value();
        m_textContainer.setRowDynamicPart(g_fps.staticPart, utils::toU32String(timer.fps));
        m_textContainer.setRowDynamicPart(g_frameTime.staticPart, formatMs(timer.mspf));
        m_textContainer.setRowDynamicPart(g_cpuTime.staticPart, formatMs(timer.cpuTime));
        m_textContainer.setRowDynamicPart(g_gpuTime.staticPart, formatMs(timer.gpuTime));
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

      m_textContainer.setRowDynamicPart(g_engineVram.staticPart, formatBytes(totalBuffers + rtBytes + texBytes));
      m_textContainer.setRowDynamicPart(g_engineVramBuffers.staticPart, formatBytes(totalBuffers));
      m_textContainer.setRowDynamicPart(g_engineVramTransient.staticPart, formatBytes(transientBufs));
      m_textContainer.setRowDynamicPart(g_engineVramRt.staticPart, formatBytes(rtBytes));
      m_textContainer.setRowDynamicPart(g_engineVramTex.staticPart, formatBytes(texBytes));

      m_textContainer.setRowDynamicPart(g_meshes.staticPart, utils::toU32String(resources.meshCount()));
      m_textContainer.setRowDynamicPart(g_materials.staticPart, utils::toU32String(resources.materialCount()));
      m_textContainer.setRowDynamicPart(g_textures.staticPart, utils::toU32String(resources.textureCount()));

      if (resources.gpuCountersValid())
      {
        const auto& counters = resources.gpuCounters();
        m_textContainer.setRowDynamicPart(g_visibleInstances.staticPart, utils::toU32String(counters.visibleInstances));
        m_textContainer.setRowDynamicPart(g_visibleMeshlets.staticPart, utils::toU32String(counters.visibleMeshlets));
        m_textContainer.setRowDynamicPart(g_triangles.staticPart, utils::toU32String(counters.triangles));
        m_textContainer.setRowDynamicPart(g_candidates.staticPart, utils::toU32String(counters.meshletCandidates));
      }

      if (m_renderer.passTimesValid())
      {
        const auto& times = m_renderer.passTimesMs();
        const auto count  = std::min(times.size(), m_passRowLabels.size());
        for (size_t i = 0; i < count; ++i)
          m_textContainer.setRowDynamicPart(m_passRowLabels[i], formatMs(times[i]));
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
    const ecs::CScene& m_scene;
    const gfx::CRenderer& m_renderer;
    FVector<FU32String> m_passRowLabels;
  };
}