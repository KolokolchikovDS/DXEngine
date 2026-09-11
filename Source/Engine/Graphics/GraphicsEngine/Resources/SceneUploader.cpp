module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <numeric>
module Engine.Graphics.SceneUploader;

import Engine.Foundation.Constants;

constexpr size_t c_instancedBatchReserve = 512;


namespace
{
  // Fixed ortho box around the render camera along the sun direction (v1: no
  // frustum fit and no texel snapping). Stored transposed like CameraData.
  SunShadowData buildSunShadow(const SunData& sun, const Vec3& center)
  {
    SunShadowData data{};
    data.bias      = SHADOW_BIAS;
    data.texelSize = 1.0f / static_cast<float>(SHADOW_MAP_SIZE);

    const Vec3 travel{sun.directionAndIntensity.x(), sun.directionAndIntensity.y(), sun.directionAndIntensity.z()};
    if (travel.length() < 1e-6f || sun.directionAndIntensity.w() <= 0.0f)
      return data;

    const Vec3 forward = travel.normalize();
    const Vec3 worldUp{0.0f, 1.0f, 0.0f};
    const Vec3 up = std::abs(forward.dot(worldUp)) > 0.99f ? Vec3{1.0f, 0.0f, 0.0f} : worldUp;

    const Vec3 eye      = center - forward * (SHADOW_DEPTH_FAR * 0.5f);
    const Matrix viewRow = math::createLookAtMatrix(eye, forward, up);
    const Matrix projRow =
        math::createOrthoLH(SHADOW_ORTHO_HALF_EXTENT * 2.0f, SHADOW_ORTHO_HALF_EXTENT * 2.0f, SHADOW_DEPTH_NEAR, SHADOW_DEPTH_FAR);

    data.viewProj = (viewRow * projRow).transpose();
    data.enabled  = 1;
    return data;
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
    m_commandLists.push_back(m_device->createCommandList());
}

void gfx::CSceneUploader::updateResources(
    size_t frameIndex,
    const core::RenderPayload& renderInfo,
    const nvrhi::FramebufferInfoEx& fbInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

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
    frameData.hzbResolution         = Vec2{static_cast<float>(hzbWidth), static_cast<float>(hzbHeight)};
    frameData.hzbLevelCount         = hzbLevels;
    frameData.sun                   = renderInfo.sun;
    frameData.sunShadow             = buildSunShadow(renderInfo.sun, renderCamPos);
    buildLocalShadows(frameData, renderInfo.lights, renderCamPos);
    m_localShadowCasters.clear();
    for (uint32 slot = 0; slot < frameData.localShadowCasterCount; ++slot)
      m_localShadowCasters.push_back(frameData.localShadowCasters[slot]);
    for (uint32 idx = 0; idx < frameData.lightCount; ++idx)
      frameData.lights[idx] = renderInfo.lights[idx];

    frameDataBuff.updateData(cmdList, frameIndex, &frameData, 1);

    m_prevRenderViewProj = renderInfo.camera.viewProj;
  }

  cmdList->close();
  m_device->executeCommandList(cmdList);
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
    m_instancedBatchesLocal.push_back(std::move(payload));
  }

  m_maxVisibleMeshlets = static_cast<uint32>(
      std::max<size_t>(1, static_cast<size_t>(static_cast<double>(worstCaseMeshlets) * MESHLET_CANDIDATE_BUDGET_FACTOR)));
}