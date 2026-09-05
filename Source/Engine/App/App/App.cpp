module;
#include <Core/CheckMacros.h>
#include <Core/KeyCode.h>
#include <Shared/SharedRenderTypes.h>
#include <cmath>
#include <algorithm>
#include <span>
module Engine.App;

import Engine.Platform.Window.WindowApp;

import Engine.Foundation.Color;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Assets.Font.Manager;
import Engine.Runtime.Assets.MeshNames;

import Engine.Runtime.Gameplay.Ecs.World;
import Engine.Runtime.Gameplay.Ecs.Component;

import Engine.Runtime.Input.Export;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Logger;
import Engine.Foundation.EventSystem;
import Engine.Foundation.StringUtils;
import Engine.Foundation.TextTypes;

import Engine.Runtime.Text.Layout;

import Engine.Graphics.RenderResourceManager;

import <optional>;
import <memory>;
import <cassert>;
import <string>;
import <format>;
import <thread>;
import <chrono>;

using namespace ecs;

namespace
{
  void createStaticScene(const asset::CAssetManager& assets, ecs::CScene& scene)
  {
    float step = TEST_SCENE_STEP;
    int num    = TEST_SCENE_GRID_COUNT;
    if (const auto pDuckMesh = assets.mesh(asset::c_duckMeshName))
      for (int column = 0; column < num; ++column)
        for (int row = 0; row < num; ++row)
          scene.createMeshObject(
              *pDuckMesh,
              Vec3{step * static_cast<float>(column), 0.0f, step * static_cast<float>(row)},
              Quat{},
              Vec3{TEST_SCENE_DUCK_SCALE, TEST_SCENE_DUCK_SCALE, TEST_SCENE_DUCK_SCALE});

    if (const auto pHelmetMesh = assets.mesh(asset::c_helmetMeshName))
      for (int column = 0; column < num; ++column)
        for (int row = 0; row < num; ++row)
          scene.createMeshObject(
              *pHelmetMesh,
              Vec3{step * static_cast<float>(column), TEST_SCENE_HELMET_OFFSET_Y, step * static_cast<float>(row)},
              Quat{},
              Vec3{TEST_SCENE_HELMET_SCALE, TEST_SCENE_HELMET_SCALE, TEST_SCENE_HELMET_SCALE});

    if (const auto pSuzanneMesh = assets.mesh(asset::c_suzanneMeshName))
      for (int column = 0; column < num; ++column)
        for (int row = 0; row < num; ++row)
          scene.createMeshObject(
              *pSuzanneMesh,
              Vec3{step * static_cast<float>(column), TEST_SCENE_SUZANNE_OFFSET_Y, step * static_cast<float>(row)},
              Quat{},
              Vec3{TEST_SCENE_SUZANNE_SCALE, TEST_SCENE_SUZANNE_SCALE, TEST_SCENE_SUZANNE_SCALE});
  }

  void createLoadedScene(asset::CAssetManager& assets, ecs::CScene& scene, FStringView sceneName)
  {
    const auto* pLoadedScene = assets.loadScene(sceneName);
    if (!pLoadedScene)
    {
      logWarning("Scene not found: ", sceneName);
      return;
    }

    const auto createdIds = scene.instantiateScene(*pLoadedScene);
    logInfo("Instantiated ", createdIds.size(), " entities from scene ", sceneName);
  }
}

app::CApp::CApp()
  : m_window{wnd::WindowParams{.isFullScreen = WINDOW_FULLSCREEN,
                                .windowWidth = WINDOW_WIDTH,
                                .windowHeight = WINDOW_HEIGHT}},
    m_input{m_window.mouse(), m_window.keyboard()},
    m_renderer{m_window.getHwnd(),
               m_window.windowWidth(),
               m_window.windowHeight(),
               m_window.isFullScreen()},
    m_assetManager{m_renderer.resourceManager()},
    m_ecsScene{core::WindowDimensions{.width = m_window.windowWidth(), .height = m_window.windowHeight()}, m_input},
    m_debugInfo{m_assetManager.fontManager(), core::DebugInfoData{.passNames = m_renderer.passNames()}}
{
  m_renderer.init();
  m_ecsScene.init();
  defaultInputRegistration();
  createTestScene();

  m_pauseHandler  = createEventHandler(&getEventStorage().OnPauseApp, this, &CApp::onAppPaused);
  m_resumeHandler = createEventHandler(&getEventStorage().OnResumeApp, this, &CApp::onAppResumed);
}

std::optional<int32> app::CApp::go()
{
  while (true)
  {
    if (const auto oEcode = wnd::CWindow::processMessages(); oEcode.has_value())
      return oEcode.value();

    if (m_appPaused)
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
      continue;
    }

    gameLoop();
  }
}

void app::CApp::gameLoop()
{
  core::ProfileCpu pf(__FUNCTION__, c_appColor);

  m_timer.startFrame();
  const auto dt = static_cast<float>(m_timer.getDeltaTime());

  m_input.update();
  m_ecsScene.update(dt);

  m_debugDraw.update(dt);

  if (m_input.keyboardAction("RenderMode1")->state() == input::EActionState::Triggered)
    m_renderMode = RENDER_MODE_LIT;
  if (m_input.keyboardAction("RenderMode2")->state() == input::EActionState::Triggered)
    m_renderMode = RENDER_MODE_NIGHT;
  if (m_input.keyboardAction("RenderMode3")->state() == input::EActionState::Triggered)
    m_renderMode = RENDER_MODE_MESHLET_COLOR;
  if (m_input.keyboardAction("RenderMode4")->state() == input::EActionState::Triggered)
    m_renderMode = RENDER_MODE_WIREFRAME;
  if (m_input.keyboardAction("RenderMode5")->state() == input::EActionState::Triggered)
    m_renderMode = RENDER_MODE_NORMALS;

  const auto debugToggleHeld = m_input.keyboardAction("ToggleDebug")->state() == input::EActionState::Triggered;
  if (debugToggleHeld && !m_debugTogglePrev)
    m_showDebugInfo = !m_showDebugInfo;
  m_debugTogglePrev = debugToggleHeld;

  const auto cullingToggleHeld = m_input.keyboardAction("ToggleCulling")->state() == input::EActionState::Triggered;
  if (cullingToggleHeld && !m_cullingTogglePrev)
  {
    constexpr uint32 c_allCullingFlags = CULL_FLAG_CPU | CULL_FLAG_GPU_INSTANCE | CULL_FLAG_GPU_MESHLET | CULL_FLAG_GPU_OCCLUSION_HZB;
    m_cullingFlags = (m_cullingFlags != 0) ? 0u : c_allCullingFlags;
    m_ecsScene.setCpuCullingEnabled((m_cullingFlags & CULL_FLAG_CPU) != 0);
  }
  m_cullingTogglePrev = cullingToggleHeld;

  const auto occlusionToggleHeld = m_input.keyboardAction("ToggleOcclusion")->state() == input::EActionState::Triggered;
  if (occlusionToggleHeld && !m_occlusionTogglePrev)
    m_cullingFlags ^= CULL_FLAG_GPU_OCCLUSION_HZB;
  m_occlusionTogglePrev = occlusionToggleHeld;

  const auto previewToggleHeld = m_input.keyboardAction("ToggleCullingPreview")->state() == input::EActionState::Triggered;
  if (previewToggleHeld && !m_cullingPreviewTogglePrev)
  {
    m_cullingPreviewActive = !m_cullingPreviewActive;
    if (m_cullingPreviewActive)
      m_ecsScene.freezeCullingCamera();
    else
      m_ecsScene.unfreezeCullingCamera();
  }
  m_cullingPreviewTogglePrev = previewToggleHeld;

  const auto textTestToggleHeld = m_input.keyboardAction("ToggleTextTest")->state() == input::EActionState::Triggered;
  if (textTestToggleHeld && !m_textTestTogglePrev)
    m_showTextTest = !m_showTextTest;
  m_textTestTogglePrev = textTestToggleHeld;

  const auto oTimerResult = m_timer.timerResult();
  auto screenText = m_showDebugInfo ? m_debugInfo.debugText(debugInfoData(), oTimerResult, m_renderMode) : FVector<core::CharacterRenderPayload>{};
  Vec4 panelRect = m_showDebugInfo ? m_debugInfo.debugPanelRect() : Vec4{};

  if (m_showTextTest)
  {
    if (!m_textTestReady)
    {
      buildTextTest();
      m_textTestReady = true;
    }

    screenText.append_range(m_textTestGlyphs);

    if (m_showDebugInfo)
    {
      const float left   = std::min(panelRect.x(), m_textTestRect.x());
      const float top    = std::min(panelRect.y(), m_textTestRect.y());
      const float right  = std::max(panelRect.x() + panelRect.z(), m_textTestRect.x() + m_textTestRect.z());
      const float bottom = std::max(panelRect.y() + panelRect.w(), m_textTestRect.y() + m_textTestRect.w());
      panelRect          = Vec4{left, top, right - left, bottom - top};
    }
    else
    {
      panelRect = m_textTestRect;
    }
  }

  const auto& renderQueue = m_ecsScene.renderQueue();
  uint32 cullingFlags = m_cullingFlags;
  if (m_cullingPreviewActive)
    cullingFlags |= CULL_FLAG_CULLING_PREVIEW;
  if (m_showDebugInfo)
    cullingFlags |= CULL_FLAG_GPU_STATS;

  core::SceneRenderInfo renderInfo{.camera = m_ecsScene.cameraData(),
                                   .cullingCamera = m_ecsScene.cullingCameraData(),
                                   .instanceTransforms = renderQueue.instanceTransforms(),
                                   .batches = renderQueue.batches(),
                                   .characters = screenText,
                                   .debugLines = m_debugDraw.debugRenderQueue(),
                                   .lights = m_ecsScene.lights(),
                                   .renderMode = m_renderMode,
                                   .cullingFlags = cullingFlags,
                                   .gpuStatsEnabled = m_showDebugInfo,
                                   .debugPanelRect = panelRect,
                                   .sun = m_sun};
  m_timer.startGpuDrawing();
  m_renderer.draw(renderInfo);
  m_timer.stopGpuDrawing();
  m_timer.waitFrameLimit();
}

core::DebugInfoData app::CApp::debugInfoData() const
{
  core::DebugInfoData info{};
  info.entityCount = static_cast<uint32>(m_ecsScene.entityCount());
  info.cameraPosition       = m_ecsScene.cameraPosition();
  info.cameraRotationDegrees = m_ecsScene.cameraRotationDegrees();

  const auto& resources = m_renderer.resourceManager();
  const auto gpu        = m_renderer.gpuMemoryInfo();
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
  info.totalInstances   = static_cast<uint32>(m_ecsScene.renderQueue().instanceTransforms().size());
  if (info.gpuCountersValid)
  {
    const auto& counters = resources.gpuCounters();
    info.totalMeshlets     = counters.totalMeshlets;
    info.totalTriangles    = counters.totalTriangles;
    info.drawnInstances    = counters.visibleInstances;
    info.drawnMeshlets     = counters.drawnMeshlets;
    info.drawnTriangles    = counters.drawnTriangles;
    info.occludedMeshlets  = counters.occludedMeshlets;

    info.culledInstances = info.totalInstances > info.drawnInstances ? info.totalInstances - info.drawnInstances : 0;
    info.culledMeshlets  = info.totalMeshlets > info.drawnMeshlets ? info.totalMeshlets - info.drawnMeshlets : 0;
    info.culledTriangles = info.totalTriangles > info.drawnTriangles ? info.totalTriangles - info.drawnTriangles : 0;
  }

  info.passTimesValid = m_renderer.passTimesValid();
  info.passTimesMs    = m_renderer.passTimesMs();
  return info;
}

void app::CApp::createTestScene()
{
  core::ProfileCpu pf(__FUNCTION__, c_appColor);

  auto cameraId = m_ecsScene.createCamera(
      Vec3{CAMERA_START_POS_X, CAMERA_START_POS_Y, CAMERA_START_POS_Z},
      Quat{Rot{0.0f, CAMERA_START_YAW_DEGREES, 0.0f}},
      PerspectiveCameraComp{.zNear = CAMERA_Z_NEAR, .zFar = CAMERA_Z_FAR, .verticalFov = CAMERA_FOV_DEGREES});
  m_ecsScene.setMainCamera(cameraId);

  const auto sunDirection = Vec3{SUN_DIRECTION_X, SUN_DIRECTION_Y, SUN_DIRECTION_Z}.normalize();
  m_sun.directionAndIntensity = Vec4{sunDirection.x(), sunDirection.y(), sunDirection.z(), SUN_INTENSITY};
  m_sun.colorAndPadding       = Vec4{SUN_COLOR_R, SUN_COLOR_G, SUN_COLOR_B, 0.0f};

createLoadedScene(m_assetManager, m_ecsScene, "bistro");
}

void app::CApp::buildTextTest()
{
  core::ProfileCpu pf(__FUNCTION__, c_appColor);

  // Full font chain: default font first, then all loaded fonts
  const auto loadedNames = m_assetManager.fontManager().loadedFontNames();

  FVector<const core::FontData*> fontChain;
  fontChain.reserve(loadedNames.size());
  const auto& defaultFont = m_assetManager.fontData(asset::c_defaultFont);
  fontChain.push_back(&defaultFont);
  for (const auto& name : loadedNames)
  {
    const auto* font = &m_assetManager.fontData(name);
    if (std::ranges::find(fontChain, font) == fontChain.end())
      fontChain.push_back(font);
  }

  struct TestLine
  {
    FU32String text;
    float fontSize;
    const core::FontData* font;
  };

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

  // Every font gets a name line and a uniform ASCII sample (letters and digits only) so that
  // fonts with broken glyph loading are easy to spot
  for (const auto* font : fontChain)
  {
    FU32String nameLine = U"== ";
    appendU32Text(nameLine, font->name);
    nameLine += U" ==";
    lines.push_back(TestLine{std::move(nameLine), 36.0f, font});

    lines.push_back(TestLine{
        U"ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz 0123456789 @ ",
        48.0f,
        font});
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
    // Each line draws with its chosen font first, then falls back through the rest of the chain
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

void app::CApp::defaultInputRegistration()
{
  input::CKeyboardAction moveRight{"MoveRight", input::EKeyboardInputType::ButtonDown, 'D'};
  m_input.attachKeyboardAction("MoveRight", std::move(moveRight));

  input::CKeyboardAction moveLeft{"MoveLeft", input::EKeyboardInputType::ButtonDown, 'A'};
  m_input.attachKeyboardAction("MoveLeft", std::move(moveLeft));

  input::CKeyboardAction moveForward{"MoveForward", input::EKeyboardInputType::ButtonDown, 'W'};
  m_input.attachKeyboardAction("MoveForward", std::move(moveForward));

  input::CKeyboardAction moveBackward{"MoveBackward", input::EKeyboardInputType::ButtonDown, 'S'};
  m_input.attachKeyboardAction("MoveBackward", std::move(moveBackward));

  input::CKeyboardAction moveUp{"moveUp", input::EKeyboardInputType::ButtonDown, 'E'};
  m_input.attachKeyboardAction("moveUp", std::move(moveUp));

  input::CKeyboardAction moveDown{"moveDown", input::EKeyboardInputType::ButtonDown, 'Q'};
  m_input.attachKeyboardAction("moveDown", std::move(moveDown));

  input::CKeyboardAction acceleration{"Acceleration", input::EKeyboardInputType::ButtonDown, VK_SHIFT};
  m_input.attachKeyboardAction("Acceleration", std::move(acceleration));

  input::CKeyboardAction renderMode1{"RenderMode1", input::EKeyboardInputType::ButtonDown, '1'};
  m_input.attachKeyboardAction("RenderMode1", std::move(renderMode1));

  input::CKeyboardAction renderMode2{"RenderMode2", input::EKeyboardInputType::ButtonDown, '2'};
  m_input.attachKeyboardAction("RenderMode2", std::move(renderMode2));

  input::CKeyboardAction renderMode3{"RenderMode3", input::EKeyboardInputType::ButtonDown, '3'};
  m_input.attachKeyboardAction("RenderMode3", std::move(renderMode3));

  input::CKeyboardAction renderMode4{"RenderMode4", input::EKeyboardInputType::ButtonDown, '4'};
  m_input.attachKeyboardAction("RenderMode4", std::move(renderMode4));

  input::CKeyboardAction renderMode5{"RenderMode5", input::EKeyboardInputType::ButtonDown, '5'};
  m_input.attachKeyboardAction("RenderMode5", std::move(renderMode5));

  input::CKeyboardAction toggleDebug{"ToggleDebug", input::EKeyboardInputType::ButtonDown, VK_OEM_3};
  m_input.attachKeyboardAction("ToggleDebug", std::move(toggleDebug));

  input::CKeyboardAction toggleCulling{"ToggleCulling", input::EKeyboardInputType::ButtonDown, VK_TAB};
  m_input.attachKeyboardAction("ToggleCulling", std::move(toggleCulling));

  input::CKeyboardAction toggleOcclusion{"ToggleOcclusion", input::EKeyboardInputType::ButtonDown, '7'};
  m_input.attachKeyboardAction("ToggleOcclusion", std::move(toggleOcclusion));

  input::CKeyboardAction toggleCullingPreview{"ToggleCullingPreview", input::EKeyboardInputType::ButtonDown, '8'};
  m_input.attachKeyboardAction("ToggleCullingPreview", std::move(toggleCullingPreview));

  input::CKeyboardAction toggleTextTest{"ToggleTextTest", input::EKeyboardInputType::ButtonDown, '6'};
  m_input.attachKeyboardAction("ToggleTextTest", std::move(toggleTextTest));

  input::CMouseAction rotateCamera{"rotateCamera", input::EMouseInputType::RightButtonClick};
  m_input.attachMouseAction("rotateCamera", std::move(rotateCamera));
}