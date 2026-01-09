module;
#include <Core/CheckMacros.h>
module Engine.App;

import Engine.Platform.Window.WindowApp;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Gameplay.Systems.Manager;
import Engine.Runtime.Gameplay.Systems.Tick;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

import <optional>;
import <memory>;
import <cassert>;
import <string>;
import <format>;


app::CApp::CApp()
{
  wnd::SWindowParams windowParams{};

  m_window = makeUniquePtr<wnd::CWindow>(windowParams);

  m_inputController = makeUniquePtr<input::CInputController>(m_window->mouse(), m_window->keyboard());

  m_graphics = makeUniquePtr<gfx::CGraphicsEngine>(
      m_window->getHwnd(),
      m_window->windowWidth(),
      m_window->windowHeight(),
      m_window->isFullScreen());

  m_assetManager = makeUniquePtr<asset::CAssetManager>(m_graphics->gpuBuffersManager());

  auto systemManager = makeUniquePtr<gameplay::CSystemsManager>(*m_inputController);

  m_scene = makeUniquePtr<gameplay::CScene>(std::move(systemManager));
  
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
  updateFps();
  m_scene->update(static_cast<float>(m_fpsCounter.getDeltaTime()));
  m_graphics->drawScene(*m_scene);
}

void app::CApp::updateFps()
{
  if (const auto oFps = m_fpsCounter.calculateFps(); oFps.has_value())
  {
    const auto fps           = oFps.value();
    const auto mspf          = (fps > 0) ? (1000.0 / fps) : 0.0;
    const std::wstring title = std::format(L"FPS: {}  MSPF: {:.3f}", fps, mspf);
    m_window->setTitle(title.c_str());
  }
}

void app::CApp::createTestScene()
{
  m_scene->createMainCamera(Transform{Vec3{0.0f, 0.0f, -6000.0f}, Rot{0.0f, 0.0f, 0.0f}});

  const auto c_objectCount = 50'000;
  const float minCoord = -5000.0f;
  const float maxCoord = 5000.0f;
  
  const auto pBoxMesh = m_assetManager->meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Box);
  for (int i = 0; i < c_objectCount; ++i)
    m_scene->createRenderableGameObject(
        Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
        pBoxMesh);
  
  const auto pCylinder = m_assetManager->meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Cylinder);
  for (int i = 0; i < c_objectCount; ++i)
    m_scene->createRenderableGameObject(
        Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
        pCylinder);
  
  const auto pGeosphere = m_assetManager->meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Geosphere);
  for (int i = 0; i < c_objectCount; ++i)
    m_scene->createRenderableGameObject(
        Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
        pGeosphere);
  
  const auto pGrid = m_assetManager->meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Grid);
  for (int i = 0; i < c_objectCount; ++i)
    m_scene->createRenderableGameObject(
        Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 1.0f}},
        pGrid);
  
  const auto pSphere = m_assetManager->meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Sphere);
  for (int i = 0; i < c_objectCount; ++i)
    m_scene->createRenderableGameObject(
        Transform{math::createRandomVec3(minCoord, maxCoord), Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
        pSphere);
  
}