export module Engine.Runtime.Debug.InfoBuilder;
import :Container;

import Engine.Runtime.Text.Layout;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Graphics.Engine;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.Logger;
import Engine.Foundation.TextTypes;

import <optional>;

namespace debug
{
  CDebugRawString g_fps{U"FPS: ", U"90"};
  CDebugRawString g_mspf{U"MSPF: ", U"6.044"};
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
    explicit CDebugInfoBuilder(const asset::CFontManager& fm, const ecs::CScene& scene, const gfx::CGraphicsEngine& gfx)
      : m_fontManager{fm},
        m_scene{scene},
        m_gfx{gfx}
    {
      FVector<CDebugRawString> strings{
          g_fps,
          g_mspf,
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

    FVector<core::CharacterRenderInfo> debugText(std::optional<int32> oFps)
    {
      if (oFps.has_value())
      {
        const auto fps = oFps.value();
        m_textContainer.setRowDynamicPart(g_fps.staticPart, utils::toU32String(fps));
        const auto mspf = (fps > 0) ? (1000.0 / fps) : 0.0;
        m_textContainer.setRowDynamicPart(g_mspf.staticPart, utils::toU32String(mspf));
      }
      m_textContainer.setRowDynamicPart(g_sceneObjects.staticPart, utils::toU32String(m_scene.entityCount()));
      
      return m_textContainer.debugText();
    }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    const ecs::CScene& m_scene;
    const gfx::CGraphicsEngine& m_gfx;
  };
}