module;
#include <Shared/SharedRenderTypes.h>
#include <optional>
export module Engine.App.DebugOverlay;

import Engine.App.ToggleButton;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.InputConstants;

import Engine.Runtime.Debug.InfoBuilder;
import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Input.System;

import <span>;

export namespace app
{
  export struct OverlayContent
  {
    FVector<core::CharacterRenderPayload> characters;
    Vec4 panelRect{};
  };

  export class CDebugOverlay
  {
  public:
    explicit CDebugOverlay(const asset::CFontManager& fontManager, const core::DebugInfoData& initialInfo);

    void handleInput(const input::CInputSystem& input);

    void ensureTextTestReady(const asset::CAssetManager& assets);

    OverlayContent compose(const core::DebugInfoData& info, std::optional<TimerResult> oTimerResult, uint32 renderMode);

    bool visible() const noexcept { return m_showDebugInfo; }

  private:
    struct TestLine
    {
      FU32String text;
      float fontSize;
      const core::FontData* font;
    };

    void buildTextTest(const asset::CAssetManager& assets);

    debug::CDebugInfoBuilder m_debugInfo;
    CToggleButton m_debugToggle;
    CToggleButton m_textTestToggle;
    bool m_showDebugInfo = false;
    bool m_showTextTest  = false;
    bool m_textTestReady = false;
    FVector<core::CharacterRenderPayload> m_textTestGlyphs;
    Vec4 m_textTestRect{};
  };
}