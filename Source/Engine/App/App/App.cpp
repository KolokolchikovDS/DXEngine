module;
#include <Core/CheckMacros.h>
#include <Core/KeyCode.h>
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

import <optional>;
import <memory>;
import <cassert>;
import <string>;
import <format>;


app::CApp::CApp()
  : m_window{wnd::SWindowParams{}},
    m_input{m_window.mouse(), m_window.keyboard()},
    m_graphics{m_window.getHwnd(),
               m_window.windowWidth(),
               m_window.windowHeight(),
               m_window.isFullScreen()},
    m_assetManager{m_graphics.gpuBuffersManager()},
    m_ecsScene{core::SWindowDimensions{.width = m_window.windowWidth(), .height = m_window.windowHeight()}, m_input},
    m_debugInfo{m_assetManager.fontManager(), m_ecsScene, m_graphics}
{
  defaultInputRegistration();
  createTestScene();
}

app::CApp::~CApp() = default;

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

  m_graphics.beginFrame();
  m_fpsCounter.tick();
  m_input.update();
  m_ecsScene.update(static_cast<float>(m_fpsCounter.getDeltaTime()));

  const auto debugText = m_debugInfo.debugText(m_fpsCounter.calculateFps());
  m_graphics.updateGfxResources(m_ecsScene, debugText, m_linesQueue);
  m_graphics.draw(m_ecsScene, debugText, m_linesQueue);
}

void app::CApp::createTestScene()
{
  core::ProfileCpu pf(__FUNCTION__, c_appColor);

  using namespace ecs;

  auto cameraId = m_ecsScene.world().add<CameraArchetype>(
      PositionComp{Vec3{0.0f, 50.0f, -150.0f}},
      RotationComp{},
      VelocityComp{},
      AngularVelocityComp{},
      PerspectiveCameraComp{}); // TODO: use settings

  m_ecsScene.setMainCamera(cameraId); // takoe. TODO: move entity factory to the scene.

  const float maxVel    = 30.0f;
  const float maxAngVel = 5.0f;
  const float pos       = 3000.0f;

  // if (const auto pDuckMesh = m_assetManager.meshManager().mesh(asset::c_duckMeshName); pDuckMesh)
  // {
  //   for (int i = 0; i < 200; ++i)
  //     for (int j = 0; j < 200; ++j)
  //     {
  //       auto randAngVel = math::createRandomVec3(-maxAngVel, maxAngVel);
  //       m_ecsScene.world().add<BaseArchetype>(
  //           PositionComp{math::createRandomVec3(-pos, pos)},
  //           RotationComp{},
  //           VelocityComp{math::createRandomVec3(-maxVel, maxVel)},
  //           AngularVelocityComp{randAngVel.toRotator()},
  //           RenderComp{.sphere = pDuckMesh->bounds(), .meshId = pDuckMesh->gpuId(), .materialId = {}, .scale = 0.1f});
  //     }
  // }
  //
  // if (const auto pHelmetMesh = m_assetManager.meshManager().mesh(asset::c_helmetMeshName); pHelmetMesh)
  // {
  //   for (int i = 0; i < 100; ++i)
  //     for (int j = 0; j < 100; ++j)
  //     {
  //       auto randAngVel = math::createRandomVec3(-maxAngVel, maxAngVel);
  //       m_ecsScene.world().add<BaseArchetype>(
  //           PositionComp{math::createRandomVec3(-pos, pos)},
  //           RotationComp{},
  //           VelocityComp{math::createRandomVec3(-maxVel, maxVel)},
  //           AngularVelocityComp{randAngVel.toRotator()},
  //           RenderComp{.sphere = pHelmetMesh->bounds(), .meshId = pHelmetMesh->gpuId(), .materialId = {}, .scale = 10.f});
  //     }
  // }
  //
  // if (const auto pSuzanneMesh = m_assetManager.meshManager().mesh(asset::c_suzanneMeshName); pSuzanneMesh)
  // {
  //   for (int i = 0; i < 100; ++i)
  //     for (int j = 0; j < 100; ++j)
  //     {
  //       auto randAngVel = math::createRandomVec3(-maxAngVel, maxAngVel);
  //       m_ecsScene.world().add<BaseArchetype>(
  //           PositionComp{math::createRandomVec3(-pos, pos)},
  //           RotationComp{},
  //           VelocityComp{math::createRandomVec3(-maxVel, maxVel)},
  //           AngularVelocityComp{randAngVel.toRotator()},
  //           RenderComp{.sphere = pSuzanneMesh->bounds(), .meshId = pSuzanneMesh->gpuId(), .materialId = {}, .scale = 10.f});
  //     }
  // }

  if (const auto pShibaMesh = m_assetManager.meshManager().mesh(asset::c_shibaName); pShibaMesh)
  {
    for (int i = 0; i < 100; ++i)
      for (int j = 0; j < 100; ++j)
      {
        auto randAngVel = math::createRandomVec3(-maxAngVel, maxAngVel);
        m_ecsScene.world().add<BaseArchetype>(
            PositionComp{math::createRandomVec3(-pos, pos)},
            RotationComp{},
            VelocityComp{math::createRandomVec3(-maxVel, maxVel)},
            AngularVelocityComp{randAngVel.toRotator()},
            RenderComp{.sphere = pShibaMesh->bounds(), .meshId = pShibaMesh->gpuId(), .materialId = {}, .scale = 1.f});
      }
  }
  
  // for (int i = 0; i < 5; ++i)
  //   for (int j = 0; j < 5; ++j)
  //   {
  //     // TODO: remove test debug lines
  //     gfx::SDebugLineRenderItem item;
  //     item.start     = Vec3{i * pos, 0.0f, j * pos};
  //     item.end       = Vec3{i * pos, 100.0f, j * pos};
  //     item.thickness = 0.3f;
  //     item.color     = core::CColor::red().packRGBA();
  //     m_linesQueue.push_back(item);
  //   }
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

  input::CMouseAction rotateCamera{"rotateCamera", input::EMouseInputType::RightButtonClick};
  m_input.attachMouseAction("rotateCamera", std::move(rotateCamera));
}