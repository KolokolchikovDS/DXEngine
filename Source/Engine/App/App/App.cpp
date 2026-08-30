module;
#include <Core/CheckMacros.h>
#include <Core/KeyCode.h>
#include <Shared/SharedRenderTypes.h>
#include <cmath>
#include <algorithm>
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

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RHI.DX12.MemoryInfo;

import <optional>;
import <memory>;
import <cassert>;
import <string>;
import <format>;

using namespace ecs;

namespace
{
  void createDynamicScene(const asset::CAssetManager& assets, ecs::CScene& scene)
  {
    const float maxVel    = 30.0f;
    const float maxAngVel = 5.0f;
    const float pos       = 10000.0f;
    const int count       = 300;

    if (const auto pDuckMesh = assets.mesh(asset::c_duckMeshName))
    {
      for (int i = 0; i < count; ++i)
        for (int j = 0; j < count; ++j)
        {
          auto randAngVel = math::createRandomVec3(-maxAngVel, maxAngVel);
          scene.world().add<BaseArchetype>(
              PositionComp{math::createRandomVec3(-pos, pos)},
              RotationComp{},
              VelocityComp{math::createRandomVec3(-maxVel, maxVel)},
              AngularVelocityComp{randAngVel.toRotator()},
              RenderComp{.sphere = pDuckMesh->bounds(), .meshId = pDuckMesh->gpuId(), .materialId = {}, .scale = 0.1f});
        }
    }

    if (const auto pHelmetMesh = assets.mesh(asset::c_helmetMeshName))
    {
      for (int i = 0; i < count; ++i)
        for (int j = 0; j < count; ++j)
        {
          auto randAngVel = math::createRandomVec3(-maxAngVel, maxAngVel);
          scene.world().add<BaseArchetype>(
              PositionComp{math::createRandomVec3(-pos, pos)},
              RotationComp{},
              VelocityComp{math::createRandomVec3(-maxVel, maxVel)},
              AngularVelocityComp{randAngVel.toRotator()},
              RenderComp{.sphere = pHelmetMesh->bounds(), .meshId = pHelmetMesh->gpuId(), .materialId = {}, .scale = 10.f});
        }
    }

    if (const auto pSuzanneMesh = assets.mesh(asset::c_suzanneMeshName))
    {
      for (int i = 0; i < count; ++i)
        for (int j = 0; j < count; ++j)
        {
          auto randAngVel = math::createRandomVec3(-maxAngVel, maxAngVel);
          scene.world().add<BaseArchetype>(
              PositionComp{math::createRandomVec3(-pos, pos)},
              RotationComp{},
              VelocityComp{math::createRandomVec3(-maxVel, maxVel)},
              AngularVelocityComp{randAngVel.toRotator()},
              RenderComp{.sphere = pSuzanneMesh->bounds(), .meshId = pSuzanneMesh->gpuId(), .materialId = {}, .scale = 10.f});
        }
    }
  }

  void createStaticScene(const asset::CAssetManager& assets, ecs::CScene& scene)
  {
    float step = 50.0f;
    int num    = 200;
    if (const auto pDuckMesh = assets.mesh(asset::c_duckMeshName))
      for (int i = 0; i < num; ++i)
        for (int j = 0; j < num; ++j)
          scene.world().add<BaseArchetype>(
              PositionComp{Vec3{step * static_cast<float>(i), 0.0f, step * static_cast<float>(j)}},
              RotationComp{},
              VelocityComp{},
              AngularVelocityComp{},
              RenderComp{.sphere = pDuckMesh->bounds(), .meshId = pDuckMesh->gpuId(), .materialId = {}, .scale = 0.1f});

    if (const auto pHelmetMesh = assets.mesh(asset::c_helmetMeshName))
      for (int i = 0; i < num; ++i)
        for (int j = 0; j < num; ++j)
          scene.world().add<BaseArchetype>(
              PositionComp{Vec3{step * static_cast<float>(i), 100.0f, step * static_cast<float>(j)}},
              RotationComp{},
              VelocityComp{},
              AngularVelocityComp{},
              RenderComp{.sphere = pHelmetMesh->bounds(), .meshId = pHelmetMesh->gpuId(), .materialId = {}, .scale = 10.f});

    if (const auto pSuzanneMesh = assets.mesh(asset::c_suzanneMeshName))
      for (int i = 0; i < num; ++i)
        for (int j = 0; j < num; ++j)
          scene.world().add<BaseArchetype>(
              PositionComp{Vec3{step * static_cast<float>(i), 200.0f, step * static_cast<float>(j)}},
              RotationComp{},
              VelocityComp{},
              AngularVelocityComp{},
              RenderComp{.sphere = pSuzanneMesh->bounds(), .meshId = pSuzanneMesh->gpuId(), .materialId = {}, .scale = 10.f});
  }
}

app::CApp::CApp()
  : m_window{wnd::SWindowParams{.isFullScreen = WINDOW_FULLSCREEN,
                                .windowWidth = WINDOW_WIDTH,
                                .windowHeight = WINDOW_HEIGHT}},
    m_input{m_window.mouse(), m_window.keyboard()},
    m_renderer{m_window.getHwnd(),
               m_window.windowWidth(),
               m_window.windowHeight(),
               m_window.isFullScreen()},
    m_assetManager{m_renderer.gpuBuffersManager()},
    m_ecsScene{core::WindowDimensions{.width = m_window.windowWidth(), .height = m_window.windowHeight()}, m_input},
    m_debugInfo{m_assetManager.fontManager(), core::DebugInfoData{.passNames = m_renderer.passNames()}}
{
  m_renderer.init();
  m_ecsScene.init();
  defaultInputRegistration();
  createTestScene();
}

std::optional<int32> app::CApp::go()
{
  while (true)
  {
    if (const auto oEcode = wnd::CWindow::processMessages(); oEcode.has_value())
      return oEcode.value();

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
    m_renderMode = RENDER_MODE_MESHLET_COLOR;
  if (m_input.keyboardAction("RenderMode3")->state() == input::EActionState::Triggered)
    m_renderMode = RENDER_MODE_WIREFRAME;
  if (m_input.keyboardAction("RenderMode4")->state() == input::EActionState::Triggered)
    m_renderMode = RENDER_MODE_NORMALS;

  const auto debugToggleHeld = m_input.keyboardAction("ToggleDebug")->state() == input::EActionState::Triggered;
  if (debugToggleHeld && !m_debugTogglePrev)
    m_showDebugInfo = !m_showDebugInfo;
  m_debugTogglePrev = debugToggleHeld;

  const auto oTimerResult = m_timer.timerResult();
  const auto debugText    = m_showDebugInfo ? m_debugInfo.debugText(debugInfoData(), oTimerResult, m_renderMode) : FVector<core::CharacterRenderPayload>{};

  const auto& renderQueue = m_ecsScene.renderQueue();
  core::SceneRenderInfo renderInfo{.camera = m_ecsScene.cameraData(),
                                   .instanceData = renderQueue.instanceData(),
                                   .batches = renderQueue.batches(),
                                   .characters = debugText,
                                   .debugLines = m_debugDraw.debugRenderQueue(),
                                   .lights = m_ecsScene.lights(),
                                   .renderMode = m_renderMode,
                                   .gpuStatsEnabled = m_showDebugInfo,
                                   .debugPanelRect = m_showDebugInfo ? m_debugInfo.debugPanelRect() : Vec4{},
                                   .sun = m_sun};
  m_timer.startGpuDrawing();
  m_renderer.draw(renderInfo);
  m_timer.stopGpuDrawing();
}

core::DebugInfoData app::CApp::debugInfoData() const
{
  core::DebugInfoData info{};
  info.entityCount = static_cast<uint32>(m_ecsScene.entityCount());

  const auto& resources = m_renderer.gpuBuffersManager();
  const auto gpu        = resources.gpuMemoryInfo();
  info.gpuLocalUsageBytes  = gpu.localUsageBytes;
  info.gpuLocalBudgetBytes = gpu.localBudgetBytes;

  info.bufferMemoryBytes          = resources.bufferMemoryBytes();
  info.transientBufferMemoryBytes = resources.transientBufferMemoryBytes();
  info.renderTargetMemoryBytes    = resources.renderTargetMemoryBytes();
  info.textureMemoryBytes         = resources.textureMemoryBytes();
  info.meshCount                  = static_cast<uint32>(resources.meshCount());
  info.materialCount              = static_cast<uint32>(resources.materialCount());
  info.textureCount               = static_cast<uint32>(resources.textureCount());

  info.gpuCountersValid = resources.gpuCountersValid();
  if (info.gpuCountersValid)
  {
    const auto& counters = resources.gpuCounters();
    info.visibleInstances  = counters.visibleInstances;
    info.visibleMeshlets   = counters.visibleMeshlets;
    info.triangles         = counters.triangles;
    info.meshletCandidates = counters.meshletCandidates;
  }

  info.passTimesValid = m_renderer.passTimesValid();
  info.passTimesMs    = m_renderer.passTimesMs();
  return info;
}

void app::CApp::createTestScene()
{
  core::ProfileCpu pf(__FUNCTION__, c_appColor);

  auto cameraId = m_ecsScene.world().add<CameraArchetype>(
      PositionComp{Vec3{CAMERA_START_POS_X, CAMERA_START_POS_Y, CAMERA_START_POS_Z}},
      RotationComp{},
      VelocityComp{},
      AngularVelocityComp{},
      PerspectiveCameraComp{.zNear = CAMERA_Z_NEAR, .zFar = CAMERA_Z_FAR, .verticalFov = CAMERA_FOV_DEGREES});
m_ecsScene.setMainCamera(cameraId); // takoe. TODO: move entity factory to the scene.

  const auto sunDirection = Vec3{SUN_DIRECTION_X, SUN_DIRECTION_Y, SUN_DIRECTION_Z}.normalize();
  m_sun.directionAndIntensity = Vec4{sunDirection.x(), sunDirection.y(), sunDirection.z(), SUN_INTENSITY};
  m_sun.colorAndPadding       = Vec4{SUN_COLOR_R, SUN_COLOR_G, SUN_COLOR_B, 0.0f};

  createStaticScene(m_assetManager, m_ecsScene);
  //createDynamicScene(m_assetManager, m_ecsScene);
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

  input::CKeyboardAction toggleDebug{"ToggleDebug", input::EKeyboardInputType::ButtonDown, VK_OEM_3};
  m_input.attachKeyboardAction("ToggleDebug", std::move(toggleDebug));

  input::CMouseAction rotateCamera{"rotateCamera", input::EMouseInputType::RightButtonClick};
  m_input.attachMouseAction("rotateCamera", std::move(rotateCamera));
}