module;
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
export module Engine.App.LoadingScreen;

import Engine.Runtime.Debug.Container;
import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Text.Layout;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.TextUtils;
import Engine.Foundation.StringUtils;


export namespace app
{
  export struct LoadingScreenContent
  {
    FVector<core::CharacterRenderPayload> characters;
    Vec4 panelRect{};
  };

  // Progress screen shown while CAssetManager loads a scene in the background. The single screen space
  // rectangle the text pass can draw doubles as the progress bar; the engine keeps its own clear as the
  // background.
  export class CLoadingScreen
  {
  public:
    explicit CLoadingScreen(const core::FontData& font);

    LoadingScreenContent compose(const asset::SLoadProgress& progress, FStringView sceneName, double elapsedMs);

  private:
    static constexpr size_t c_rowScene = 0;
    static constexpr size_t c_rowStage = 1;
    static constexpr size_t c_rowStats = 2;
    static constexpr size_t c_rowHint  = 3;

    void setRowText(size_t row, const FU32String& text);

    debug::CDebugInfoContainer m_container;
    FU32String m_rowText;
  };
}
