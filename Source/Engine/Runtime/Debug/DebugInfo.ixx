export module Engine.Runtime.Debug.Info;

import Engine.Runtime.Text.Layout;
import Engine.Foundation.TextTypes;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Gameplay.Scene;

import  Engine.Graphics.Engine;

import Engine.Foundation.CoreTypes;

namespace debug
{
  export class CDebugInfo
  {
  public:
    explicit CDebugInfo(const asset::CFontManager& fm, const gameplay::CScene& scene, const gfx::CGraphicsEngine& gfx)
      : m_fontManager{fm},
        m_scene{scene},
        m_gfx{gfx}
    {
    }

    core::SBakedText getDebugText() const
    {
      FVector<FU32String> info{
          U"FPS: 90",
          U"MSPF: 6.044",
          U"Vertex Count - 50'000",
          U"Primitives Count - 15547"};

      core::STextLayoutOptions opt;
      opt.fontSize      = 24.0f;
      opt.textAreaSize  = {500.0f, 500.0f};
      opt.startPosition = {50.0f, 50.0f};
      opt.letterSpacing = 1.0f; 
      opt.pixelSnap = true;  

      return text::bakeText(info, m_fontManager.fontData(m_currentFont), opt);
    }

  private:
    FString m_currentFont = "Roboto-Regular";
    const asset::CFontManager& m_fontManager;
    const gameplay::CScene& m_scene;
    const gfx::CGraphicsEngine& m_gfx;
  };
}