module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/SharedConstants.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
module Engine.Graphics.Renderer;

import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.RHI.DX12.GpuProfiler;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Utils;

import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassRegistry;

import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Math;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;


namespace
{
  // Whether the frame traces the scene's acceleration structure: the RT debug view compares against it,
  // and the ray traced lighting path needs it for its shadow pass - the lighting passes of the later
  // stages join here as they land.
  bool usesRayTracing(const core::RenderPayload& payload)
  {
    return payload.renderMode == RENDER_MODE_RT_DEBUG || payload.rtShadowsEnabled || payload.rtDiEnabled || payload.ddgiEnabled;
  }
}

gfx::CRenderer::CRenderer(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_frameManager{[&]
                   {
                     dx12::BackBufferParams backBufferParams;
                     backBufferParams.windowHandle     = windowHandle;
                     backBufferParams.backBufferWidth  = width;
                     backBufferParams.backBufferHeight = height;
                     backBufferParams.startFullscreen  = startFullscreen;
                     return backBufferParams;
                   }(),
                   m_deviceManager.rhiDevice(),
                   m_deviceManager.nativeFactory(),
                   m_deviceManager.nativeDevice(),
                   m_deviceManager.graphicQueue()},
    m_shaderFactory{m_deviceManager.rhiDevice(), core::getDirectoryWithExecutable() / "Shaders"},
    m_renderResources{m_deviceManager.rhiDevice(), m_frameManager},
    m_frameGraph{m_deviceManager.rhiDevice(), m_renderResources}
{
  // The ray tracing scene only exists where the device can trace inline rays; every other part of
  // the ray traced path hangs off that one question. The acceleration structure is registered
  // before the passes are built, since building a pass resolves its bindings right away.
  if (m_deviceManager.rhiDevice()->queryFeatureSupport(nvrhi::Feature::RayQuery))
  {
    m_rtScene.ensureCapacity(m_deviceManager.rhiDevice(), 0);
    m_renderResources.setAccelStruct(EAccelStructInstance::SceneTlas, m_rtScene.tlas());

    // The resampling resources are created with the renderer rather than on the first traced frame:
    // building a pass resolves its bindings right away, so everything its descriptor names has to
    // exist before it registers. The pass itself skips its work while the ray traced path is off.
    ensureRtxdi();
  }

  // The probe volume of the traced indirect light exists on every device: the deferred shading pass
  // names its atlases in its descriptor and that pass registers unconditionally, so the resources have
  // to be there before it is built - a device that cannot trace simply never runs the passes that fill
  // them, and the volume's intensity stays at zero, which is what silences the shading's term. The
  // volume itself is sized from the engine settings and placed from the camera once a frame renders.
  m_ddgi.initialize();
  m_renderResources.refreshDdgi(m_ddgi);

  CRenderPassBuilder builder{m_deviceManager.rhiDevice(), m_renderResources, m_frameManager, m_shaderFactory};

  registerRenderPasses(builder, m_frameGraph, m_dlssManager, m_rtScene, m_rtxdi, m_ddgi);

  m_dlssManager.setDevice(m_deviceManager.nativeDevice().get());
}

gfx::CRenderer::~CRenderer()
{
  m_dlssManager.shutdown();
}

void gfx::CRenderer::init()
{
  m_windowsResizedEvent = createEventHandler(&getEventStorage().OnMainWindowResized, this, &CRenderer::onWindowSizeChanged);
}

void gfx::CRenderer::setUpscalerMode(EDlssMode mode)
{
  // Called every frame: a call that lands on the same mode and the same output size reconfigures
  // nothing, and the accumulated cloud buffer has to survive it - the flag that guards that buffer
  // belongs to its size, not to the upscaler mode. applyUpscalerRenderSize drops it exactly when the
  // render size moves, which is what the buffer's size follows (the window resize path included).
  m_dlssManager.setMode(mode, static_cast<uint32>(m_frameManager.displayWidth()), static_cast<uint32>(m_frameManager.displayHeight()));
  applyUpscalerRenderSize();
}

void gfx::CRenderer::applyUpscalerRenderSize()
{
  const auto renderWidth  = static_cast<int32>(m_dlssManager.renderWidth());
  const auto renderHeight = static_cast<int32>(m_dlssManager.renderHeight());
  if (renderWidth == m_frameManager.renderWidth() && renderHeight == m_frameManager.renderHeight())
    return;

  m_frameManager.setRenderSize(renderWidth, renderHeight);
  m_cloudHistoryValid = false;
}

void gfx::CRenderer::draw(const core::RenderPayload& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  const bool upscalerAllowed = m_dlssManager.isActive() &&
                               (renderInfo.renderMode == RENDER_MODE_LIT || renderInfo.renderMode == RENDER_MODE_NIGHT);
  const auto jitterOffset = upscalerAllowed ? m_dlssManager.nextJitterOffset() : Vec2{0.0f, 0.0f};
  const auto outputResolution =
      Vec2{static_cast<float>(m_frameManager.displayWidth()), static_cast<float>(m_frameManager.displayHeight())};
  m_renderResources.setUpscalerState(jitterOffset, upscalerAllowed, outputResolution);

  // The denoise is the ray traced lighting path's own step: it reconstructs the frame from the noisy
  // light the resampling pass leaves and the surfaces the deferred pass stored, so it is armed for
  // the frames that run both - and the upscale pass is what hands its plugin the guides they write.
  m_dlssManager.setRayReconstruction(renderInfo.dlssRayReconstruction && renderInfo.rtDiEnabled && renderInfo.deferredShading &&
                                     (renderInfo.renderMode == RENDER_MODE_LIT || renderInfo.renderMode == RENDER_MODE_NIGHT));
  applyUpscalerRenderSize();

  beginFrame();
  m_renderResources.updateResources(renderInfo, m_frameManager.sceneFramebufferInfo());

  // The scene's acceleration structure has to cover the instances this frame submits before the
  // passes bind it, so its room is settled before the binding sets are rebuilt. Growing it replaces
  // the handle, which the rebuilt sets then pick up.
  if (m_rtScene.ensureCapacity(m_deviceManager.rhiDevice(), renderInfo.instanceTransforms.size()))
    m_renderResources.setAccelStruct(EAccelStructInstance::SceneTlas, m_rtScene.tlas());

  // The RTXDI resampling resources follow the sampling context, and the SDK ties that context to the
  // render size and the light set: they are built when the ray traced path first runs and rebuilt
  // when either changes. The raster path never allocates any of it.
  if (m_rtScene.valid() && usesRayTracing(renderInfo))
    ensureRtxdi(renderInfo.lights.size());

  // The probe volume is fitted to the scene's own bounds - never to the camera: a volume that follows
  // the view drags the hand-over between the traced light and the environment cube through the scene
  // and re-cuts the probe grid under the view, so the light of a fixed point changes with the camera
  // and anything near the volume's edge flips between the two. A fit that resizes the atlases is what
  // the resource refresh here hands out. The frame's intensity rides along in the same description.
  if (renderInfo.sceneBoundsValid && m_ddgi.placeVolume(renderInfo.sceneBoundsMin, renderInfo.sceneBoundsMax))
    m_renderResources.refreshDdgi(m_ddgi);

  m_ddgi.setIntensity(renderInfo.ddgiEnabled ? DDGI_INTENSITY : 0.0f);
  // The volume fills on its own schedule rather than once a frame (see CDdgiManager): the frame only
  // reports whether the ray traced path is on and the acceleration structure the probes trace exists.
  m_ddgi.beginFrame(renderInfo.ddgiEnabled && m_rtScene.valid(), renderInfo.sun.directionAndIntensity);

  m_frameGraph.updateRenderPassBindingSets();
  drawFrame(renderInfo);
}

void gfx::CRenderer::ensureRtxdi(size_t frameLightCount)
{
  const auto renderWidth  = static_cast<uint32>(m_frameManager.renderWidth());
  const auto renderHeight = static_cast<uint32>(m_frameManager.renderHeight());
  if (renderWidth == 0 || renderHeight == 0)
    return;

  // The sampling context is a function of the render size and of the light set: the light buffer
  // layout, the sampling pdfs and the reservoir sizes all follow from its static parameters. A frame
  // whose lights do not fit the context rebuilds it instead of bending the layout, because the layout
  // has to line up with what the uploader stages: the frame's local lights first, the sun right behind
  // them - which is where the light buffer parameters place the infinite region the sun is sampled
  // from. A context built for more lights than the frame has leaves the sun in the local region and
  // the infinite slot empty, and then nothing of the sun reaches the image at all.
  const uint32 localLightCount = static_cast<uint32>(std::clamp<size_t>(frameLightCount, 1, RTXDI_MAX_LOCAL_LIGHTS));

  if (m_rtxdi.valid() && m_rtxdi.renderWidth() == renderWidth && m_rtxdi.renderHeight() == renderHeight &&
      m_rtxdi.localLightCount() == localLightCount)
    return;

  m_rtxdi.initialize(renderWidth, renderHeight, localLightCount, RTXDI_MAX_INFINITE_LIGHTS);
  m_renderResources.refreshRtxdi(m_rtxdi);

  logInfo("RTXDI resampling context: ", renderWidth, "x", renderHeight,
          " render size, ", localLightCount, " local and ", RTXDI_MAX_INFINITE_LIGHTS, " infinite lights,",
          " reservoir buffer ", m_rtxdi.resourceSizes().diReservoirBytes >> 20, " MB");
}

void gfx::CRenderer::beginFrame()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  m_frameIndex = m_frameManager.beginFrame();
  m_renderResources.beginFrame(m_frameIndex);

  // The resampling context walks its ping pong buffer indices per frame: the passes read the result
  // from the constants they upload later in the frame. It wants a frame index that advances once per
  // frame and not the swap chain's buffer index, which only ever takes two values: the context
  // separates the random sequences of consecutive frames with it, and hashes it for the resampling's
  // permutation pattern - a two-valued index repeats both every other frame.
  ++m_frameCounter;
  if (m_rtxdi.valid())
    m_rtxdi.setFrameIndex(static_cast<uint32>(m_frameCounter));
  m_frameGraph.resize();
}

void gfx::CRenderer::drawFrame(const core::RenderPayload& renderInfo)
{
  core::ProfileCpu cpuProfile(__FUNCTION__, c_gfxColor);

  RenderFrameContext context;
  context.pFrameBuffer        = &m_frameManager.currentSceneFrameBuffer();
  context.pGBufferFrameBuffer = &m_frameManager.currentSceneGBufferFrameBuffer();
  context.pShadingFrameBuffer = &m_frameManager.currentSceneShadingFrameBuffer();
  context.pPresentFrameBuffer = &m_frameManager.currentFrameBuffer();
  context.jitterOffset        = m_renderResources.currentJitterOffset();
  context.renderView          = renderInfo.camera.view;
  context.renderProj          = renderInfo.camera.proj;
  context.prevRenderViewProj  = m_renderResources.prevRenderViewProj();

  context.environmentBakePending = m_environmentBakePending;
  context.atmosphereLutsPending  = m_atmosphereLutsPending;
  context.cloudNoisePending      = m_cloudNoisePending;
  context.cloudHistoryValid      = m_cloudHistoryValid;

  // The environment is baked from the sky, so a moved sun has to arm a new bake: the reflections
  // would otherwise keep showing the sky of the day before.
  const Vec4 sunTravelDirection = renderInfo.sun.directionAndIntensity;
  const Vec3 sunDirection       = Vec3{sunTravelDirection.x(), sunTravelDirection.y(), sunTravelDirection.z()}.normalize();
  if (!m_environmentBakePending && m_environmentBaked)
  {
    constexpr float c_radiansPerDegree      = 3.14159265358979323846f / 180.0f;
    const float bakeSunCosine               = std::cos(ATMOSPHERE_ENVIRONMENT_BAKE_DEGREES * c_radiansPerDegree);
    if (sunDirection.dot(m_bakedSunDirection) < bakeSunCosine)
      m_environmentBakePending = true;
  }

  context.counts.instanceCount   = renderInfo.instanceTransforms.size();
  context.counts.glyphCount      = renderInfo.characters.size();
  context.counts.glyphGroups     = m_renderResources.textGroupCount();
  context.counts.debugLinesCount = renderInfo.debugLines.size();
  context.counts.frameIndex      = m_frameIndex;
  context.renderMode          = renderInfo.renderMode;
  context.deferredShading     = renderInfo.deferredShading;
  context.cullingFlags           = renderInfo.cullingFlags;
  context.gpuStatsEnabled        = renderInfo.gpuStatsEnabled;
  context.ssaoEnabled            = renderInfo.ssaoEnabled;
  context.rtShadowsEnabled      = renderInfo.rtShadowsEnabled;
  context.rtDiEnabled           = renderInfo.rtDiEnabled;
  context.rtResamplingEnabled   = renderInfo.rtResamplingEnabled;
  context.nightLighting         = renderInfo.nightLighting;
  context.cloudShadowsEnabled    = renderInfo.cloudShadowsEnabled;
  context.debugPanelRect         = renderInfo.debugPanelRect;

  auto pDevice   = m_deviceManager.rhiDevice();
  context.device = pDevice;

  auto cmdList = gfx::createCommandList(pDevice);
  cmdList->open();

  // The ray traced passes trace the instances of this frame, so the top level structure is rebuilt
  // at the point the culling results for it exist. Only the render modes that trace rays ask for it.
  if (m_rtScene.valid() && usesRayTracing(renderInfo))
  {
    // The structures are built and rebuilt in a command list of their own, submitted ahead of the
    // frame's own: the device went away when the builds shared a submission with the scene's
    // rendering, and a submission that is nothing but acceleration structure work stays healthy.
    auto rtList = gfx::createCommandList(pDevice);
    rtList->open();

    // A scene load hands over the ray tracing geometry of every mesh at once; the structures over it
    // are built a few per frame, so their builds and scratch memory never pile up in one submission.
    const size_t builtBlas   = m_renderResources.buildPendingMeshBlas(rtList, RT_MESH_BLAS_BUILDS_PER_FRAME);
    const size_t pendingBlas = m_renderResources.pendingMeshBlas();
    if (pendingBlas > 0)
    {
      m_meshBlasComplete = false;
      // Until the last mesh has its structure the ray traced view has nothing to trace, so it says
      // how far the catch-up got instead of leaving a screen full of misses unexplained.
      if ((m_frameIndex % 60) == 0)
        logInfo("Ray tracing scene: ",
                static_cast<uint64>(m_renderResources.meshCount() - pendingBlas),
                " of ",
                static_cast<uint64>(m_renderResources.meshCount()),
                " mesh structures built");
    }
    else if (!m_meshBlasComplete)
    {
      m_meshBlasComplete = true;
      logInfo("Ray tracing scene: every mesh of the scene has a bottom level structure");
    }

    const bool builtTlas = m_rtScene.update(rtList, renderInfo, m_renderResources);

    rtList->close();
    pDevice->executeCommandList(rtList);

    // Structure builds must not overlap the rest of the GPU queue on this hardware: builds that ran
    // next to the scene's own rendering removed the device. Frames that built nothing skip the wait.
    if (builtBlas > 0 || builtTlas)
      pDevice->waitForIdle();
  }

  {
    dx12::ProfileGpuCmdList gpuProfile{cmdList, __FUNCTION__, dx12::c_gpuColor};
    m_frameGraph.render(cmdList, context);
  }

  // TEMP-PROBE: readbacks of the frame's targets at fixed frames. Off unless a probe run is on; the
  // counter ticks always so the app side probe drivers share this clock.
  ++m_probeCounter;
  constexpr bool c_probeDumpTargets = false;
  if constexpr (c_probeDumpTargets)
    dumpProbeTargets(cmdList);


  // The bake passes are registered unconditionally and early out on the flag, so a frame that
  // saw it set is the frame that baked the cubemaps.
  if (m_environmentBakePending)
  {
    m_environmentBakePending = false;
    m_environmentBaked       = true;
    m_bakedSunDirection      = Vec3{renderInfo.sun.directionAndIntensity.x(), renderInfo.sun.directionAndIntensity.y(),
                                    renderInfo.sun.directionAndIntensity.z()}.normalize();
  }
  // Same for the atmosphere tables, with the difference that they depend on the atmosphere
  // parameters alone and therefore outlive every later frame.
  m_atmosphereLutsPending = false;
  m_cloudNoisePending     = false;
  // The frame that just ran is the first content the accumulated cloud buffer has.
  m_cloudHistoryValid = true;

  cmdList->close();
  pDevice->executeCommandList(cmdList);

  m_frameManager.endFrame(m_deviceManager.graphicQueue());
}


void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager.resize(width, height);
  setUpscalerMode(m_dlssManager.mode());
}

// TEMP-PROBE: raw readbacks of the frame's lighting, its guides and its shadow source at fixed frames, so
// the two lighting paths and consecutive frames can be compared inside one run.
void gfx::CRenderer::dumpProbeTargets(nvrhi::CommandListHandle cmdList)
{
  struct SRequest
  {
    ETextureInstance instance = ETextureInstance::Undefined;
    const char* prefix        = nullptr;
    size_t frame              = 0;
  };

  static const FVector<SRequest> s_requests = [] {
    const ETextureInstance targets[] = {ETextureInstance::SceneColor, ETextureInstance::UpscaledColor,
                                        ETextureInstance::SceneMotionVectors, ETextureInstance::RtShadow,
                                        ETextureInstance::RtDiLighting, ETextureInstance::DdgiIrradiance,
                                        ETextureInstance::DdgiDistance};
    const char* prefixes[]           = {"scene", "up", "mv", "rtshadow", "rtdi", "ddgii", "ddgid"};
    constexpr size_t c_targetCount   = sizeof(targets) / sizeof(targets[0]);
    constexpr size_t c_windows[]     = {10500, 12500, 14500};

    FVector<SRequest> requests;
    requests.reserve(64);
    for (const size_t window : c_windows)
      for (size_t offset = 0; offset < 3; ++offset)
        for (size_t idx = 0; idx < c_targetCount; ++idx)
          requests.push_back(SRequest{targets[idx], prefixes[idx], window + offset});
    return requests;
  }();

  constexpr size_t c_mapDelayFrames = 4;
  const size_t probeFrame           = m_probeCounter;

  if (m_probeStaging.empty())
  {
    m_probeStaging.resize(s_requests.size());
    m_probeCopyFrame.assign(s_requests.size(), 0);
  }

  for (size_t idx = 0; idx < s_requests.size(); ++idx)
  {
    if (s_requests[idx].frame != probeFrame)
      continue;

    const auto target = m_renderResources.textureHandle(s_requests[idx].instance);
    if (!target)
      continue;

    if (!m_probeStaging[idx])
    {
      auto desc             = target->getDesc();
      desc.debugName        = "probe dump";
      desc.initialState     = nvrhi::ResourceStates::CopyDest;
      desc.keepInitialState = true;
      m_probeStaging[idx]   = m_deviceManager.rhiDevice()->createStagingTexture(desc, nvrhi::CpuAccessMode::Read);
      if (!m_probeStaging[idx])
        continue;
    }

    // TEMP-PROBE: an array texture copies subresource by subresource - an empty slice copies only
    // the first one, which is what hid the NaN in the upper slices for several runs.
    const uint32 probeSlices = std::max<uint32>(1, target->getDesc().arraySize);
    for (uint32 probeSlice = 0; probeSlice < probeSlices; ++probeSlice)
    {
      const auto slice = nvrhi::TextureSlice{}.setMipLevel(0).setArraySlice(probeSlice);
      cmdList->copyTexture(m_probeStaging[idx], slice, target, slice);
    }
    m_probeCopyFrame[idx] = probeFrame;
  }

  auto device = m_deviceManager.rhiDevice();
  for (size_t idx = 0; idx < s_requests.size(); ++idx)
  {
    const size_t copyFrame = m_probeCopyFrame[idx];
    if (copyFrame == 0 || probeFrame < copyFrame + c_mapDelayFrames)
      continue;

    const auto staging    = m_probeStaging[idx];
    m_probeCopyFrame[idx] = 0;
    if (!staging)
      continue;

    size_t rowPitch = 0;
    device->waitForIdle();
    const auto* pixels = static_cast<const uint8*>(device->mapStagingTexture(staging, nvrhi::TextureSlice{}, nvrhi::CpuAccessMode::Read, &rowPitch));
    if (!pixels)
      continue;

    const auto desc            = staging->getDesc();
    const size_t bytesPerPixel = nvrhi::getFormatInfo(desc.format).bytesPerBlock;
    const uint32 format        = static_cast<uint32>(desc.format);
    char fileName[64]{};
    std::snprintf(fileName, sizeof(fileName), "probe_%s_%zu.raw", s_requests[idx].prefix, copyFrame);

    std::FILE* file = nullptr;
    if (fopen_s(&file, fileName, "wb") == 0 && file)
    {
      static_cast<void>(std::fwrite(&desc.width, sizeof(desc.width), 1, file));
      static_cast<void>(std::fwrite(&desc.height, sizeof(desc.height), 1, file));
      static_cast<void>(std::fwrite(&format, sizeof(format), 1, file));
      // TEMP-PROBE: array textures write every slice, one after the other.
      const uint32 sliceCount = std::max<uint32>(1, desc.arraySize);
      for (uint32 slice = 0; slice < sliceCount; ++slice)
        for (uint32 row = 0; row < desc.height; ++row)
          static_cast<void>(std::fwrite(pixels + (static_cast<size_t>(slice) * desc.height + row) * rowPitch, bytesPerPixel * desc.width, 1, file));
      std::fclose(file);
      std::fprintf(stderr, "TEMP-PROBE: wrote %s (%ux%u, format %u, row pitch %zu)\n", fileName, desc.width, desc.height, format, rowPitch);
    }

    device->unmapStagingTexture(staging);
  }
}