module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <numeric>
module Engine.Graphics.SceneUploader;

import Engine.Foundation.Constants;
import Engine.Foundation.Logger;
import Engine.Graphics.Utils;

constexpr size_t c_instancedBatchReserve = 512;

// XeGTAO setup (External/XeGTAO, the only AO backend).
constexpr float c_xegtaoRadius                   = XEGTAO_RADIUS;
constexpr float c_xegtaoFalloffRange             = XEGTAO_FALLOFF_RANGE;
constexpr float c_xegtaoRadiusMultiplier         = XEGTAO_RADIUS_MULTIPLIER;
constexpr float c_xegtaoSampleDistributionPower  = XEGTAO_SAMPLE_DISTRIBUTION_POWER;
constexpr float c_xegtaoThinOccluderCompensation = XEGTAO_THIN_OCCLUDER_COMPENSATION;
constexpr float c_xegtaoFinalValuePower          = XEGTAO_FINAL_VALUE_POWER;
constexpr float c_xegtaoDepthMipSamplingOffset   = XEGTAO_DEPTH_MIP_SAMPLING_OFFSET;
constexpr float c_xegtaoDenoiseBlurBeta          = XEGTAO_DENOISE_BLUR_BETA;


namespace
{
  // One CSM cascade: view slice fitted in light space, texel-snapped.
  // Corners: frustum.corners[0..3] = near, [4..7] = far (see createFrustumData).
  void buildSunCascades(FrameData& frameData, const SunData& sun, const CameraData& camera, const Vec3& cameraPos)
  {
    frameData.sunCascadeCount = 0;
    frameData.shadowDistance  = SHADOW_DISTANCE;

    const Vec3 travel{sun.directionAndIntensity.x(), sun.directionAndIntensity.y(), sun.directionAndIntensity.z()};
    if (travel.length() < 1e-6f || sun.directionAndIntensity.w() <= 0.0f)
      return;

    const Vec3 forward = travel.normalize();
    const Vec3 worldUp{0.0f, 1.0f, 0.0f};
    const Vec3 up    = std::abs(forward.dot(worldUp)) > 0.99f ? Vec3{1.0f, 0.0f, 0.0f} : worldUp;
    const Vec3 right = up.crossSIMD(forward).normalize();
    const Vec3 basisUp = forward.crossSIMD(right).normalize();

    auto toVec3 = [](const Vec4& point) { return Vec3{point.x(), point.y(), point.z()}; };

    // Slice depths from frustum corner geometry (no matrix surgery on stored matrices).
    const Vec3 nearCenter = (toVec3(camera.frustum.corners[0]) + toVec3(camera.frustum.corners[1]) +
                             toVec3(camera.frustum.corners[2]) + toVec3(camera.frustum.corners[3])) /
        4.0f;
    const Vec3 farCenter = (toVec3(camera.frustum.corners[4]) + toVec3(camera.frustum.corners[5]) +
                            toVec3(camera.frustum.corners[6]) + toVec3(camera.frustum.corners[7])) /
        4.0f;
    const Vec3 viewDir    = (farCenter - nearCenter).normalize();
    const float frustumNear = (nearCenter - cameraPos).dot(viewDir);
    const float frustumFar  = (farCenter - cameraPos).dot(viewDir);
    if (frustumFar <= frustumNear)
      return;

    // Eye backed up along -forward so slice content stays in front of it.
    const Vec3 eye = cameraPos - forward * (SHADOW_KEEP_MARGIN + 100.0f);

    constexpr float tileScale = 0.5f; // 2x2 tiles of 1024 in the 2048 atlas (SUN_CASCADE_COUNT == 4)
    float prevSplit = SHADOW_CASCADE_START;
    for (uint32 cascade = 0; cascade < SUN_CASCADE_COUNT; ++cascade)
    {
      const float fraction = static_cast<float>(cascade + 1) / static_cast<float>(SUN_CASCADE_COUNT);
      const float logSplit = SHADOW_CASCADE_START * std::pow(SHADOW_DISTANCE / SHADOW_CASCADE_START, fraction);
      const float uniSplit = SHADOW_CASCADE_START + (SHADOW_DISTANCE - SHADOW_CASCADE_START) * fraction;
      const float split    = SHADOW_SPLIT_LAMBDA * logSplit + (1.0f - SHADOW_SPLIT_LAMBDA) * uniSplit;

      const float t0 = std::clamp((prevSplit - frustumNear) / (frustumFar - frustumNear), 0.0f, 1.0f);
      const float t1 = std::clamp((split - frustumNear) / (frustumFar - frustumNear), 0.0f, 1.0f);

      Vec3 sliceMin{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
      Vec3 sliceMax{std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest()};
      for (uint32 corner = 0; corner < 4; ++corner)
      {
        const Vec3 nearCorner = toVec3(camera.frustum.corners[corner]);
        const Vec3 farCorner  = toVec3(camera.frustum.corners[4 + corner]);
        for (uint32 end = 0; end < 2; ++end)
        {
          const float t       = (end == 0) ? t0 : t1;
          const Vec3 world    = nearCorner + (farCorner - nearCorner) * t;
          const Vec3 relative = world - eye;
          const Vec3 lightSpace{relative.dot(right), relative.dot(basisUp), relative.dot(forward)};
          sliceMin = Vec3{std::min(sliceMin.x(), lightSpace.x()), std::min(sliceMin.y(), lightSpace.y()), std::min(sliceMin.z(), lightSpace.z())};
          sliceMax = Vec3{std::max(sliceMax.x(), lightSpace.x()), std::max(sliceMax.y(), lightSpace.y()), std::max(sliceMax.z(), lightSpace.z())};
        }
      }

      // Snap the box to the texel grid (kills shimmer); size rounded up too.
      const float rawTexelWorld =
          std::max(sliceMax.x() - sliceMin.x(), sliceMax.y() - sliceMin.y()) / (SHADOW_MAP_SIZE * tileScale);

      auto& cascadeData = frameData.sunCascades[frameData.sunCascadeCount];
      const float col   = static_cast<float>(frameData.sunCascadeCount % 2);
      const float row   = static_cast<float>(frameData.sunCascadeCount / 2);
      cascadeData.atlasRect = Vec4{col * tileScale, row * tileScale, tileScale, tileScale};
      cascadeData.splitFar  = split;

      const bool degenerateBox = rawTexelWorld <= 1e-6f;
      if (!degenerateBox)
      {
        const float texelWorld = rawTexelWorld;
        const Vec3 snappedMin{std::floor(sliceMin.x() / texelWorld) * texelWorld, std::floor(sliceMin.y() / texelWorld) * texelWorld, sliceMin.z()};
        const Vec3 snappedMax{
            (std::floor(sliceMax.x() / texelWorld) + 1.0f) * texelWorld,
            (std::floor(sliceMax.y() / texelWorld) + 1.0f) * texelWorld,
            sliceMax.z()};

        const float boxWidth  = snappedMax.x() - snappedMin.x();
        const float boxHeight = snappedMax.y() - snappedMin.y();
        // Receivers define the box; casters live sun-side of it (along -forward),
        // so the near plane reaches back to catch them. Lateral bounds stay exact:
        // a directional shadow never leaves its (x, y). Far needs only a small pad
        // (anti-sun-side casters throw shadows away from the slice).
        const float boxNear = std::max(snappedMin.z() - SHADOW_CASTER_DEPTH, 0.5f);
        const float boxFar  = snappedMax.z() + SHADOW_DEPTH_PAD;

        if (boxWidth > 0.0f && boxHeight > 0.0f && boxFar > boxNear)
        {
          const Vec3 boxCenter{(snappedMin.x() + snappedMax.x()) / 2.0f, (snappedMin.y() + snappedMax.y()) / 2.0f, 0.0f};
          const Vec3 boxEye = eye + right * boxCenter.x() + basisUp * boxCenter.y();
          const Matrix viewRow  = math::createLookAtMatrix(boxEye, forward, basisUp);
          const Matrix projRow  = math::createOrthoLH(boxWidth, boxHeight, boxNear, boxFar);
          cascadeData.viewProj  = (viewRow * projRow).transpose();
          // Bias is subtracted from NORMALIZED depth in the shader, so the world-space
          // bias must be divided by the cascade depth range (this was the "no shadows"
          // bug: raw meters subtracted from 0..1 depth act as tens of meters).
          cascadeData.bias = (texelWorld * SHADOW_BIAS_TEXEL_SCALE + SHADOW_LOD_ERROR_BOUND * SHADOW_BIAS_LOD_SCALE) /
              std::max(boxFar - boxNear, 1e-3f);
          cascadeData.texelSize  = 1.0f / static_cast<float>(SHADOW_MAP_SIZE);
          cascadeData.texelWorld = texelWorld;

          ++frameData.sunCascadeCount;
          prevSplit = split;
          continue;
        }
      }

      // Degenerate slice (should not happen with a valid frustum): duplicate the
      // previous cascade so tile indices stay aligned with the render loop. The
      // first cascade falls back to an identity VP whose w <= 0 samples as lit.
      if (frameData.sunCascadeCount > 0)
      {
        cascadeData = frameData.sunCascades[frameData.sunCascadeCount - 1];
        cascadeData.atlasRect = Vec4{col * tileScale, row * tileScale, tileScale, tileScale};
        cascadeData.splitFar  = split;
      }
      ++frameData.sunCascadeCount;
      prevSplit = split;
    }
  }

  // Nearest-first local shadow casters into the atlas (v1: spots take 1 tile,
  // points take 2 for dual-paraboloid; the rest shine without shadows).
  void buildLocalShadows(FrameData& frameData, const FVector<LightData>& lights, const Vec3& cameraPos)
  {
    frameData.localShadowCasterCount = 0;

    constexpr float tilesPerRow = static_cast<float>(LOCAL_SHADOW_ATLAS_SIZE / LOCAL_SHADOW_TILE_SIZE);
    constexpr float tileScale   = static_cast<float>(LOCAL_SHADOW_TILE_SIZE) / static_cast<float>(LOCAL_SHADOW_ATLAS_SIZE);

    auto tileRect = [&](uint32 tile)
    {
      const float col = static_cast<float>(tile % static_cast<uint32>(tilesPerRow));
      const float row = static_cast<float>(tile / static_cast<uint32>(tilesPerRow));
      return Vec4{col * tileScale, row * tileScale, tileScale, tileScale};
    };

    auto lightRange = [](const LightData& light)
    {
      return light.positionAndRange.w() > 0.0f ? light.positionAndRange.w() : LOCAL_SHADOW_DEFAULT_RANGE;
    };

    auto lightPosition = [](const LightData& light)
    {
      return Vec3{light.positionAndRange.x(), light.positionAndRange.y(), light.positionAndRange.z()};
    };

    uint32 tileCursor = 0;
    FVector<char> skipped(lights.size(), 0);
    while (frameData.localShadowCasterCount < MAX_LOCAL_SHADOW_CASTERS)
    {
      // Nearest point/spot light not tried yet.
      int32 bestIndex = -1;
      float bestDist  = 0.0f;
      for (int32 idx = 0; idx < static_cast<int32>(lights.size()); ++idx)
      {
        if (skipped[static_cast<size_t>(idx)])
          continue;
        const auto& light = lights[static_cast<size_t>(idx)];
        const int32 type  = static_cast<int32>(light.typeAndAngles.y());
        if (type != LIGHT_TYPE_POINT && type != LIGHT_TYPE_SPOT)
        {
          skipped[static_cast<size_t>(idx)] = 1;
          continue;
        }
        const float dist = (lightPosition(light) - cameraPos).length();
        if (bestIndex < 0 || dist < bestDist)
        {
          bestIndex = idx;
          bestDist  = dist;
        }
      }
      if (bestIndex < 0)
        break;
      skipped[static_cast<size_t>(bestIndex)] = 1;

      const auto& light = lights[static_cast<size_t>(bestIndex)];
      const int32 type  = static_cast<int32>(light.typeAndAngles.y());
      const uint32 tilesNeeded = (type == LIGHT_TYPE_SPOT) ? 1 : 2;
      if (tileCursor + tilesNeeded > MAX_LOCAL_SHADOW_TILES)
        continue;

      const Vec3 lightPos = lightPosition(light);
      Matrix spotViewProj{};
      if (type == LIGHT_TYPE_SPOT)
      {
        const float outerAngle = light.typeAndAngles.x();
        const Vec3 direction{light.directionAndIntensity.x(), light.directionAndIntensity.y(), light.directionAndIntensity.z()};
        if (outerAngle <= 0.0f || outerAngle >= 1.5707f || direction.length() < 1e-6f)
          continue;
        const Vec3 forward = direction.normalize();
        const Vec3 worldUp{0.0f, 1.0f, 0.0f};
        const Vec3 up = std::abs(forward.dot(worldUp)) > 0.99f ? Vec3{1.0f, 0.0f, 0.0f} : worldUp;

        const float fovYDeg  = outerAngle * 2.0f * 57.29578f; // rad -> deg
        const Matrix viewRow = math::createLookAtMatrix(lightPos, forward, up);
        const Matrix projRow = math::createPerspectiveFovLH(fovYDeg, 1.0f, SPOT_SHADOW_NEAR, lightRange(light));
        spotViewProj         = (viewRow * projRow).transpose();
      }

      auto& caster        = frameData.localShadowCasters[frameData.localShadowCasterCount];
      caster.viewProj     = spotViewProj;
      caster.lightPos     = Vec4{lightPos.x(), lightPos.y(), lightPos.z(), 1.0f / lightRange(light)};
      caster.atlasRect[0] = tileRect(tileCursor);
      caster.atlasRect[1] = tileRect(tileCursor + tilesNeeded - 1);
      caster.params       = Vec4{
          type == LIGHT_TYPE_SPOT ? static_cast<float>(LOCAL_SHADOW_FACE_SPOT) : static_cast<float>(LOCAL_SHADOW_FACE_POINT),
          LOCAL_SHADOW_BIAS,
          static_cast<float>(bestIndex),
          0.0f};

      ++frameData.localShadowCasterCount;
      tileCursor += tilesNeeded;
    }
  }

  size_t calcHzbTotalTexels(uint32 width, uint32 height)
  {
    size_t total  = 0;
    uint32 w = std::max(1u, width);
    uint32 h = std::max(1u, height);
    while (true)
    {
      total += static_cast<size_t>(w) * h;
      if (w == 1 && h == 1)
        break;
      w = std::max(1u, w >> 1);
      h = std::max(1u, h >> 1);
    }
    return total;
  }
}


gfx::CSceneUploader::CSceneUploader(nvrhi::DeviceHandle device, CBufferManager& bufferManager, const CGpuAssetAllocator& assetAllocator)
  : m_device{device},
    m_bufferManager{bufferManager},
    m_assetAllocator{assetAllocator}
{
  m_instancedBatchesLocal.reserve(c_instancedBatchReserve);

  m_commandLists.reserve(core::c_numFlyFrames);
  for (size_t idx = 0; idx < core::c_numFlyFrames; ++idx)
    m_commandLists.push_back(gfx::createCommandList(m_device));
}

void gfx::CSceneUploader::updateResources(
    size_t frameIndex,
    const core::RenderPayload& renderInfo,
    const nvrhi::FramebufferInfoEx& fbInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

  // One line, once per run: the flags below reach the shading only if the packer agrees with the shader
  // about where they live, and a float2 that would straddle a 16 byte row is exactly how that agreement
  // breaks - HLSL pushes it into the next row and every field after it is read four bytes off.
  static bool s_layoutLogged = false;
  if (!s_layoutLogged)
  {
    s_layoutLogged = true;
    const size_t rtReflOffset = offsetof(FrameData, rtReflectionsEnabled);
    const size_t rtAOOffset   = offsetof(FrameData, rtAOEnabled);
    const size_t outResOffset = offsetof(FrameData, outputResolution);
    logInfo("FrameData layout: sizeof=", sizeof(FrameData),
            " rtReflectionsEnabled@", rtReflOffset, " (mod16 ", rtReflOffset % 16,
            ") rtAOEnabled@", rtAOOffset, " (mod16 ", rtAOOffset % 16,
            ") outputResolution@", outResOffset, " (mod16 ", outResOffset % 16, ")");
  }

  auto& instanceTransforms = m_bufferManager.buffer(EBufferInstance::InstanceTransforms);
  auto& textRenderQueue  = m_bufferManager.buffer(EBufferInstance::TextRenderQueue);
  auto& textGroupMap     = m_bufferManager.buffer(EBufferInstance::TextGroupMap);
  auto& debugLines       = m_bufferManager.buffer(EBufferInstance::DebugLinesRenderQueue);
  auto& frameDataBuff    = m_bufferManager.buffer(EBufferInstance::FrameData);
  auto& instancedBatches = m_bufferManager.buffer(EBufferInstance::InstancesBatches);
  auto& meshletCandidates = m_bufferManager.buffer(EBufferInstance::MeshletCandidates);
  auto& visibleMeshlets   = m_bufferManager.buffer(EBufferInstance::VisibleMeshlets);
  auto& transparentVisibleMeshlets = m_bufferManager.buffer(EBufferInstance::TransparentVisibleMeshlets);
  auto& visibleInstanceMatrices = m_bufferManager.buffer(EBufferInstance::VisibleInstanceMatrices);
  auto& hzbPrev = m_bufferManager.buffer(EBufferInstance::HzbPrev);
  auto& hzbCurr = m_bufferManager.buffer(EBufferInstance::HzbCurr);

  auto& cmdList = m_commandLists[frameIndex % core::c_numFlyFrames];
  cmdList->open();
  {
    dx12::ProfileGpuCmdList pf{cmdList, __FUNCTION__, dx12::c_gpuColor};

    updateLocalInstancedBatches(renderInfo);

    instanceTransforms.updateData(cmdList, frameIndex, renderInfo.instanceTransforms.data(), renderInfo.instanceTransforms.size());
    textRenderQueue.updateData(cmdList, frameIndex, renderInfo.characters.data(), renderInfo.characters.size());
    debugLines.updateData(cmdList, frameIndex, renderInfo.debugLines.data(), renderInfo.debugLines.size());
    instancedBatches.updateData(cmdList, frameIndex, m_instancedBatchesLocal.data(), m_instancedBatchesLocal.size());

    buildTextGroupMap(renderInfo.characters);
    textGroupMap.updateData(cmdList, frameIndex, m_textGroupMapLocal.data(), m_textGroupMapLocal.size());

    meshletCandidates.reserve(cmdList, m_maxVisibleMeshlets);
    visibleMeshlets.reserve(cmdList, m_maxVisibleMeshlets);
    transparentVisibleMeshlets.reserve(cmdList, m_maxVisibleMeshlets);
    // Early + appended late instances share the buffer within one frame (see ResetCounters).
    visibleInstanceMatrices.reserve(cmdList, renderInfo.instanceTransforms.size() * 2);

    // The visibility bitmasks are indexed by global meshlet/instance indices, so they must cover
    // every uploaded meshlet and instance, not just a fixed initial cap.
    const size_t meshletCount          = m_bufferManager.buffer(EBufferInstance::Meshlets).count();
    const size_t meshletVisibilityWords = std::max<size_t>((meshletCount + VISIBILITY_UINTS_PER_ENTRY - 1) / VISIBILITY_UINTS_PER_ENTRY, 1);
    m_bufferManager.buffer(EBufferInstance::MeshletVisibilityPrev).reserve(cmdList, meshletVisibilityWords);
    m_bufferManager.buffer(EBufferInstance::MeshletVisibilityCurr).reserve(cmdList, meshletVisibilityWords);
    m_bufferManager.buffer(EBufferInstance::MeshletSuspectPrev).reserve(cmdList, meshletVisibilityWords);
    m_bufferManager.buffer(EBufferInstance::MeshletSuspectCurr).reserve(cmdList, meshletVisibilityWords);

    const size_t instanceCount          = renderInfo.instanceTransforms.size();
    const size_t instanceVisibilityWords = std::max<size_t>((instanceCount + VISIBILITY_UINTS_PER_ENTRY - 1) / VISIBILITY_UINTS_PER_ENTRY, 1);
    m_bufferManager.buffer(EBufferInstance::InstanceVisibilityPrev).reserve(cmdList, instanceVisibilityWords);
    m_bufferManager.buffer(EBufferInstance::InstanceVisibilityCurr).reserve(cmdList, instanceVisibilityWords);

    const uint32 hzbWidth       = std::max(1u, static_cast<uint32>(fbInfo.width));
    const uint32 hzbHeight      = std::max(1u, static_cast<uint32>(fbInfo.height));
    const uint32 hzbLevels      = static_cast<uint32>(std::log2(std::max(hzbWidth, hzbHeight))) + 1;
    const size_t hzbTotalTexels = calcHzbTotalTexels(hzbWidth, hzbHeight);
    hzbPrev.reserve(cmdList, hzbTotalTexels);
    hzbCurr.reserve(cmdList, hzbTotalTexels);

    const auto invCullingView = renderInfo.cullingCamera.view.inverse();
    const auto cullingCamPos = math::extractTranslation(invCullingView);
    const auto invRenderView = renderInfo.camera.view.inverse();
    const auto renderCamPos = math::extractTranslation(invRenderView);

    FrameData frameData{};
    frameData.camera                = renderInfo.cullingCamera;
    frameData.renderCamera          = renderInfo.camera;
    frameData.prevRenderViewProj    = m_prevRenderViewProj;

    frameData.jitterOffset          = m_jitterOffset;
    frameData.upscalerEnabled       = m_upscalerEnabled ? 1 : 0;
    frameData.outputResolution      = m_outputResolution;
    frameData.resolution            = Vec2{static_cast<float>(fbInfo.width), static_cast<float>(fbInfo.height)};
    frameData.cameraPosition        = Vec4{cullingCamPos.x(), cullingCamPos.y(), cullingCamPos.z(), 1.0f};
    frameData.renderCameraPosition  = Vec4{renderCamPos.x(), renderCamPos.y(), renderCamPos.z(), 1.0f};
    frameData.lightCount            = std::min(static_cast<uint32>(renderInfo.lights.size()), static_cast<uint32>(MAX_LIGHTS));
    frameData.renderMode            = renderInfo.renderMode;
    frameData.maxVisibleMeshlets    = m_maxVisibleMeshlets;
    frameData.cullingFlags          = renderInfo.cullingFlags;
    // The environment cubemaps are baked from the sky, so image based lighting is always on.
    frameData.hzbResolution         = Vec2{static_cast<float>(hzbWidth), static_cast<float>(hzbHeight)};
    frameData.hzbLevelCount         = hzbLevels;
    frameData.sun                   = renderInfo.sun;
    frameData.ssaoEnabled           = renderInfo.ssaoEnabled ? 1u : 0u;
    frameData.rtShadowsEnabled      = renderInfo.rtShadowsEnabled ? 1u : 0u;
    frameData.rtReflectionsEnabled  = renderInfo.rtReflectionsEnabled ? 1u : 0u;
    frameData.rtAOEnabled           = renderInfo.rtAOEnabled ? 1u : 0u;
    {
      // Paired with the renderer's own line: if the two disagree, the payload is the problem; if they
      // agree and the shading still sees nothing, the buffer is.
      static bool s_flagLogged = false;
      if (!s_flagLogged)
      {
        s_flagLogged = true;
        logInfo("Uploaded occlusion flag: ", frameData.rtAOEnabled, " (renderer says ", renderInfo.rtAOEnabled ? 1 : 0, ")");
      }
    }
    frameData.rtDiEnabled           = renderInfo.rtDiEnabled ? 1u : 0u;
    frameData.cloudShadowsEnabled   = renderInfo.cloudShadowsEnabled ? 1u : 0u;
    buildSunCascades(frameData, renderInfo.sun, renderInfo.camera, renderCamPos);
    // The cloud shadow map follows the render camera: the square it covers is where the shadows on
    // the ground are drawn, and the shading looks up its own spot of it.
    frameData.cloudShadowCenterX = renderCamPos.x();
    frameData.cloudShadowCenterZ = renderCamPos.z();
    frameData.cloudShadowExtent  = CLOUDS_SHADOW_EXTENT_KM * 1000.0f;
    buildLocalShadows(frameData, renderInfo.lights, renderCamPos);
    // The ray traced path takes the opaque shadows from tracing the scene, but the forward
    // transparents (window glass, lamp globes) still shade against this atlas with their own surface,
    // so the casters stay in the frame in every path: leaving them out would leave the transparents
    // with no casters to look up and every local light on them unshadowed.
    m_localShadowCasters.clear();
    for (uint32 slot = 0; slot < frameData.localShadowCasterCount; ++slot)
      m_localShadowCasters.push_back(frameData.localShadowCasters[slot]);
    for (uint32 idx = 0; idx < frameData.lightCount; ++idx)
      frameData.lights[idx] = renderInfo.lights[idx];

    // The RTXDI light buffer staging rides along with the frame data: the same lights in the layout
    // the resampling samples from.
    buildRtxdiLightData(renderInfo);

    frameDataBuff.updateData(cmdList, frameIndex, &frameData, 1);

    // XeGTAO parameters live in their own constant buffer (same update point as
    // FrameData). The stored projection is transposed for HLSL column-major
    // reads, so transpose it back: the helper math below needs original
    // row-major elements (only P00/P11/M22/M32 are used, all diagonal).
    auto& xegtaoBuff = m_bufferManager.buffer(EBufferInstance::XegtaoConstants);
    const auto projRow = renderInfo.camera.proj.transpose();
    const float proj00 = DirectX::XMVectorGetX(projRow.row0());
    const float proj11 = DirectX::XMVectorGetY(projRow.row1());
    const float proj22 = DirectX::XMVectorGetZ(projRow.row2());
    const float proj32 = DirectX::XMVectorGetZ(projRow.row3());
    const float renderWidth  = static_cast<float>(fbInfo.width);
    const float renderHeight = static_cast<float>(fbInfo.height);

    XegtaoConstants xegtao{};
    xegtao.viewportSize[0] = static_cast<int32>(fbInfo.width);
    xegtao.viewportSize[1] = static_cast<int32>(fbInfo.height);
    xegtao.viewportPixelSize[0] = 1.0f / renderWidth;
    xegtao.viewportPixelSize[1] = 1.0f / renderHeight;
    xegtao.depthUnpackConsts[0] = -proj32;
    xegtao.depthUnpackConsts[1] = proj22;
    if (xegtao.depthUnpackConsts[0] * xegtao.depthUnpackConsts[1] < 0.0f)
      xegtao.depthUnpackConsts[1] = -xegtao.depthUnpackConsts[1];
    xegtao.cameraTanHalfFov[0] = 1.0f / proj00;
    xegtao.cameraTanHalfFov[1] = 1.0f / proj11;
    xegtao.ndcToViewMul[0] = xegtao.cameraTanHalfFov[0] * 2.0f;
    xegtao.ndcToViewMul[1] = xegtao.cameraTanHalfFov[1] * -2.0f;
    xegtao.ndcToViewAdd[0] = xegtao.cameraTanHalfFov[0] * -1.0f;
    xegtao.ndcToViewAdd[1] = xegtao.cameraTanHalfFov[1];
    xegtao.ndcToViewMulXPixelSize[0] = xegtao.ndcToViewMul[0] * xegtao.viewportPixelSize[0];
    xegtao.ndcToViewMulXPixelSize[1] = xegtao.ndcToViewMul[1] * xegtao.viewportPixelSize[1];
    xegtao.effectRadius                = c_xegtaoRadius;
    xegtao.effectFalloffRange          = c_xegtaoFalloffRange;
    xegtao.radiusMultiplier            = c_xegtaoRadiusMultiplier;
    xegtao.padding0                    = 0.0f;
    xegtao.finalValuePower             = c_xegtaoFinalValuePower;
    xegtao.denoiseBlurBeta             = c_xegtaoDenoiseBlurBeta;
    xegtao.sampleDistributionPower     = c_xegtaoSampleDistributionPower;
    xegtao.thinOccluderCompensation    = c_xegtaoThinOccluderCompensation;
    xegtao.depthMipSamplingOffset      = c_xegtaoDepthMipSamplingOffset;
    // No TAA in this path: static noise index keeps the kernel stable frame to frame.
    xegtao.noiseIndex = 0;

    xegtaoBuff.updateData(cmdList, frameIndex, &xegtao, 1);

    m_prevRenderViewProj = renderInfo.camera.viewProj;
  }

  cmdList->close();
  m_device->executeCommandList(cmdList);
}

void gfx::CSceneUploader::buildRtxdiLightData(const core::RenderPayload& renderInfo)
{
  m_rtxdiLights.clear();

  // The render mode picks the class of lights this frame shades with, exactly as the raster path does
  // (day: the sun alone, night: the local lights alone, see calcDirectLighting). The other class is
  // staged with no radiance, and the resampling constants drop its stream, so nothing of it can reach
  // the image - a light that is off must not be sampled, weighted or shadowed.
  // The scenario, not the view: a debug view must inspect the lights the scene is lit by, so the day
  // and night keys decide this and everything else leaves it alone.
  const bool isNight = renderInfo.nightLighting;

  // The engine lights are points or spots with a position and a finite power: the light buffer carries
  // them as spheres and cones. The intensity scales the colour the sampling works with, and doubles as
  // the light's scalar power for the importance weights.
  const uint32 localLightCount = std::min(static_cast<uint32>(renderInfo.lights.size()), static_cast<uint32>(RTXDI_MAX_LOCAL_LIGHTS));
  for (uint32 idx = 0; idx < localLightCount; ++idx)
  {
    const auto& light = renderInfo.lights[idx];
    const float intensity = isNight ? light.directionAndIntensity.w() : 0.0f;
    const bool isSpot = static_cast<uint32>(light.typeAndAngles.y()) == static_cast<uint32>(LIGHT_TYPE_SPOT);

    GpuRtLightInfo gpuLight{};
    gpuLight.positionAndRadius = Vec4{light.positionAndRange.x(), light.positionAndRange.y(), light.positionAndRange.z(),
                                      RTXDI_SPHERE_LIGHT_RADIUS};
    gpuLight.directionAndType  = Vec4{light.directionAndIntensity.x(), light.directionAndIntensity.y(), light.directionAndIntensity.z(),
                                      isSpot ? static_cast<float>(RTXDI_LIGHT_TYPE_SPOT) : static_cast<float>(RTXDI_LIGHT_TYPE_POINT)};
    // The resampling samples a light as a sphere of a finite radius while the raster path shades a
    // point with an inverse square falloff: the staged radiance carries the inverse of the sphere's
    // projected area so a fixture lands in the same brightness range as it has in the raster path.
    constexpr float c_sphereRadianceScale = 1.0f / (3.14159265f * RTXDI_SPHERE_LIGHT_RADIUS * RTXDI_SPHERE_LIGHT_RADIUS);
    gpuLight.colorAndPower     = Vec4{light.colorAndAngles.x() * intensity * c_sphereRadianceScale,
                                      light.colorAndAngles.y() * intensity * c_sphereRadianceScale,
                                      light.colorAndAngles.z() * intensity * c_sphereRadianceScale, intensity * c_sphereRadianceScale};
    // The engine stores the cone angles in radians, the sampling works with their cosines. The
    // range rides in coneAngles.z (unused otherwise): the resampling fades the sample to zero at it,
    // exactly like the raster punctual falloff does, so the two paths agree at the edge of the range.
    gpuLight.coneAngles = Vec4{std::cos(light.colorAndAngles.w()), std::cos(light.typeAndAngles.x()), light.positionAndRange.w(), 0.0f};
    m_rtxdiLights.push_back(gpuLight);
  }

  // The sun closes the list: the light buffer's infinite region starts right behind the local pool.
  const auto& sun = renderInfo.sun;
  const float sunIntensity = isNight ? 0.0f : sun.directionAndIntensity.w();

  GpuRtLightInfo sunLight{};
  sunLight.positionAndRadius = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
  sunLight.directionAndType  = Vec4{sun.directionAndIntensity.x(), sun.directionAndIntensity.y(), sun.directionAndIntensity.z(),
                                    static_cast<float>(RTXDI_LIGHT_TYPE_DIRECTIONAL)};
  sunLight.colorAndPower     = Vec4{sun.colorAndPadding.x() * sunIntensity, sun.colorAndPadding.y() * sunIntensity,
                                    sun.colorAndPadding.z() * sunIntensity, sunIntensity};
  sunLight.coneAngles        = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
  m_rtxdiLights.push_back(sunLight);
}

void gfx::CSceneUploader::buildTextGroupMap(const FVector<core::CharacterRenderPayload>& characters)
{
  m_textGroupMapLocal.clear();

  const auto groupCount = std::accumulate(
      characters.begin(),
      characters.end(),
      size_t{0},
      [](size_t total, const core::CharacterRenderPayload& character) { return total + character.glyphletCount; });
  m_textGroupMapLocal.reserve(groupCount);

  for (size_t idx = 0; idx < characters.size(); ++idx)
  {
    const auto& character = characters[idx];
    for (uint32 chunk = 0; chunk < character.glyphletCount; ++chunk)
      m_textGroupMapLocal.push_back(TextGroupMapping{static_cast<uint32>(idx), character.glyphIndex + chunk});
  }
}

void gfx::CSceneUploader::updateLocalInstancedBatches(const core::RenderPayload& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  m_instancedBatchesLocal.clear();

  size_t worstCaseMeshlets = 0;
  for (const auto& batch : renderInfo.batches)
  {
    const auto& renderItem = m_assetAllocator.meshletRenderItem(batch.meshId);

    worstCaseMeshlets += batch.instanceCount * renderItem.lod0MeshletsCount;

    InstancedBatch payload;
    payload.lodsOffset      = renderItem.lodBufferOffset;
    payload.lodsCount       = renderItem.lodsCount;
    payload.instanceOffset  = batch.firstInstance;
    payload.instanceCount   = batch.instanceCount;
    payload.materialIndex   = renderItem.materialIdx;
    payload.maxMeshletCount = renderItem.lod0MeshletsCount;
    payload.meshBounds      = renderItem.meshBounds;
    payload.shadowLodOffset = renderItem.shadowLodOffset;
    payload.shadowLodCount  = renderItem.shadowLodCount;
    m_instancedBatchesLocal.push_back(std::move(payload));
  }

  m_maxVisibleMeshlets = static_cast<uint32>(
      std::max<size_t>(1, static_cast<size_t>(static_cast<double>(worstCaseMeshlets) * MESHLET_CANDIDATE_BUDGET_FACTOR)));
}