module;
#include <Core/CheckMacros.h>
module Engine.App;
import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import Engine.Runtime.Assets.Manager;
import Engine.Runtime.Systems.Manager;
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

  m_assetManager = makeUniquePtr<asset::CAssetManager>(m_graphics->geoManager());

  auto systemManager = makeUniquePtr<sys::CSystemsManager>(m_graphics->instanceDataManager());

  m_scene = makeUniquePtr<scene::CScene>(std::move(systemManager));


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
  m_scene->createMainCamera(Transform{Vec3{0.0f, 0.0f, -200.0f}, Rot{0.0f, 0.0f, 0.0f}});

  auto pMesh = m_assetManager->meshManager().builtInPrimitiveMesh(asset::EPrimitiveType::Box);
  if (!pMesh)
    BROKEN_INVARIANT("BOX Mesh not found")

  for (int i = 0; i < 100; ++i)
    for (int j = 0; j < 100; ++j)
      m_scene->createRenderableGameObject(
          Transform{Vec3{20.0f * i, 20.0f * j, 0.0f}, Rot{}, Vec3{10.0f, 10.0f, 10.0f}},
          pMesh->renderItem());
}