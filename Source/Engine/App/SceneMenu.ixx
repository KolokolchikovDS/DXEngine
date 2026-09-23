export module Engine.App.SceneMenu;

import Engine.App.ToggleButton;

import Engine.Runtime.Debug.Container;
import Engine.Runtime.Input.System;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.InputConstants;


export namespace app
{
  export struct SceneMenuContent
  {
    FVector<core::CharacterRenderPayload> characters;
    Vec4 panelRect{};
  };

  export class CSceneMenu
  {
  public:
    explicit CSceneMenu(const core::FontData& font);

    // `cached` - имена сцен, для которых на диске лежит закешированный контейнер: такие строки меню
    // помечаются, чтобы наличие кэша было видно до загрузки.
    void setScenes(FVector<FString> scenes, FVector<FString> cached);
    void selectPreferred(FStringView preferred);

    void handleInput(const input::CInputSystem& input);
    bool consumeConfirm();

    bool empty() const noexcept { return m_scenes.empty(); }
    FStringView selected() const;

    SceneMenuContent compose() const;

  private:
    void refreshMarkers();

    const core::FontData* m_font = nullptr;
    debug::CDebugInfoContainer m_container;
    FVector<FString> m_scenes;
    size_t m_selected      = 0;
    bool m_initialized    = false;
    bool m_confirmPressed = false;
    CToggleButton m_upToggle;
    CToggleButton m_downToggle;
    CToggleButton m_confirmToggle;
  };
}
