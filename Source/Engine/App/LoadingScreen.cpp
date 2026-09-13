module;
#include <Shared/SharedRenderTypes.h>
#include <algorithm>

module Engine.App.LoadingScreen;

import Engine.Runtime.Debug.Container;
import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Text.Layout;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.TextUtils;
import Engine.Foundation.StringUtils;


namespace
{
  constexpr float c_textLeft  = 40.0f;
  constexpr float c_textTop   = 140.0f;
  constexpr float c_fontSize  = 20.0f;

  // The loading screen rect doubles as the progress bar; it sits below the text rows.
  constexpr float c_barLeft   = 40.0f;
  constexpr float c_barTop    = 244.0f;
  constexpr float c_barWidth  = 560.0f;
  constexpr float c_barHeight = 18.0f;

  void appendPercent(FU32String& text, float fraction)
  {
    utils::appendU32String(text, static_cast<double>(fraction) * 100.0, std::chars_format::fixed, 0);
    text += U"%";
  }
}

app::CLoadingScreen::CLoadingScreen(const core::FontData& font)
{
  FVector<debug::CDebugRawString> rows;
  rows.reserve(4);
  rows.push_back(debug::CDebugRawString{U"scene: ", U""});
  rows.push_back(debug::CDebugRawString{U"stage: ", U""});
  rows.push_back(debug::CDebugRawString{U"stats: ", U""});
  rows.push_back(debug::CDebugRawString{U"hint: ", U""});

  text::TextLayoutOptions options;
  options.startPosition   = Vec2{c_textLeft, c_textTop};
  options.fontSize        = c_fontSize;
  options.staticPartWidth = 100.0f;
  m_container.initDebugInfo(rows, options, font);
}

void app::CLoadingScreen::setRowText(size_t row, const FU32String& text)
{
  m_container.setRowDynamicPart(row, std::basic_string_view<char32_t>{text});
}

app::LoadingScreenContent app::CLoadingScreen::compose(
    const asset::SLoadProgress& progress,
    FStringView sceneName,
    double elapsedMs)
{
  const bool active = progress.stage != asset::ELoadStage::Failed && progress.stage != asset::ELoadStage::Cancelled;

  m_rowText.clear();
  text::appendU32Ascii(m_rowText, active ? "loading: " : (progress.stage == asset::ELoadStage::Failed ? "failed: " : "cancelled: "));
  text::appendU32Ascii(m_rowText, sceneName);
  setRowText(c_rowScene, m_rowText);

  m_rowText.clear();
  switch (progress.stage)
  {
    case asset::ELoadStage::None:
      m_rowText += U"waiting for the scene";
      break;
    case asset::ELoadStage::Parse:
      m_rowText += U"reading and parsing glTF";
      break;
    case asset::ELoadStage::Meshlets:
      m_rowText += U"building meshlets and LODs";
      break;
    case asset::ELoadStage::Textures:
      m_rowText += U"decoding textures ";
      utils::appendU32String(m_rowText, progress.stageDone);
      m_rowText += U" / ";
      utils::appendU32String(m_rowText, progress.stageTotal);
      break;
    case asset::ELoadStage::Publish:
      m_rowText += U"uploading to the GPU ";
      text::appendU32Bytes(m_rowText, progress.stageDone);
      m_rowText += U" / ";
      text::appendU32Bytes(m_rowText, progress.stageTotal);
      break;
    case asset::ELoadStage::Done:
      m_rowText += U"ready";
      break;
    case asset::ELoadStage::Failed:
      m_rowText += U"load failed, see the log";
      break;
    case asset::ELoadStage::Cancelled:
      m_rowText += U"load cancelled";
      break;
  }
  setRowText(c_rowStage, m_rowText);

  m_rowText.clear();
  utils::appendU32String(m_rowText, elapsedMs / 1000.0, std::chars_format::fixed, 1);
  m_rowText += U" s elapsed, ";
  appendPercent(m_rowText, progress.fraction);
  setRowText(c_rowStats, m_rowText);

  m_rowText.clear();
  m_rowText += active ? U"Esc - cancel load" : U"see the log for details";
  setRowText(c_rowHint, m_rowText);

  LoadingScreenContent content;
  content.characters = m_container.debugText();
  content.panelRect  = Vec4{
      c_barLeft,
      c_barTop,
      c_barWidth * std::clamp(progress.fraction, 0.0f, 1.0f),
      c_barHeight};
  return content;
}
