module;
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
#include <charconv>
#include <optional>
module Engine.Runtime.Debug.InfoBuilder;

import Engine.Runtime.Debug.Container;
import Engine.Runtime.Debug.InfoRows;

import Engine.Runtime.Text.Layout;
import Engine.Runtime.Assets.Font.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.TextUtils;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.ProcessMemory;
import Engine.Foundation.RenderTypes;

namespace debug
{
  namespace
  {
    FU32String splitCamelCase(FStringView name)
    {
      FU32String out;
      out.reserve(name.size() + 4);
      for (size_t idx = 0; idx < name.size(); ++idx)
      {
        const char character = name[idx];
        if (idx > 0 && character >= 'A' && character <= 'Z' && !(name[idx - 1] >= 'A' && name[idx - 1] <= 'Z'))
          out += U' ';
        text::appendU32Ascii(out, name.substr(idx, 1));
      }
      return out;
    }
  }

  void CDebugInfoBuilder::setRowU32(size_t rowIndex, size_t value)
  {
    m_rowText.clear();
    utils::appendU32String(m_rowText, value);
    m_textContainer.setRowDynamicPart(rowIndex, m_rowText);
  }

  void CDebugInfoBuilder::setRowMs(size_t rowIndex, double ms)
  {
    m_rowText.clear();
    utils::appendU32String(m_rowText, ms, std::chars_format::fixed, 2);
    m_rowText += U" ms";
    m_textContainer.setRowDynamicPart(rowIndex, m_rowText);
  }

  void CDebugInfoBuilder::setRowVec3(size_t rowIndex, const Vec3& value)
  {
    m_rowText.clear();
    utils::appendU32String(m_rowText, static_cast<double>(value.x()), std::chars_format::fixed, 2);
    m_rowText += U", ";
    utils::appendU32String(m_rowText, static_cast<double>(value.y()), std::chars_format::fixed, 2);
    m_rowText += U", ";
    utils::appendU32String(m_rowText, static_cast<double>(value.z()), std::chars_format::fixed, 2);
    m_textContainer.setRowDynamicPart(rowIndex, m_rowText);
  }

  void CDebugInfoBuilder::setRowBytes(size_t rowIndex, uint64 bytes)
  {
    m_rowText.clear();
    text::appendU32Bytes(m_rowText, bytes);
    m_textContainer.setRowDynamicPart(rowIndex, m_rowText);
  }

  CDebugInfoBuilder::CDebugInfoBuilder(const asset::CFontManager& fm, const core::DebugInfoData& info) : m_fontManager{fm}
  {
    FVector<CDebugRawString> strings{
        g_headerFrame,
        g_fps,
        g_frameTime,
        g_cpuTime,
        g_gpuTime,
        g_waitTime,
        g_space0,
        g_headerScene,
        g_sceneObjects,
        g_cameraPosition,
        g_cameraRotation,
        g_renderMode,
        g_renderPath,
        g_upscaler,
        g_aoBackend,
        g_cloudShadow,
        g_space1,
        g_headerMemory,
        g_cpuRam,
        g_gpuVram,
        g_engineVram,
        g_engineVramBuffers,
        g_engineVramTransient,
        g_engineVramRt,
        g_engineVramTex,
        g_space2,
        g_headerResources,
        g_meshCount,
        g_materialCount,
        g_textureCount,
        g_space3,
        g_headerSceneTotals,
        g_totalInstances,
        g_totalMeshlets,
        g_totalTriangles,
        g_space4,
        g_headerCulled,
        g_culledInstances,
        g_culledMeshlets,
        g_culledTriangles,
        g_hzbOccluded,
        g_frustumCulled,
        g_subpixelCulled,
        g_hzbTested,
        g_space5,
        g_headerDrawn,
        g_drawnInstances,
        g_drawnMeshlets,
        g_drawnTriangles,
        g_space6,
        g_headerGpuPasses,
    };

    m_passRowLabels.reserve(info.passNames.size());
    for (const auto& name : info.passNames)
    {
      auto label = splitCamelCase(name);
      label += U": ";
      m_passRowLabels.push_back(label);
      strings.push_back(CDebugRawString{label, U""});
    }

    text::TextLayoutOptions opt;
    opt.fontSize        = DEBUG_TEXT_FONT_SIZE;
    opt.startPosition   = {DEBUG_TEXT_START_X, DEBUG_TEXT_START_Y};
    opt.staticPartWidth = DEBUG_TEXT_STATIC_PART_WIDTH;
    opt.spaceOffset     = DEBUG_TEXT_SPACE_OFFSET;
    m_textContainer.initDebugInfo(strings, opt, m_fontManager.fontData(asset::c_defaultFont));

    m_rowIndices.fps                 = m_textContainer.rowIndex(g_fps.staticPart);
    m_rowIndices.frameTime           = m_textContainer.rowIndex(g_frameTime.staticPart);
    m_rowIndices.cpuTime             = m_textContainer.rowIndex(g_cpuTime.staticPart);
    m_rowIndices.gpuTime             = m_textContainer.rowIndex(g_gpuTime.staticPart);
    m_rowIndices.waitTime            = m_textContainer.rowIndex(g_waitTime.staticPart);
    m_rowIndices.sceneObjects        = m_textContainer.rowIndex(g_sceneObjects.staticPart);
    m_rowIndices.cameraPosition      = m_textContainer.rowIndex(g_cameraPosition.staticPart);
    m_rowIndices.cameraRotation      = m_textContainer.rowIndex(g_cameraRotation.staticPart);
    m_rowIndices.cpuRam              = m_textContainer.rowIndex(g_cpuRam.staticPart);
    m_rowIndices.gpuVram             = m_textContainer.rowIndex(g_gpuVram.staticPart);
    m_rowIndices.engineVram          = m_textContainer.rowIndex(g_engineVram.staticPart);
    m_rowIndices.engineVramBuffers   = m_textContainer.rowIndex(g_engineVramBuffers.staticPart);
    m_rowIndices.engineVramTransient = m_textContainer.rowIndex(g_engineVramTransient.staticPart);
    m_rowIndices.engineVramRt        = m_textContainer.rowIndex(g_engineVramRt.staticPart);
    m_rowIndices.engineVramTex       = m_textContainer.rowIndex(g_engineVramTex.staticPart);
    m_rowIndices.meshCount           = m_textContainer.rowIndex(g_meshCount.staticPart);
    m_rowIndices.materialCount       = m_textContainer.rowIndex(g_materialCount.staticPart);
    m_rowIndices.textureCount        = m_textContainer.rowIndex(g_textureCount.staticPart);
    m_rowIndices.totalInstances      = m_textContainer.rowIndex(g_totalInstances.staticPart);
    m_rowIndices.totalMeshlets       = m_textContainer.rowIndex(g_totalMeshlets.staticPart);
    m_rowIndices.totalTriangles      = m_textContainer.rowIndex(g_totalTriangles.staticPart);
    m_rowIndices.culledInstances     = m_textContainer.rowIndex(g_culledInstances.staticPart);
    m_rowIndices.culledMeshlets      = m_textContainer.rowIndex(g_culledMeshlets.staticPart);
    m_rowIndices.culledTriangles     = m_textContainer.rowIndex(g_culledTriangles.staticPart);
    m_rowIndices.hzbOccluded         = m_textContainer.rowIndex(g_hzbOccluded.staticPart);
    m_rowIndices.frustumCulled       = m_textContainer.rowIndex(g_frustumCulled.staticPart);
    m_rowIndices.subpixelCulled      = m_textContainer.rowIndex(g_subpixelCulled.staticPart);
    m_rowIndices.hzbTested           = m_textContainer.rowIndex(g_hzbTested.staticPart);
    m_rowIndices.drawnInstances      = m_textContainer.rowIndex(g_drawnInstances.staticPart);
    m_rowIndices.drawnMeshlets       = m_textContainer.rowIndex(g_drawnMeshlets.staticPart);
    m_rowIndices.drawnTriangles      = m_textContainer.rowIndex(g_drawnTriangles.staticPart);
    m_rowIndices.renderMode          = m_textContainer.rowIndex(g_renderMode.staticPart);
    m_rowIndices.renderPath          = m_textContainer.rowIndex(g_renderPath.staticPart);
    m_rowIndices.upscaler           = m_textContainer.rowIndex(g_upscaler.staticPart);
    m_rowIndices.aoBackend          = m_textContainer.rowIndex(g_aoBackend.staticPart);
    m_rowIndices.cloudShadow        = m_textContainer.rowIndex(g_cloudShadow.staticPart);

    m_passRowIndices.reserve(m_passRowLabels.size());
    for (const auto& label : m_passRowLabels)
      m_passRowIndices.push_back(m_textContainer.rowIndex(label));
  }

  FVector<core::CharacterRenderPayload> CDebugInfoBuilder::debugText(
      const core::DebugInfoData& info,
      std::optional<TimerResult> oTimer,
      uint32 renderMode)
  {
    if (oTimer.has_value())
    {
      const auto timer = oTimer.value();
      setRowU32(m_rowIndices.fps, timer.fps);
      setRowMs(m_rowIndices.frameTime, timer.mspf);
      setRowMs(m_rowIndices.cpuTime, timer.cpuTime);
      setRowMs(m_rowIndices.gpuTime, timer.gpuTime);
      setRowMs(m_rowIndices.waitTime, timer.waitTime);
    }
    setRowU32(m_rowIndices.sceneObjects, info.entityCount);
    setRowVec3(m_rowIndices.cameraPosition, info.cameraPosition);
    setRowVec3(m_rowIndices.cameraRotation, info.cameraRotationDegrees);

    const auto cpu = core::getProcessMemoryInfo();
    setRowBytes(m_rowIndices.cpuRam, cpu.privateBytes);

    m_rowText.clear();
    text::appendU32MB(m_rowText, info.gpuLocalUsageBytes);
    m_rowText += U" MB / ";
    text::appendU32MB(m_rowText, info.gpuLocalBudgetBytes);
    m_rowText += U" MB";
    m_textContainer.setRowDynamicPart(m_rowIndices.gpuVram, m_rowText);

    setRowBytes(m_rowIndices.engineVram, info.bufferMemoryBytes + info.renderTargetMemoryBytes + info.textureMemoryBytes);
    setRowBytes(m_rowIndices.engineVramBuffers, info.geometryBufferMemoryBytes);
    setRowBytes(m_rowIndices.engineVramTransient, info.transientBufferMemoryBytes);
    setRowBytes(m_rowIndices.engineVramRt, info.renderTargetMemoryBytes);
    setRowBytes(m_rowIndices.engineVramTex, info.textureMemoryBytes);

    setRowU32(m_rowIndices.meshCount, info.meshCount);
    setRowU32(m_rowIndices.materialCount, info.materialCount);
    setRowU32(m_rowIndices.textureCount, info.textureCount);

    setRowU32(m_rowIndices.totalInstances, info.totalInstances);
    if (info.gpuCountersValid)
    {
      setRowU32(m_rowIndices.totalMeshlets, info.totalMeshlets);
      setRowU32(m_rowIndices.totalTriangles, info.totalTriangles);
      setRowU32(m_rowIndices.culledInstances, info.culledInstances);
      setRowU32(m_rowIndices.culledMeshlets, info.culledMeshlets);
      setRowU32(m_rowIndices.culledTriangles, info.culledTriangles);
      setRowU32(m_rowIndices.hzbOccluded, info.occludedMeshlets);
      setRowU32(m_rowIndices.frustumCulled, info.frustumCulledMeshlets);
      setRowU32(m_rowIndices.subpixelCulled, info.subpixelCulledMeshlets);
      setRowU32(m_rowIndices.hzbTested, info.hzbTestedMeshlets);
      setRowU32(m_rowIndices.drawnInstances, info.drawnInstances);
      setRowU32(m_rowIndices.drawnMeshlets, info.drawnMeshlets);
      setRowU32(m_rowIndices.drawnTriangles, info.drawnTriangles);
    }

    if (info.passTimesValid)
    {
      const auto count = std::min(info.passTimesMs.size(), m_passRowIndices.size());
      for (size_t idx = 0; idx < count; ++idx)
        setRowMs(m_passRowIndices[idx], info.passTimesMs[idx]);
    }

    m_rowText.clear();
    switch (renderMode)
    {
      case RENDER_MODE_LIT:
        m_rowText = U"1 - Day";
        break;
      case RENDER_MODE_NIGHT:
        m_rowText = U"2 - Night";
        break;
      case RENDER_MODE_MESHLET_COLOR:
        m_rowText = U"3 - Meshlet Colors";
        break;
      case RENDER_MODE_WIREFRAME:
        m_rowText = U"4 - Wireframe";
        break;
      case RENDER_MODE_NORMALS:
        m_rowText = U"5 - Normals";
        break;
      case RENDER_MODE_HZB_DEBUG:
        m_rowText = U"9 - HZB";
        break;
      case RENDER_MODE_MOTION_VECTORS:
        m_rowText = U"0 - Motion Vectors";
        break;
      case RENDER_MODE_SSAO:
        m_rowText = U"O - SSAO";
        break;
      case RENDER_MODE_NORMALS_RT:
        m_rowText = U"N - Normals RT";
        break;
      case RENDER_MODE_RT_DEBUG:
        m_rowText = U"R - Ray Tracing";
        break;
      case RENDER_MODE_GBUFFER_NORMAL:
        m_rowText = U"G - G-buffer normals";
        break;
      case RENDER_MODE_GBUFFER_UV:
        m_rowText = U"G - G-buffer UVs";
        break;
      case RENDER_MODE_GBUFFER_MATERIAL:
        m_rowText = U"G - G-buffer materials";
        break;
      case RENDER_MODE_RTDI:
        m_rowText = U"X - RtDi lighting";
        break;
      default:
        m_rowText = U"?";
        break;
    }
    m_textContainer.setRowDynamicPart(m_rowIndices.renderMode, m_rowText);

    m_rowText.clear();
    text::appendU32Ascii(m_rowText, info.renderPathName);
    m_textContainer.setRowDynamicPart(m_rowIndices.renderPath, m_rowText);

    m_rowText.clear();
    text::appendU32Ascii(m_rowText, info.upscalerName);
    m_textContainer.setRowDynamicPart(m_rowIndices.upscaler, m_rowText);

    m_rowText.clear();
    text::appendU32Ascii(m_rowText, info.aoBackendName);
    m_textContainer.setRowDynamicPart(m_rowIndices.aoBackend, m_rowText);

    m_rowText.clear();
    text::appendU32Ascii(m_rowText, info.cloudShadowName);
    m_textContainer.setRowDynamicPart(m_rowIndices.cloudShadow, m_rowText);

    return m_textContainer.debugText();
  }
}