module;
#include <tbb/tbb.h>
#include <Shared/SharedRenderTypes.h>
#include <string_view>
export module Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Foundation.RenderTypes;

import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Gameplay.Ecs.Archetype;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.Archetypes;
import Engine.Runtime.Gameplay.Ecs.World;
import Engine.Runtime.Gameplay.Ecs.SceneFactory;
import Engine.Runtime.Input.System;

import Engine.Foundation.EntityId;
import Engine.Foundation.IdsExport;
import Engine.Runtime.Gameplay.Ecs.RenderQueue;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Math;



namespace ecs
{
  using namespace std::literals;
  constexpr auto c_archName1  = "BaseArchetype"sv;
  constexpr auto c_cameraName = "CameraArchetype"sv;
  constexpr auto c_lightName  = "LightArchetype"sv;

  constexpr auto c_defaultRenderQueueSize = 10 * 1024;

  export class CScene
  {
  public:
    CScene(core::WindowDimensions window, const input::CInputSystem& input)
      : m_window{window},
        m_input{input},
        m_renderQueue{c_defaultRenderQueueSize},
        m_factory{m_ecsWorld}
    {
    }

    void init()
    {
      m_windowsResizedEvent = createEventHandler(&getEventStorage().OnMainWindowResized, this, &CScene::onWindowSizeChanged);
    }

    void update(float dt, size_t probeFrame = 0) noexcept // TEMP-PROBE: the probe frame rides along
    {
      core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

      m_probeFrame = probeFrame; // TEMP-PROBE
      updateMainCameraMovement(dt);

      tbb::parallel_invoke([&]() { updateMovement(dt); }, [&]() { updateRotation(dt); });

      updateFrameConstants();
      updateRenderQueue();
      updateLights();
    }

    size_t entityCount() const noexcept { return m_ecsWorld.entityCount(); }

    EcsWorldType& world() noexcept { return m_ecsWorld; }
    const EcsWorldType& world() const noexcept { return m_ecsWorld; }

    CSceneFactory& factory() noexcept { return m_factory; }
    const CSceneFactory& factory() const noexcept { return m_factory; }

    CameraData& cameraData() noexcept { return m_cameraData; }
    const CameraData& cameraData() const noexcept { return m_cameraData; }

    const Vec3& cameraPosition() const noexcept { return m_cameraPosition; }
    const Vec3& cameraRotationDegrees() const noexcept { return m_cameraRotationDegrees; }

    void setMainCamera(core::EntityId id) noexcept { m_mainCamera = id; }
    core::EntityId mainCamera() const noexcept { return m_mainCamera; }

    void setCpuCullingEnabled(bool enabled) noexcept { m_cpuCullingEnabled = enabled; }
    bool cpuCullingEnabled() const noexcept { return m_cpuCullingEnabled; }

    void freezeCullingCamera();
    void unfreezeCullingCamera() noexcept { m_cullingCameraFrozen = false; }
    bool cullingCameraFrozen() const noexcept { return m_cullingCameraFrozen; }

    const CameraData& cullingCameraData() const noexcept { return m_cullingCameraData; }

    core::EntityId createMeshObject(
        const asset::CMeshAsset& mesh,
        const Vec3& position,
        const Quat& rotation,
        const Vec3& scale = Vec3{1.0f, 1.0f, 1.0f})
    {
      return m_factory.createMeshObject(mesh, position, rotation, scale);
    }

    core::EntityId createCamera(
        const Vec3& position,
        const Quat& rotation,
        const PerspectiveCameraComp& camera = {})
    {
      return m_factory.createCamera(position, rotation, camera);
    }

    FVector<core::EntityId> instantiateScene(const core::LoadedScene& scene)
    {
      m_sceneFacing = scene.dominantFacing;
      return m_factory.instantiateScene(scene);
    }

    const Vec3& sceneFacing() const noexcept { return m_sceneFacing; }

    const ecs::CRenderQueue& renderQueue() const noexcept
    {
      return m_renderQueue;
    }

    const FVector<LightData>& lights() const noexcept
    {
      return m_lights;
    }

    void onWindowSizeChanged(int32 width, int32 height)
    {
      m_window.width  = width;
      m_window.height = height;
    }

  private:
    void updateMainCameraMovement(float dt);
    void updateMovement(float dt);

    // TEMP-PROBE: the render frame count the probe drivers run on (the update runs several times per
    // rendered frame while a scene loads).
    size_t m_probeFrame = 0;
    void updateRotation(float dt);
    void updateRenderQueue();
    void updateFrameConstants();
    void updateLights();

    // TODO: need pass archetypes instead of names.
    core::WindowDimensions m_window;
    EventHandler<int32, int32> m_windowsResizedEvent;
    EcsWorldType m_ecsWorld{c_archName1, c_cameraName, c_lightName};
    core::EntityId m_mainCamera{};
    bool m_cpuCullingEnabled = true;
    const input::CInputSystem& m_input;

    ecs::CRenderQueue m_renderQueue;
    CameraData m_cameraData{};
    CameraData m_cullingCameraData{};
    FrustumData m_shadowKeepFrustum{};
    bool m_cullingCameraFrozen = false;
    Vec3 m_frozenCullingPosition{};
    Quat m_frozenCullingRotation{};
    Vec3 m_cameraPosition{};
    Vec3 m_cameraRotationDegrees{};
    FVector<LightData> m_lights;
    CSceneFactory m_factory;
    Vec3 m_sceneFacing{};
  };
}