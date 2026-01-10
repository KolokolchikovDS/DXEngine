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
    }

    const FVector<core::SCharacterRenderInfo>& getDebugText(std::optional<int32> oFps) const
    {
      if (oFps.has_value())
      {
        const auto fps  = oFps.value();
        const auto mspf = (fps > 0) ? (1000.0 / fps) : 0.0;
      }

      FVector<FU32String> info{
          {U"FPS: 90"},
          {U"MSPF: 6.044"},
          {U"Vertex Count: 50'000"},
          {U"Primitives Count: 15'547"},
          {U" "},
          {U"SCENE INFO"}
      };

      text::STextLayoutOptions opt;
      opt.fontSize      = 22.0f;
      opt.startPosition = {100.0f, 100.0f};
      return text::bakeLine(info, m_fontManager.fontData(asset::c_testFontName), opt);
    }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    const gameplay::CScene& m_scene;
    const gfx::CGraphicsEngine& m_gfx;
  };
}