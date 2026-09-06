module;
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
#include <optional>
module Engine.App.DebugOverlay;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.InputConstants;

import Engine.Runtime.Debug.InfoBuilder;
import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Input.System;
import Engine.Runtime.Text.Layout;

import <span>;

app::CDebugOverlay::CDebugOverlay(const asset::CFontManager& fontManager, const core::DebugInfoData& initialInfo)
  : m_debugInfo{fontManager, initialInfo}
{
}

void app::CDebugOverlay::handleInput(const input::CInputSystem& input)
{
  if (m_debugToggle.poll(input.keyboardAction(c_toggleDebug)->isTriggered()))
    m_showDebugInfo = !m_showDebugInfo;
  if (m_textTestToggle.poll(input.keyboardAction(c_toggleTextTest)->isTriggered()))
    m_showTextTest = !m_showTextTest;
}

void app::CDebugOverlay::ensureTextTestReady(const asset::CAssetManager& assets)
{
  if (m_showTextTest && !m_textTestReady)
  {
    buildTextTest(assets);
    m_textTestReady = true;
  }
}

app::OverlayContent app::CDebugOverlay::compose(const core::DebugInfoData& info, std::optional<TimerResult> oTimerResult, uint32 renderMode)
{
  OverlayContent content;
  content.characters = m_showDebugInfo ? m_debugInfo.debugText(info, oTimerResult, renderMode) : FVector<core::CharacterRenderPayload>{};
  content.panelRect  = m_showDebugInfo ? m_debugInfo.debugPanelRect() : Vec4{};

  if (m_showTextTest)
  {
    content.characters.append_range(m_textTestGlyphs);

    if (m_showDebugInfo)
    {
      const float left   = std::min(content.panelRect.x(), m_textTestRect.x());
      const float top    = std::min(content.panelRect.y(), m_textTestRect.y());
      const float right  = std::max(content.panelRect.x() + content.panelRect.z(), m_textTestRect.x() + m_textTestRect.z());
      const float bottom = std::max(content.panelRect.y() + content.panelRect.w(), m_textTestRect.y() + m_textTestRect.w());
      content.panelRect  = Vec4{left, top, right - left, bottom - top};
    }
    else
    {
      content.panelRect = m_textTestRect;
    }
  }

  return content;
}

void app::CDebugOverlay::buildTextTest(const asset::CAssetManager& assets)
{
  const auto loadedNames = assets.fontManager().loadedFontNames();

  FVector<const core::FontData*> fontChain;
  fontChain.reserve(loadedNames.size());
  const auto& defaultFont = assets.fontData(asset::c_defaultFont);
  fontChain.push_back(&defaultFont);
  for (const auto& name : loadedNames)
  {
    const auto* font = &assets.fontData(name);
    if (std::ranges::find(fontChain, font) == fontChain.end())
      fontChain.push_back(font);
  }

  FVector<TestLine> lines;
  lines.reserve(fontChain.size() * 2 + 4);

  auto appendU32Text = [](FU32String& target, FStringView source)
  {
    for (const char character : source)
      target.push_back(static_cast<char32_t>(static_cast<unsigned char>(character)));
  };

  lines.push_back(TestLine{U" ", 20.0f, &defaultFont});
  FU32String header = U"Text test — fonts: ";
  for (size_t idx = 0; idx < fontChain.size(); ++idx)
  {
    if (idx > 0)
      header += U", ";
    appendU32Text(header, fontChain[idx]->name);
  }
  lines.push_back(TestLine{std::move(header), 20.0f, &defaultFont});

  for (const auto* font : fontChain)
  {
    FU32String nameLine = U"== ";
    appendU32Text(nameLine, font->name);
    nameLine += U" ==";
    lines.push_back(TestLine{std::move(nameLine), 36.0f, font});

    lines.push_back(TestLine{U"ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz 0123456789 @ ", 48.0f, font});
  }

  FU32String stats = U"Stats: ";
  utils::appendU32String(stats, static_cast<size_t>(fontChain.size()));
  stats += U" fonts";
  lines.push_back(TestLine{std::move(stats), 20.0f, &defaultFont});

  m_textTestGlyphs.clear();

  const float startX = TEXT_TEST_START_X;
  float cursorY      = TEXT_TEST_START_Y;
  float maxLineWidth = 0.0f;

  FVector<const core::FontData*> lineChain;
  for (const auto& line : lines)
  {
    lineChain.clear();
    lineChain.reserve(fontChain.size());
    lineChain.push_back(line.font);
    for (const auto* font : fontChain)
      if (font != line.font)
        lineChain.push_back(font);

    text::TextLayoutOptions opts;
    opts.startPosition = {startX, cursorY};
    opts.fontSize      = line.fontSize;
    opts.spaceOffset   = DEBUG_TEXT_SPACE_OFFSET;

    auto bakedLine = text::bakeLine(line.text, std::span<const core::FontData*>{lineChain.data(), lineChain.size()}, opts);
    m_textTestGlyphs.append_range(std::move(bakedLine.glyphs));
    maxLineWidth = std::max(maxLineWidth, bakedLine.width);

    cursorY += line.fontSize * TEXT_TEST_LINE_SPACING;
  }

  m_textTestRect = Vec4{
      startX - TEXT_TEST_PADDING,
      TEXT_TEST_START_Y - TEXT_TEST_PADDING,
      maxLineWidth + 2.0f * TEXT_TEST_PADDING,
      (cursorY - TEXT_TEST_START_Y) + 2.0f * TEXT_TEST_PADDING};
}