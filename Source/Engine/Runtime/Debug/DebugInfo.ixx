export module Engine.Runtime.Debug.Info;

import Engine.Runtime.Text.Layout;
import Engine.Runtime.Assets.Font.Manager;

import Engine.Foundation.CoreTypes;

namespace debug
{
  class CDebugInfo
  {
  public:
    explicit CDebugInfo(const asset::CFontManager& fm)
      : m_fontManager{fm}
    {
    }
    
    text::SBakedText getRenderText()
    {
      FVector<FU32String> info{
          U"FPS: 90",
          U"MSPF: 6.044",
          U"Vertex Count - 50'000",
          U"Primitives Count - 15547"};

      text::STextLayoutOptions opt;
      opt.fontSize = 64.0f;
      opt.textAreaSize = {500.0f, 500.0f};
      opt.startPosition = {50.0f, 50.0f};

      return text::bakeText(info, m_fontManager.fontData(m_currentFont), opt);
    }

  private:
    FString m_currentFont = "Roboto-Regular";
    const asset::CFontManager& m_fontManager;
  };
}