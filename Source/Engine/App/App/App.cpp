module;
#include <Core/CheckMacros.h>
#include <Core/KeyCode.h>
module Engine.App;

import Engine.Platform.Window.WindowApp;

import Engine.Foundation.Color;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Gameplay.Systems.Manager;
import Engine.Runtime.Gameplay.Systems.Tick;
import Engine.Runtime.Gameplay.Ecs.World;
import Engine.Runtime.Gameplay.Ecs.Component;

import Engine.Runtime.Input.Export;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;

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
  m_fpsCounter.tick();
  m_input.update();
  //updateFps();
  m_ecsScene.update(static_cast<float>(m_fpsCounter.getDeltaTime()));
  m_graphics.draw(m_ecsScene, m_debugInfo.debugText(m_fpsCounter.calculateFps()), m_linesQueue); // TODO: remove test debug lines
}

void app::CApp::updateFps()
{
  if (const auto oFps = m_fpsCounter.calculateFps(); oFps.has_value())
  {
    const auto fps           = oFps.value();
    const auto mspf          = (fps > 0) ? (1000.0 / fps) : 0.0;
    const std::wstring title = std::format(L"FPS: {}  MSPF: {:.3f}", fps, mspf);
    m_window.setTitle(title.c_str());
  }
}

void app::CApp::createTestScene()
{
  using namespace gameplay;
  using namespace ecs;

  auto cameraId = m_ecsScene.world().add<CameraArchetype>(
      PositionComp{Vec3{0.0f, 50.0f, -150.0f}},
      RotationComp{},
      VelocityComp{},
      AngularVelocityComp{},
      PerspectiveCameraComp{}); // TODO: use settings

  m_ecsScene.setMainCamera(cameraId); // takoe. TODO: move entity factory to the scene.

  const auto c_objectCount = 1'000;
  const float minCoord     = -2000.0f;
  const float maxCoord     = 2000.0f;

  const float maxVel = 30.0f;
  const float maxAngVel = 5.0f;

  const float step     = 50.0f;
  const auto pDuckMesh = m_assetManager.meshManager().mesh("Duck");
  for (int i = 0; i < 100; ++i)
    for (int j = 0; j < 100; ++j)
    {
      auto randAngVel =  math::createRandomVec3(-maxAngVel, maxAngVel);
      m_ecsScene.world().add<BaseArchetype>(
          PositionComp{Vec3{i * step, 0.0f, j * step}},
          RotationComp{},
          VelocityComp{math::createRandomVec3(-maxVel, maxVel)},
          AngularVelocityComp{randAngVel.toRotator()},
          RenderComp{.renderItem = pDuckMesh->meshletRenderItem(), .sphere = pDuckMesh->meshletRenderItem().meshBounds, .scale = 0.1f});
    }


  for (int i = 0; i < 5; ++i)
    for (int j = 0; j < 5; ++j)
    {
      // TODO: remove test debug lines
      gfx::SDebugLineRenderItem item;
      item.start     = Vec3{i * step, 0.0f, j * step};
      item.end       = Vec3{i * step, 100.0f, j * step};
      item.thickness = 0.3f;
      item.color     = core::CColor::red().packRGBA();
      m_linesQueue.push_back(item);
    }

  // const auto pBoxMesh = m_assetManager.meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Box);
  // for (int i = 0; i < c_objectCount; ++i)
  //   m_ecsScene.createRenderableGameObject(
  //       Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
  //       pBoxMesh);
  //
  // const auto pCylinder = m_assetManager.meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Cylinder);
  // for (int i = 0; i < c_objectCount; ++i)
  //   m_ecsScene.createRenderableGameObject(
  //       Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
  //       pCylinder);
  //
  // const auto pGeosphere = m_assetManager.meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Geosphere);
  // for (int i = 0; i < c_objectCount; ++i)
  //   m_ecsScene.createRenderableGameObject(
  //       Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
  //       pGeosphere);
  //
  // const auto pGrid = m_assetManager.meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Grid);
  // for (int i = 0; i < c_objectCount; ++i)
  //   m_ecsScene.createRenderableGameObject(
  //       Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 1.0f}},
  //       pGrid);
  //
  // const auto pSphere = m_assetManager.meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Sphere);
  // for (int i = 0; i < c_objectCount; ++i)
  //   m_ecsScene.createRenderableGameObject(
  //       Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
  //       pSphere);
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