module;
#include <tbb/tbb.h>
#include <Shared/SharedRenderTypes.h>
#include <string_view>
export module Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Foundation.RenderTypes;

import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Gameplay.Ecs.Archetype;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.World;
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
  // TODO: need generate
  export using BaseArchetype   = CArchetype<PositionComp, RotationComp, VelocityComp, AngularVelocityComp, RenderComp>;
  export using CameraArchetype = CArchetype<PositionComp, RotationComp, VelocityComp, AngularVelocityComp, PerspectiveCameraComp>;
  export using LightArchetype  = CArchetype<PositionComp, RotationComp, LightComp>;

  // TODO: need generate
  using EcsWorldType = CWorld<BaseArchetype, CameraArchetype, LightArchetype>;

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
        m_renderQueue{c_defaultRenderQueueSize}
    {
    }

    void init()
    {
      m_windowsResizedEvent = createEventHandler(&getEventStorage().OnMainWindowResized, this, &CScene::onWindowSizeChanged);
    }

    void update(float dt) noexcept
    {
      core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

      updateMainCameraMovement(dt);

      tbb::parallel_invoke([&]() { updateMovement(dt); }, [&]() { updateRotation(dt); });

      updateFrameConstants();
      updateRenderQueue();
      updateLights();
    }

    size_t entityCount() const noexcept { return m_ecsWorld.entityCount(); }

    EcsWorldType& world() noexcept { return m_ecsWorld; }
    const EcsWorldType& world() const noexcept { return m_ecsWorld; }

    CameraData& cameraData() noexcept { return m_cameraData; }
    const CameraData& cameraData() const noexcept { return m_cameraData; }

    const Vec3& cameraPosition() const noexcept { return m_cameraPosition; }
    const Vec3& cameraRotationDegrees() const noexcept { return m_cameraRotationDegrees; }

    void setMainCamera(core::EntityId id) noexcept { m_mainCamera = id; }

    void setCpuCullingEnabled(bool enabled) noexcept { m_cpuCullingEnabled = enabled; }
    bool cpuCullingEnabled() const noexcept { return m_cpuCullingEnabled; }

    core::EntityId createMeshObject(
        const asset::CMeshAsset& mesh,
        const Vec3& position,
        const Quat& rotation,
        const Vec3& scale = Vec3{1.0f, 1.0f, 1.0f});

    core::EntityId createCamera(
        const Vec3& position,
        const Quat& rotation,
        const PerspectiveCameraComp& camera = {});

    FVector<core::EntityId> instantiateScene(const core::LoadedScene& scene);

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
    void updateRotation(float dt);
    void updateRenderQueue();
    void updateFrameConstants();
    void updateLights();

    core::EntityId addBaseEntity(
        const Vec3& position,
        const Quat& rotation,
        const Vec3& scale,
        core::CGpuMeshId meshId,
        int32 materialId,
        const Vec4& sphere);
    core::EntityId addCameraEntity(const Vec3& position, const Quat& rotation, PerspectiveCameraComp camera);
    core::EntityId addLightEntity(const Vec3& position, const Quat& rotation, LightComp light);

    // TODO: need pass archetypes instead of names.
    core::WindowDimensions m_window;
    EventHandler<int32, int32> m_windowsResizedEvent;
    EcsWorldType m_ecsWorld{c_archName1, c_cameraName, c_lightName};
    core::EntityId m_mainCamera{};
    bool m_cpuCullingEnabled = true;
    const input::CInputSystem& m_input;

    ecs::CRenderQueue m_renderQueue;
    CameraData m_cameraData{};
    Vec3 m_cameraPosition{};
    Vec3 m_cameraRotationDegrees{};
    FVector<LightData> m_lights;
  };
}
