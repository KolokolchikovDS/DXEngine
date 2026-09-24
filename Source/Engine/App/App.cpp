module;
#include <Core/CheckMacros.h>
#include <Core/KeyCode.h>
#include <Shared/EngineSettings.h>
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <span>
module Engine.App;

import Engine.App.DebugOverlay;
import Engine.App.LoadingScreen;
import Engine.App.CullingSettings;
import Engine.App.RenderMode;
import Engine.App.SceneFactory;

import Engine.Platform.Window.WindowApp;

import Engine.Foundation.Color;
import Engine.Foundation.CpuProfiler;

import Engine.Runtime.Assets.Manager;

import Engine.Runtime.Gameplay.Ecs.Scene;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.World;

import Engine.Runtime.Input.Export;
import Engine.Runtime.Input.System;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.EventSystem;
import Engine.Foundation.InputConstants;

import Engine.Graphics.Renderer;
import Engine.Graphics.RenderResourceManager;

import <optional>;
import <memory>;
import <cassert>;
import <cmath>;
import <string>;
import <format>;
import <thread>;
import <chrono>;

namespace
{
  // The loading screen replaces the debug overlay while a scene is loading, or after a load ended early.
  bool isLoadingScreenVisible(const asset::SLoadProgress& progress)
  {
    switch (progress.stage)
    {
      case asset::ELoadStage::Parse:
      case asset::ELoadStage::Meshlets:
      case asset::ELoadStage::Textures:
      case asset::ELoadStage::Publish:
      case asset::ELoadStage::Failed:
      case asset::ELoadStage::Cancelled:
        return true;
      case asset::ELoadStage::None:
      case asset::ELoadStage::Done:
        return false;
    }
    return false;
  }

  core::DebugInfoData buildDebugInfoData(
      const ecs::CScene& scene, const gfx::CRenderer& renderer, const app::CSsaoSettings& ssaoSettings,
      const app::CCloudShadowSettings& cloudShadowSettings, const char* renderPathName)
  {
    core::DebugInfoData info{};
    info.entityCount           = static_cast<uint32>(scene.entityCount());
    info.cameraPosition        = scene.cameraPosition();
    info.cameraRotationDegrees = scene.cameraRotationDegrees();

    const auto& resources    = renderer.resourceManager();
    const auto gpu           = renderer.gpuMemoryInfo();
    info.gpuLocalUsageBytes  = gpu.localUsageBytes;
    info.gpuLocalBudgetBytes = gpu.localBudgetBytes;

    info.bufferMemoryBytes          = resources.bufferMemoryBytes();
    info.transientBufferMemoryBytes = resources.transientBufferMemoryBytes();
    info.geometryBufferMemoryBytes  = resources.geometryBufferMemoryBytes();
    info.renderTargetMemoryBytes    = resources.renderTargetMemoryBytes();
    info.textureMemoryBytes         = resources.textureMemoryBytes();
    info.meshCount                  = static_cast<uint32>(resources.meshCount());
    info.materialCount              = static_cast<uint32>(resources.materialCount());
    info.textureCount               = static_cast<uint32>(resources.textureCount());

    info.gpuCountersValid = resources.gpuCountersValid();
    info.totalInstances   = static_cast<uint32>(scene.renderQueue().instanceTransforms().size());
    if (info.gpuCountersValid)
    {
      const auto& counters  = resources.gpuCounters();
      info.totalMeshlets    = counters.totalMeshlets;
      info.totalTriangles   = counters.totalTriangles;
      info.drawnInstances   = counters.visibleInstances;
      info.drawnMeshlets    = counters.drawnMeshlets;
      info.drawnTriangles   = counters.drawnTriangles;
      info.occludedMeshlets = counters.occludedMeshlets;
      info.frustumCulledMeshlets  = counters.frustumCulledMeshlets;
      info.subpixelCulledMeshlets = counters.subpixelCulledMeshlets;
      info.hzbTestedMeshlets      = counters.hzbTestedMeshlets;

      info.culledInstances = info.totalInstances > info.drawnInstances ? info.totalInstances - info.drawnInstances : 0;
      info.culledMeshlets  = info.totalMeshlets > info.drawnMeshlets ? info.totalMeshlets - info.drawnMeshlets : 0;
      info.culledTriangles = info.totalTriangles > info.drawnTriangles ? info.totalTriangles - info.drawnTriangles : 0;
    }

    info.passTimesValid = renderer.passTimesValid();
    info.passTimesMs    = renderer.passTimesMs();
    info.upscalerName   = renderer.dlssModeName();
    info.aoBackendName = ssaoSettings.enabled() ? "On" : "Off";
    info.cloudShadowName = cloudShadowSettings.enabled() ? "On" : "Off";
    info.renderPathName = renderPathName;
    return info;
  }
}

app::CApplication::CApplication()
  : m_window{wnd::WindowParams{.isFullScreen = WINDOW_FULLSCREEN, .windowWidth = WINDOW_WIDTH, .windowHeight = WINDOW_HEIGHT}},
    m_input{m_window.mouse(), m_window.keyboard()},
    m_renderer{m_window.getHwnd(), m_window.windowWidth(), m_window.windowHeight(), m_window.isFullScreen()},
    m_assetManager{m_renderer.resourceManager()},
    m_ecsScene{core::WindowDimensions{.width = m_window.windowWidth(), .height = m_window.windowHeight()}, m_input},
    m_debugOverlay{m_assetManager.fontManager(), core::DebugInfoData{.passNames = m_renderer.passNames()}},
    m_loadingScreen{m_assetManager.fontData(asset::c_defaultFont)},
    m_sceneMenu{m_assetManager.fontData(asset::c_defaultFont)}
{
  m_renderer.init();
  m_ecsScene.init();
  defaultInputRegistration();

  m_pauseHandler  = createEventHandler(&getEventStorage().OnPauseApp, this, &CApplication::onAppPaused);
  m_resumeHandler = createEventHandler(&getEventStorage().OnResumeApp, this, &CApplication::onAppResumed);
}

std::optional<int32> app::CApplication::go()
{
  m_timeOfDayHours = SUN_TIME_OF_DAY_HOURS;
  m_sun            = createSceneSetup(m_ecsScene).sun;
  m_sceneMenu.setScenes(m_assetManager.availableScenes());
  m_sceneMenu.selectPreferred(demoSceneName());
  // Boot into the scene menu: the demo scene used to autoload here (see beginSceneSwitch below),
  // but an app that starts rendering before anything is picked leaves the user no choice.
  m_flow = EAppFlow::Menu;

  while (true)
  {
    if (const auto oEcode = wnd::CWindow::processMessages(); oEcode.has_value())
      return oEcode.value();

    if (m_appPaused)
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
      continue;
    }

    if (m_flow == EAppFlow::Menu)
    {
      m_sceneMenu.handleInput(m_input);
      if (m_sceneMenu.consumeConfirm() && !m_sceneMenu.empty())
      {
        const FString picked{m_sceneMenu.selected()};
        if (picked == m_activeScene && !m_sceneEntities.empty())
          m_flow = EAppFlow::Running;
        else
          beginSceneSwitch(picked);
      }
    }
    else if (m_flow == EAppFlow::Loading)
    {
      if (m_assetManager.loadInProgress())
      {
        if (const auto* pCancel = m_input.keyboardAction(c_cancelLoad); pCancel && pCancel->isTriggered())
          m_assetManager.cancelLoad();
      }

      const auto pollStart = std::chrono::steady_clock::now();
      auto oCreated        = pollSceneLoad(m_ecsScene, m_assetManager, m_activeScene);
      const double pollMs  = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - pollStart).count();
      m_worstLoadSliceMs   = std::max(m_worstLoadSliceMs, static_cast<float>(pollMs));

      if (oCreated.has_value())
      {
        m_sceneEntities = std::move(*oCreated);
        frameCameraOnScene();
        logInfo(
            "Rendered ",
            m_loadFrameCount,
            " frames while scene ",
            m_activeScene,
            " was loading, worst upload slice ",
            static_cast<double>(m_worstLoadSliceMs),
            " ms");
        m_flow = EAppFlow::Running;
      }
      else if (const auto stage = m_assetManager.loadProgress().stage;
               stage == asset::ELoadStage::Failed || stage == asset::ELoadStage::Cancelled)
      {
        logInfo("Scene load finished early: ", m_activeScene, ", last stage: ", asset::loadStageName(stage));
        m_sceneMenu.selectPreferred(m_activeScene);
        m_flow = EAppFlow::Menu;
      }
      else
        ++m_loadFrameCount;
    }
    else if (m_flow == EAppFlow::Running)
    {
      if (const auto* pMenu = m_input.keyboardAction(c_cancelLoad); pMenu && m_escToggle.poll(pMenu->isTriggered()))
      {
        m_sceneMenu.selectPreferred(m_activeScene);
        m_flow = EAppFlow::Menu;
      }
    }

    gameLoop();
  }
}

void app::CApplication::beginSceneSwitch(const FString& name)
{
  for (const auto id : m_sceneEntities)
    m_ecsScene.world().remove(id);
  m_sceneEntities.clear();
  m_sceneBoundsValid = false;

  m_assetManager.cancelLoad();
  m_activeScene      = name;
  beginSceneLoad(m_assetManager, m_activeScene);
  m_loadStartTime    = std::chrono::steady_clock::now();
  m_loadFrameCount   = 0;
  m_worstLoadSliceMs = 0.0f;
  m_flow             = EAppFlow::Loading;
}

void app::CApplication::frameCameraOnScene()
{
  constexpr float pi           = 3.14159265358979323846f;
  constexpr float frameMargin  = 1.25f;
  constexpr float minAspect    = 0.01f;
  constexpr float minHalfAngle = 1e-4f;

  if (m_sceneEntities.empty())
    return;

  auto& world = m_ecsScene.world();
  FVector<Vec4> worldSpheres;
  worldSpheres.reserve(m_sceneEntities.size());
  for (const auto id : m_sceneEntities)
  {
    const auto* pPosition = world.getComponent<ecs::PositionComp>(id);
    const auto* pRotation = world.getComponent<ecs::RotationComp>(id);
    const auto* pRender   = world.getComponent<ecs::RenderComp>(id);
    if (!pPosition || !pRotation || !pRender)
      continue;

    const auto objectMatrix = math::createWorldMatrixTRS(pPosition->position, pRotation->rotation, pRender->scale);
    const auto centerWorld  = Vec4{pRender->sphere.x(), pRender->sphere.y(), pRender->sphere.z(), 1.0f} * objectMatrix;
    const float maxScale    = std::max(pRender->scale.x(), std::max(pRender->scale.y(), pRender->scale.z()));
    worldSpheres.push_back(Vec4{centerWorld.x(), centerWorld.y(), centerWorld.z(), pRender->sphere.w() * maxScale});
  }
  if (worldSpheres.empty())
    return;

  const Vec4 bounds = core::boundsFromSpheres(worldSpheres);
  if (bounds.w() <= 0.0f)
    return;

  // The scene's own extents, from the same world spheres the framing uses: the traced indirect light's
  // probe volume is fitted to them, so the volume covers the scene and never follows the camera.
  m_sceneBoundsMin = Vec4{worldSpheres[0].x() - worldSpheres[0].w(),
                          worldSpheres[0].y() - worldSpheres[0].w(),
                          worldSpheres[0].z() - worldSpheres[0].w(),
                          1.0f};
  m_sceneBoundsMax = Vec4{worldSpheres[0].x() + worldSpheres[0].w(),
                          worldSpheres[0].y() + worldSpheres[0].w(),
                          worldSpheres[0].z() + worldSpheres[0].w(),
                          1.0f};
  for (const auto& sphere : worldSpheres)
  {
    m_sceneBoundsMin = Vec4{std::min(m_sceneBoundsMin.x(), sphere.x() - sphere.w()),
                            std::min(m_sceneBoundsMin.y(), sphere.y() - sphere.w()),
                            std::min(m_sceneBoundsMin.z(), sphere.z() - sphere.w()),
                            1.0f};
    m_sceneBoundsMax = Vec4{std::max(m_sceneBoundsMax.x(), sphere.x() + sphere.w()),
                            std::max(m_sceneBoundsMax.y(), sphere.y() + sphere.w()),
                            std::max(m_sceneBoundsMax.z(), sphere.z() + sphere.w()),
                            1.0f};
  }
  m_sceneBoundsValid = true;
  const Vec3 center{bounds.x(), bounds.y(), bounds.z()};

  const auto cameraId = m_ecsScene.mainCamera();
  auto* pCamPosition  = world.getComponent<ecs::PositionComp>(cameraId);
  auto* pCamRotation  = world.getComponent<ecs::RotationComp>(cameraId);
  auto* pCamLens      = world.getComponent<ecs::PerspectiveCameraComp>(cameraId);
  if (!pCamPosition || !pCamRotation || !pCamLens)
  {
    logError("Failed to frame camera on scene: main camera not found");
    return;
  }

  const Vec3 authoredFacing{m_ecsScene.sceneFacing().x(), 0.0f, m_ecsScene.sceneFacing().z()};
  Vec3 viewDir;
  if (authoredFacing.lengthSq() > 1e-6f)
  {
    // The camera stands where the fronts point and looks back at the scene.
    viewDir = Vec3{-authoredFacing.x(), 0.0f, -authoredFacing.z()}.normalize();
  }
  else
  {
    // Only the yaw of the current rotation is kept: the placement is horizontal, the aim below sets the pitch.
    const auto forward = math::rotatedForwardVec(pCamRotation->rotation);
    viewDir            = Vec3{forward.x(), 0.0f, forward.z()};
    if (viewDir.lengthSq() < 1e-6f)
      viewDir = Vec3{0.0f, 0.0f, 1.0f};
    viewDir = viewDir.normalize();
  }

  const float verticalHalf   = pCamLens->verticalFov * (pi / 360.0f);
  const float horizontalHalf = std::atan(std::tan(verticalHalf) * std::max(pCamLens->viewportAspect, minAspect));
  const float fitHalf        = std::min(verticalHalf, horizontalHalf);
  const float distance       = bounds.w() / std::max(std::tan(fitHalf), minHalfAngle) * frameMargin;

  // Stand a little above the scene centre and aim back at it: a camera sitting exactly at the centre
  // height ends up below the terrain in scenes whose bounds are low.
  const Vec3  cameraPosition = center - viewDir * distance + Vec3{0.0f, bounds.w() * CAMERA_FRAME_ELEVATION, 0.0f};
  const auto  aimRotation    = (center - cameraPosition).normalize().toRotator();

  pCamPosition->position = cameraPosition;
  // A rotator pitch is negative when the camera looks up, while toRotator() reports the pitch of a
  // direction: the sign flips on the way in.
  pCamRotation->rotation = Quat{Rot{-aimRotation.pitch(), aimRotation.yaw(), 0.0f}};

  const float requiredFar = distance + bounds.w() * 2.0f;
  if (pCamLens->zFar < requiredFar)
    pCamLens->zFar = requiredFar;

  logInfo(
      "Framed camera on scene ",
      m_activeScene,
      ": radius ",
      bounds.w(),
      ", distance ",
      distance,
      ", height ",
      pCamPosition->position.y(),
      " (centre ",
      center.y(),
      ")");
}

void app::CApplication::gameLoop()
{
  core::ProfileCpu pf(__FUNCTION__, c_appColor);

  m_timer.startFrame();
  const auto dt = static_cast<float>(m_timer.getDeltaTime());

  m_timeOfDayHours += SUN_TIME_SPEED_HOURS_PER_SECOND * dt;

  // The sun is the only source of light the sky, the environment and the shadows share, so
  // refreshing it here is the whole of the time of day: everything else follows from FrameData.
  m_sun = sunLight(m_timeOfDayHours);

  m_input.update();
  m_renderMode.handleInput(m_input, m_renderer.rayTracingAvailable());

  // A lighting path decides what a pixel's colour means, so the upscaler's history - the previous
  // frames' colours - is dropped with the path rather than blended into the new one's. The resampled
  // direct light needs its own first frames too: before its history exists the shading reads an empty
  // buffer where the sun should be, and the frame comes out unlit. The path's first frames keep the
  // analytic sun the raster paths use, then hand over.
  const auto lightingPath = m_renderMode.lightingPath();
  static auto s_lastLightingPath = lightingPath;
  if (lightingPath != s_lastLightingPath)
  {
    s_lastLightingPath  = lightingPath;
    m_rtDiWarmupFrames  = 8;
    m_renderer.requestUpscalerHistoryReset();
    logInfo("Lighting path changed: the upscaler's history is dropped, the traced direct light warms up");
  }
  if (m_rtDiWarmupFrames > 0)
    --m_rtDiWarmupFrames;

  m_ssaoSettings.handleInput(m_input);
  m_cloudShadowSettings.handleInput(m_input);
  m_upscalerSettings.handleInput(m_input);
  m_ecsScene.update(dt);
  m_debugDraw.update(dt);
  m_debugOverlay.handleInput(m_input);
  m_cullingSettings.handleInput(m_input, m_ecsScene);
  m_debugOverlay.ensureTextTestReady(m_assetManager);

  const auto oTimerResult = m_timer.timerResult();
  m_renderer.setUpscalerMode(m_upscalerSettings.mode());
  // The overlay names the active path step plus the B/H isolation switches, so a screenshot always
  // tells which stages actually shaded it.
  FString renderPathName = m_renderMode.pathName();
  if (m_renderMode.rtPathEnabled())
  {
    if (!m_renderMode.rtDirectEnabled())
      renderPathName += " -DI";
    if (!m_renderMode.rtSunTracedEnabled())
      renderPathName += " -RTsun";
    if (!m_renderMode.rtResamplingEnabled())
      renderPathName += " -NoRS";
    if (!m_upscalerSettings.rayReconstructionEnabled())
      renderPathName += " -NoRR";
    if (!m_renderMode.ddgiEnabled())
      renderPathName += " -NoGI";
    if (!m_renderMode.rtReflectionsEnabled())
      renderPathName += " -NoRefl";
    if (!m_renderMode.rtAOEnabled())
      renderPathName += " -NoAO";
  }
  const auto overlay      = m_debugOverlay.compose(
      buildDebugInfoData(m_ecsScene, m_renderer, m_ssaoSettings, m_cloudShadowSettings, renderPathName.c_str()), oTimerResult, m_renderMode.value());
  const auto cullingFlags = m_cullingSettings.finalizeFlags(m_debugOverlay.visible());

  FVector<core::CharacterRenderPayload> uiCharacters = overlay.characters;
  Vec4 uiPanelRect                                   = overlay.panelRect;

  const auto loadProgress = m_assetManager.loadProgress();
  if (m_flow == EAppFlow::Menu)
  {
    auto menu      = m_sceneMenu.compose();
    uiCharacters   = std::move(menu.characters);
    uiPanelRect    = menu.panelRect;
  }
  else if (isLoadingScreenVisible(loadProgress))
  {
    const auto elapsedMs =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_loadStartTime).count();
    auto loading = m_loadingScreen.compose(loadProgress, m_activeScene, elapsedMs);
    uiCharacters = std::move(loading.characters);
    uiPanelRect  = loading.panelRect;
  }

  const auto& renderQueue = m_ecsScene.renderQueue();
  core::RenderPayload renderInfo{
      .camera             = m_ecsScene.cameraData(),
      .cullingCamera      = m_ecsScene.cullingCameraData(),
      .instanceTransforms = renderQueue.instanceTransforms(),
      .batches            = renderQueue.batches(),
      .characters         = std::move(uiCharacters),
      .debugLines         = m_debugDraw.debugRenderQueue(),
      .lights             = m_ecsScene.lights(),
      .renderMode         = m_renderMode.value(),
      .deferredShading    = m_renderMode.deferredEnabled() || m_renderMode.rtPathEnabled(),
      .cullingFlags       = cullingFlags,
      .gpuStatsEnabled    = m_debugOverlay.visible(),
      .debugPanelRect     = uiPanelRect,
      .sun                = m_sun,
      .ssaoEnabled        = m_ssaoSettings.enabled(),
      .cloudShadowsEnabled = m_cloudShadowSettings.enabled(),
      // The isolation switches (B/H) only bite within the ray traced path: anywhere else both
      // stages stay off exactly as before.
      .rtShadowsEnabled   = m_renderMode.rtPathEnabled() && m_renderMode.rtSunTracedEnabled(),
      .rtDiEnabled        = (m_renderMode.rtPathEnabled() && m_renderMode.rtDirectEnabled()) && m_rtDiWarmupFrames == 0,
      .rtResamplingEnabled = m_renderMode.rtResamplingEnabled(),
      .dlssRayReconstruction = m_upscalerSettings.rayReconstructionEnabled(),
      // The traced indirect light is part of the ray traced path: the rays it traces read the
      // acceleration structure the path keeps current, and the raster paths leave the ambient to the
      // environment cubes exactly as before.
      .ddgiEnabled = m_renderMode.rtPathEnabled() && m_renderMode.ddgiEnabled(),
      .nightLighting = m_renderMode.nightLighting(),
      // The traced reflections are part of the ray traced path: the rays read the acceleration structure
      // the path keeps current, and the raster paths keep the environment cube's specular as before.
      .rtReflectionsEnabled = m_renderMode.rtPathEnabled() && m_renderMode.rtReflectionsEnabled(),
      // The traced occlusion is part of the ray traced path: the rays read the acceleration structure
      // the path keeps current, and the raster paths keep the screen space estimate as before.
      .rtAOEnabled = m_renderMode.rtPathEnabled() && m_renderMode.rtAOEnabled(),
      .ddgiBounceScale = m_renderMode.ddgiBounceScale(),
      .sceneBoundsValid = m_sceneBoundsValid,
      .sceneBoundsMin = m_sceneBoundsMin,
      .sceneBoundsMax = m_sceneBoundsMax};
  m_timer.startGpuDrawing();
  m_renderer.draw(renderInfo);
  m_timer.stopGpuDrawing();
  m_timer.waitFrameLimit();
}

void app::CApplication::defaultInputRegistration()
{
  auto attachKeyboardAction = [&](const FString& name, const unsigned char keyCode)
  {
    input::CKeyboardAction action{name, keyCode};
    m_input.attachKeyboardAction(name, std::move(action));
  };

  attachKeyboardAction(c_moveRight, 'D');
  attachKeyboardAction(c_moveLeft, 'A');
  attachKeyboardAction(c_moveForward, 'W');
  attachKeyboardAction(c_moveBackward, 'S');
  attachKeyboardAction(c_moveUp, 'E');
  attachKeyboardAction(c_moveDown, 'Q');
  attachKeyboardAction(c_acceleration, VK_SHIFT);
  attachKeyboardAction(c_renderModeLit, '1');
  attachKeyboardAction(c_renderModeNight, '2');
  attachKeyboardAction(c_renderModeMeshletsDebug, '3');
  attachKeyboardAction(c_renderModeWireframe, '4');
  attachKeyboardAction(c_renderModeNormalsDebug, '5');
  attachKeyboardAction(c_renderModeHzbDebug, '9');
  attachKeyboardAction(c_renderModeMotionVectors, '0');
  attachKeyboardAction(c_renderModeSsao, 'O');
  attachKeyboardAction(c_renderModeNormalsRt, 'N');
  attachKeyboardAction(c_renderModeRtDebug, 'R');
  attachKeyboardAction(c_renderModeRtdi, 'X');
  attachKeyboardAction(c_renderModeGBuffer, 'G');
  attachKeyboardAction(c_toggleDeferred, 'T');
  attachKeyboardAction(c_toggleDeferredAlt, 'P');
  attachKeyboardAction(c_toggleRtDirect, 'B');
  attachKeyboardAction(c_toggleRtSun, 'H');
  attachKeyboardAction(c_toggleRtResample, 'V');
  attachKeyboardAction(c_toggleRayReconstruction, 'J');
  attachKeyboardAction(c_toggleDdgi, 'L');
  attachKeyboardAction(c_toggleDdgiBounce, 'M');
  attachKeyboardAction(c_toggleRtReflections, 'F');
  attachKeyboardAction(c_toggleRtAO, 'C');
  attachKeyboardAction(c_toggleTextTest, '6');
  attachKeyboardAction(c_toggleOcclusion, '7');
  attachKeyboardAction(c_toggleCullingPreview, '8');
  attachKeyboardAction(c_toggleDebug, VK_OEM_3);
  attachKeyboardAction(c_toggleUpscaler, 'U');
  attachKeyboardAction(c_toggleSsao, 'I');
  attachKeyboardAction(c_toggleCloudShadows, 'K');
  attachKeyboardAction(c_toggleDlaa, 'Y');
  attachKeyboardAction(c_toggleCulling, VK_TAB);
  attachKeyboardAction(c_cancelLoad, VK_ESCAPE);
  attachKeyboardAction(c_sceneMenuUp, VK_UP);
  attachKeyboardAction(c_sceneMenuDown, VK_DOWN);
  attachKeyboardAction(c_sceneMenuConfirm, VK_RETURN);

  input::CMouseAction rotateCamera{c_rotateCamera, input::EMouseInputType::RightButtonClick};
  m_input.attachMouseAction(c_rotateCamera, std::move(rotateCamera));
}