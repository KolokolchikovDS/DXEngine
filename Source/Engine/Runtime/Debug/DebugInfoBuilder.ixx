export module Engine.Runtime.Debug.InfoBuilder;
import :Container;

import Engine.Runtime.Text.Layout;
import Engine.Foundation.TextTypes;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Gameplay.Scene;

import  Engine.Graphics.Engine;

import Engine.Foundation.CoreTypes;

import <optional>;

namespace debug
{
  export class CDebugInfoBuilder
  {
  public:
    explicit CDebugInfoBuilder(const asset::CFontManager& fm, const gameplay::CScene& scene, const gfx::CGraphicsEngine& gfx)
      : m_fontManager{fm},
        m_scene{scene},
        m_gfx{gfx}
    {
      FVector<CDebugRawString> strings{
          CDebugRawString{U"FPS:", U"90"},
          CDebugRawString{U"MSPF:", U"6.044"},
          CDebugRawString{U"Vertex Count:", U"50'000"},
          CDebugRawString{U"Primitives Count:", U"15'547"}
      };

      text::STextLayoutOptions opt;
      opt.fontSize      = 22.0f;
      opt.startPosition = {100.0f, 100.0f};

      m_textContainer.initDebugInfo(strings, opt, m_fontManager.fontData(asset::c_testFontName));
    }

    FVector<core::SCharacterRenderInfo> getDebugText(std::optional<int32> oFps) const
    {
      // if (oFps.has_value())
      // {
      //   const auto fps  = oFps.value();
      //   const auto mspf = (fps > 0) ? (1000.0 / fps) : 0.0;
      // }

      return m_textContainer.debugText();
    }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    const gameplay::CScene& m_scene;
    const gfx::CGraphicsEngine& m_gfx;
  };
}