module;
#include <optional>
#include <Shared/SharedRenderTypes.h>
export module Engine.Runtime.Debug.InfoBuilder;

import Engine.Runtime.Debug.Container;
import Engine.Runtime.Debug.InfoRows;

import Engine.Runtime.Assets.Font.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.RenderTypes;


namespace debug
{
  // TODO: Use pool allocators including in all nested classes
  // TODO: Compare numeric values before converting them to strings.
  // TODO: Prepare debug information for Debug mode and ReleaseWithDebugInfo.
  // TODO: Replace all lines with U32 to char.
  export class CDebugInfoBuilder
  {
  public:
    explicit CDebugInfoBuilder(
        const asset::CFontManager& fm,
        const core::DebugInfoData& info);

    FVector<core::CharacterRenderPayload> debugText(const core::DebugInfoData& info, std::optional<TimerResult> oTimer, uint32 renderMode);

    Vec4 debugPanelRect() const noexcept { return m_textContainer.panelRect(); }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    FVector<FU32String> m_passRowLabels;
  };
}