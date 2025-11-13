module;
#include <Core/CheckMacros.h>
module Editor.App;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine;
import Engine.Runtime.Assets.Manager;
import <optional>;
import <memory>;
import <cassert>;
import <string>;
import <format>;


app::CApp::CApp()
{
  wnd::SWindowParams windowParams{};

  m_window = makeUniquePtr<wnd::CWindow>(windowParams);

  m_graphicsEngine = makeUniquePtr<gfx::CGraphicsEngine>(
      m_window->getHwnd(),
      m_window->windowWidth(),
      m_window->windowHeight(),
      m_window->isFullScreen());

  m_assetManager = makeUniquePtr<asset::CAssetManager>(m_graphicsEngine->resourceManager());
  m_scene        = makeUniquePtr<scene::CScene>();
  createTestScene();
}

app::CApp::~CApp() = default;

std::optional<int32> app::CApp::go()
{
  while (true)
  {
    if (const auto oEcode = wnd::CWindow::processMessages(); oEcode.has_value())
      return oEcode.value();

    updateFps();
    m_scene->update(static_cast<float>(m_fpsCounter.getDeltaTime()));
    m_graphicsEngine->drawFrame();
  }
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
  m_scene->createMainCamera(Vec3{0.0f, 50.0f, 0.0f}, Rot{-45.0f, 0.0f, 0.0f});

  auto mesh = m_assetManager->meshManager().builtInPrimitiveMeshHandle(asset::EPrimitiveType::Box);
  if (!mesh.has_value())
    BROKEN_INVARIANT("BOX Mesh not found")

  for (int i = 0; i < 100; ++i)
    for (int j = 0; j < 100; ++j)
      m_scene->createRenderableGameObject(mesh.value(), Vec3{50.0f * i, 50.0f * j, 0.0f});
}