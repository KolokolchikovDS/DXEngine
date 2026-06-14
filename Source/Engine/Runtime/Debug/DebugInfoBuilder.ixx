module;
#include <optional>
export module Engine.Runtime.Debug.InfoBuilder;
import Engine.Runtime.Debug.Container;

import Engine.Runtime.Text.Layout;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.Logger;
import Engine.Foundation.TextTypes;


namespace debug
{
  CDebugRawString g_fps{U"FPS: ", U"90"};
  CDebugRawString g_mspf{U"MSPF: ", U"6.044"};
  CDebugRawString g_cpuTime{U"CPU: ", U"6.044"};
  CDebugRawString g_gpuTime{U"GPU: ", U"6.044"};
  CDebugRawString g_space0{U"", U""};
  CDebugRawString g_sceneObjects{U"Scene Objects: ", U"50'000"};
  CDebugRawString g_space1{U"", U""};


  // TODO: Use pool allocators including in all nested classes
  // TODO: Compare numeric values before converting them to strings.
  // TODO: Prepare debug information for Debug mode and ReleaseWithDebugInfo.
  // TODO: Replace all lines with U32 to char.
  export class CDebugInfoBuilder
  {
  public:
    explicit CDebugInfoBuilder(const asset::CFontManager& fm, const ecs::CScene& scene)
      : m_fontManager{fm},
        m_scene{scene}
    {
      FVector<CDebugRawString> strings{
          g_fps,
          g_mspf,
          g_cpuTime,
          g_gpuTime,
          g_space0,
          g_sceneObjects,
          g_space1,
      };

      text::STextLayoutOptions opt;
      opt.fontSize        = 22.0f;
      opt.startPosition   = {100.0f, 100.0f};
      opt.staticPartWidth = 200.0f;
      opt.spaceOffset     = 0.3f;
      m_textContainer.initDebugInfo(strings, opt, m_fontManager.fontData(asset::c_testFontName));
    }

    FVector<core::CharacterRenderPayload> debugText(std::optional<TimerResult> oTimer)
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

      return m_textContainer.debugText();
    }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    const ecs::CScene& m_scene;
  };
}