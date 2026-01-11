export module Engine.Runtime.Debug.InfoBuilder;
import :Container;

import Engine.Runtime.Text.Layout;
import Engine.Foundation.TextTypes;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Gameplay.Scene;

import Engine.Graphics.Engine;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.Logger;

import <optional>;

namespace debug
{
  // TODO: Use pool allocators including in all nested classes
  // TODO: Compare numeric values before converting them to strings.
  // TODO: Prepare debug information for Debug mode and ReleaseWithDebugInfo.
  // TODO: need to use a more reliable way of setting data than indexing.
  export class CDebugInfoBuilder
  {
  public:
    explicit CDebugInfoBuilder(const asset::CFontManager& fm, const gameplay::CScene& scene, const gfx::CGraphicsEngine& gfx)
      : m_fontManager{fm},
        m_scene{scene},
        m_gfx{gfx}
    {
      FVector<CDebugRawString> strings{
          CDebugRawString{U"FPS: ", U"90"},
          CDebugRawString{U"MSPF: ", U"6.044"},
          CDebugRawString{U"", U""},
          CDebugRawString{U"Scene Objects: ", U"50'000"},
      };

      text::STextLayoutOptions opt;
      opt.fontSize      = 22.0f;
      opt.startPosition = {100.0f, 100.0f};
      opt.staticPartWidth = 200.0f;
      m_textContainer.initDebugInfo(strings, opt, m_fontManager.fontData(asset::c_testFontName));
    }

    FVector<core::SCharacterRenderInfo> debugText(std::optional<int32> oFps)
    {
      if (oFps.has_value())
      {
        const auto fps = oFps.value();
        m_textContainer.setRowDynamicPart(0, utils::toU32String(fps));
        const auto mspf = (fps > 0) ? (1000.0 / fps) : 0.0;
        m_textContainer.setRowDynamicPart(1, utils::toU32String(mspf));
      }

      m_textContainer.setRowDynamicPart(3, utils::toU32String(m_scene.gameObjectsCount()));
      
      
      return m_textContainer.debugText();
    }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    const gameplay::CScene& m_scene;
    const gfx::CGraphicsEngine& m_gfx;
  };
}