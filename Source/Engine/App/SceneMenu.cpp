module;
#include <Core/CheckMacros.h>
#include <utility>
module Engine.App.SceneMenu;

import Engine.Foundation.Logger;
import Engine.Foundation.StringUtils;
import Engine.Foundation.TextUtils;
import Engine.Runtime.Text.Layout;


namespace
{
  constexpr float c_textLeft    = 40.0f;
  constexpr float c_textTop     = 140.0f;
  constexpr float c_fontSize    = 20.0f;
  constexpr float c_staticWidth = 460.0f;
}

app::CSceneMenu::CSceneMenu(const core::FontData& font)
  : m_font{&font}
{
}

void app::CSceneMenu::setScenes(FVector<FString> scenes, FVector<FString> cached)
{
  CHECK_MSG(!m_initialized, "Scene menu scenes already set");

  m_scenes = std::move(scenes);

  FHashFlatSet<FString> cachedScenes;
  for (const auto& name : cached)
    cachedScenes.insert(name);

  // Счётчик кухни стоит в шапке: строк сцен в меню давно больше, чем влезает на экран, и метка
  // последней строки (например, bistro) уходит за нижний край.
  FU32String headerDynamic{U"  ("};
  text::appendU32Ascii(headerDynamic, utils::formatToFstring("{} of {} cooked", cachedScenes.size(), m_scenes.size()));
  headerDynamic += U")";

  FVector<debug::CDebugRawString> rows;
  rows.reserve(m_scenes.size() + 1);
  rows.push_back(debug::CDebugRawString{U"select scene:", std::move(headerDynamic)});
  for (const auto& scene : m_scenes)
  {
    FU32String name{U"  "};
    text::appendU32Ascii(name, scene);
    const bool isCached = cachedScenes.contains(scene);
    rows.push_back(debug::CDebugRawString{std::move(name), isCached ? U"   [cached]" : U""});
  }

  text::TextLayoutOptions options;
  options.startPosition   = Vec2{c_textLeft, c_textTop};
  options.fontSize        = c_fontSize;
  options.staticPartWidth = c_staticWidth;
  m_container.initDebugInfo(rows, options, *m_font);

  m_initialized = true;
  refreshMarkers();
}

void app::CSceneMenu::selectPreferred(FStringView preferred)
{
  CHECK_MSG(m_initialized, "Scene menu scenes not set");

  m_selected = 0;
  for (size_t idx = 0; idx < m_scenes.size(); ++idx)
  {
    if (m_scenes[idx] == preferred)
    {
      m_selected = idx;
      break;
    }
  }
  refreshMarkers();
}

void app::CSceneMenu::handleInput(const input::CInputSystem& input)
{
  if (m_scenes.empty())
    return;

  const auto* pUp      = input.keyboardAction(c_sceneMenuUp);
  const auto* pDown    = input.keyboardAction(c_sceneMenuDown);
  const auto* pConfirm = input.keyboardAction(c_sceneMenuConfirm);

  auto selected = m_selected;
  if (pUp && m_upToggle.poll(pUp->isTriggered()))
    selected = (selected + m_scenes.size() - 1) % m_scenes.size();
  if (pDown && m_downToggle.poll(pDown->isTriggered()))
    selected = (selected + 1) % m_scenes.size();
  if (pConfirm && m_confirmToggle.poll(pConfirm->isTriggered()))
    m_confirmPressed = true;

  if (selected != m_selected)
  {
    m_selected = selected;
    refreshMarkers();
  }
}

bool app::CSceneMenu::consumeConfirm()
{
  const bool pressed = m_confirmPressed;
  m_confirmPressed   = false;
  return pressed;
}

FStringView app::CSceneMenu::selected() const
{
  CHECK_MSG(!m_scenes.empty(), "Scene menu is empty");
  return m_scenes[m_selected];
}

app::SceneMenuContent app::CSceneMenu::compose() const
{
  SceneMenuContent content;
  content.characters = m_container.debugText();
  content.panelRect  = m_container.panelRect();
  return content;
}

void app::CSceneMenu::refreshMarkers()
{
  for (size_t idx = 0; idx < m_scenes.size(); ++idx)
  {
    FU32String marked{idx == m_selected ? U"> " : U"  "};
    text::appendU32Ascii(marked, m_scenes[idx]);
    m_container.setRowStaticPart(idx + 1, marked);
  }
}
