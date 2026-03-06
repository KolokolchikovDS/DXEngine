export module Engine.Runtime.Debug.InfoBuilder;
import :Container;

import Engine.Runtime.Text.Layout;
import Engine.Foundation.TextTypes;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Graphics.Engine;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.Logger;

import <optional>;

namespace debug
{
  CDebugRawString g_fps{U"FPS: ", U"90"};
  CDebugRawString g_mspf{U"MSPF: ", U"6.044"};
  CDebugRawString g_space0{U"", U""};
  CDebugRawString g_sceneObjects{U"Scene Objects: ", U"50'000"};
  CDebugRawString g_space1{U"", U""};
  CDebugRawString g_pipelineStats{U"Pipeline Stats:", U""};
  CDebugRawString g_iaVert{U"IAVertices", U"0"};
  CDebugRawString g_iaPrim{U"IAPrimitives", U"0"};
  CDebugRawString g_vsInvocations{U"VSInvocations", U"0"};
  CDebugRawString g_cInvoctaions{U"CInvocations", U"0"};
  CDebugRawString g_cPrimitives{U"CPrimitives", U"0"};
  CDebugRawString g_psInvocations{U"PSInvocations", U"0"};
  CDebugRawString g_csInvocations{U"CSInvocations", U"0"};
  CDebugRawString g_asInvocations{U"ASInvocations", U"0"};
  CDebugRawString g_msInvocations{U"MSInvocations", U"0"};
  CDebugRawString g_msPrim{U"MSPrimitives", U"0"};


  // TODO: Use pool allocators including in all nested classes
  // TODO: Compare numeric values before converting them to strings.
  // TODO: Prepare debug information for Debug mode and ReleaseWithDebugInfo.
  // TODO: Replace all lines with U32 to char.
  export class CDebugInfoBuilder
  {
  public:
    explicit CDebugInfoBuilder(const asset::CFontManager& fm, const gameplay::CEcsScene& scene, const gfx::CGraphicsEngine& gfx)
      : m_fontManager{fm},
        m_scene{scene},
        m_gfx{gfx}
    {
      FVector<CDebugRawString> strings{
          g_fps,
          g_mspf,
          g_space0,
          g_sceneObjects,
          g_space1,
          g_pipelineStats,
          g_iaVert,
          g_iaPrim,
          g_vsInvocations,
          g_cInvoctaions,
          g_cPrimitives,
          g_psInvocations,
          g_csInvocations,
          g_asInvocations,
          g_msInvocations,
          g_msPrim
      };

      text::STextLayoutOptions opt;
      opt.fontSize        = 22.0f;
      opt.startPosition   = {100.0f, 100.0f};
      opt.staticPartWidth = 200.0f;
      opt.spaceOffset     = 0.3f;
      m_textContainer.initDebugInfo(strings, opt, m_fontManager.fontData(asset::c_testFontName));
    }

    FVector<core::SCharacterRenderInfo> debugText(std::optional<int32> oFps)
    {
      const auto& pipeStats = m_gfx.gfxStats();
      if (oFps.has_value())
      {
        const auto fps = oFps.value();
        m_textContainer.setRowDynamicPart(g_fps.staticPart, utils::toU32String(fps));
        const auto mspf = (fps > 0) ? (1000.0 / fps) : 0.0;
        m_textContainer.setRowDynamicPart(g_mspf.staticPart, utils::toU32String(mspf));
      }
      m_textContainer.setRowDynamicPart(g_sceneObjects.staticPart, utils::toU32String(m_scene.entityCount()));

      m_textContainer.setRowDynamicPart(g_iaVert.staticPart, utils::toU32String(pipeStats.IAVertices));
      m_textContainer.setRowDynamicPart(g_iaPrim.staticPart, utils::toU32String(pipeStats.IAPrimitives));
      m_textContainer.setRowDynamicPart(g_vsInvocations.staticPart, utils::toU32String(pipeStats.VSInvocations));
      m_textContainer.setRowDynamicPart(g_cInvoctaions.staticPart, utils::toU32String(pipeStats.CInvocations));
      m_textContainer.setRowDynamicPart(g_cPrimitives.staticPart, utils::toU32String(pipeStats.CPrimitives));
      m_textContainer.setRowDynamicPart(g_psInvocations.staticPart, utils::toU32String(pipeStats.PSInvocations));
      m_textContainer.setRowDynamicPart(g_csInvocations.staticPart, utils::toU32String(pipeStats.CSInvocations));
      m_textContainer.setRowDynamicPart(g_asInvocations.staticPart, utils::toU32String(pipeStats.ASInvocations));
      m_textContainer.setRowDynamicPart(g_msInvocations.staticPart, utils::toU32String(pipeStats.MSInvocations));
      m_textContainer.setRowDynamicPart(g_msPrim.staticPart, utils::toU32String(pipeStats.MSPrimitives));

      return m_textContainer.debugText();
    }

  private:
    CDebugInfoContainer m_textContainer;
    const asset::CFontManager& m_fontManager;
    const gameplay::CEcsScene& m_scene;
    const gfx::CGraphicsEngine& m_gfx;
  };
}