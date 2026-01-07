module;
#include <Core/CheckMacros.h>
module Engine.App;

import Engine.Platform.Window.WindowApp;

import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Gameplay.Systems.Manager;
import Engine.Runtime.Gameplay.Systems.Tick;

import Engine.Runtime.Text.Layout;

import Engine.Foundation.TextTypes;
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


  
  text::STextLayoutOptions o1{};
  o1.startPosition = Vec2{20.0f, 100.0f};
  o1.fontSize = 64.0f;
  auto q1 = text::bakeText(FU32String{U"1234567890!?#$%^&*()_+=[]{}<>/"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o1);

  text::STextLayoutOptions o2{};
  o2.startPosition = Vec2{20.0f, 200.0f};
  o2.fontSize = 96.0f;
  auto q2 = text::bakeText(FU32String{U"1234567890!?#$%^&*()_+=[]{}<>/"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o2);

  text::STextLayoutOptions o3{};
  o3.startPosition = Vec2{20.0f, 250.0f};
  o3.fontSize = 16.0f;
  auto q3 = text::bakeText(FU32String{U"qwertyuiopasdfghjklzxcvbnm1234567890[]{}()-+*;,./'?"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o3);

  text::STextLayoutOptions o8{};
  o8.startPosition = Vec2{20.0f, 300.0f};
  o8.fontSize = 20.0f;
  auto q8 = text::bakeText(FU32String{U"qwertyuiopasdfghjklzxcvbnm1234567890[]{}()-+*;,./'?"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o8);

  text::STextLayoutOptions o9{};
  o9.startPosition = Vec2{20.0f, 350.0f};
  o9.fontSize = 24.0f;
  auto q9 = text::bakeText(FU32String{U"qwertyuiopasdfghjklzxcvbnm1234567890[]{}()-+*;,./'?"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o9);

  text::STextLayoutOptions o4{};
  o4.startPosition = Vec2{20.0f, 500.0f};
  o4.fontSize = 128.0f;
  auto q4 = text::bakeText(FU32String{U"QWERTYUIOP"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o4);

  text::STextLayoutOptions o5{};
  o5.startPosition = Vec2{20.0f, 600.0f};
  o5.fontSize = 128.0f;
  auto q5 = text::bakeText(FU32String{U"ASDFGHJKL"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o5);

  text::STextLayoutOptions o6{};
  o6.startPosition = Vec2{20.0f, 700.0f};
  o6.fontSize = 128.0f;
  auto q6 = text::bakeText(FU32String{U"ZXCVBNM<>?,./"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o6);

  text::STextLayoutOptions o7{};
  o7.startPosition = Vec2{20.0f, 800.0f};
  o7.fontSize = 128.0f;
  auto q7 = text::bakeText(FU32String{U"qwertyuiop"}, m_assetManager->fontManager().fontData(asset::c_testFontName), o7);


  FVector<core::SCharacterRenderInfo>  queue;
  queue.append_range(q1);
  queue.append_range(q2);
  queue.append_range(q3);
  queue.append_range(q4);
  queue.append_range(q5);
  queue.append_range(q6);
  queue.append_range(q7);
  queue.append_range(q8);
  queue.append_range(q9);
  m_graphics->gpuBuffersManager().textBuffers().textRenderQueueBuffer.updateBufferData(0, queue);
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