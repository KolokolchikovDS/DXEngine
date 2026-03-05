// export module Engine.Runtime.Gameplay.Ecs.System;
//
// import Engine.Runtime.Gameplay.Ecs.Meta;
// import Engine.Runtime.Gameplay.Ecs.Component;
// import Engine.Runtime.Gameplay.Ecs.Entity;
//
// import <iostream>;
//
// export namespace ecs
// {
//   class System
//   {
//   private:
//     EntityId m_mainCamera{};
//
//   public:
//     void createObjects(WorldType& world)
//     {
//       m_mainCamera = world.add<CameraArchetype>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, CameraComp{155.0f});
//
//       world.add<Archetype1>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1});
//       world.add<Archetype1>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1});
//       world.add<Archetype1>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1});
//       world.add<Archetype1>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1});
//       world.add<Archetype1>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1});
//       world.add<Archetype2>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1}, HealthComp{10.0f});
//       world.add<Archetype2>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1}, HealthComp{10.0f});
//       world.add<Archetype2>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1}, HealthComp{10.0f});
//       world.add<Archetype2>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1}, HealthComp{10.0f});
//       world.add<Archetype2>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1}, HealthComp{10.0f});
//       world.add<Archetype2>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1}, HealthComp{10.0f});
//       world.add<Archetype2>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f}, RenderComp{0, 1}, HealthComp{10.0f});
//       world.add<Archetype3>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f});
//       world.add<Archetype3>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f});
//       world.add<Archetype3>(PositionComp{}, VelocityComp{10.0f, 10.0f, 10.0f});
//     }
//
//     void deleteObjects(WorldType& world)
//     {
//       world.remove(101);
//       world.remove(102);
//       world.remove(103);
//     }
//
//     void print(WorldType& world) { std::cout << world; }
//
//     void updateMovement(WorldType& world, float dt)
//     {
//       world.forEach(
//           [dt](EntityId id, PositionComp& pos, const VelocityComp& vel)
//           {
//             pos.x += vel.x * dt;
//             pos.y += vel.y * dt;
//             pos.z += vel.z * dt;
//           });
//     }
//
//     void getComponentUpdate(WorldType& world)
//     {
//       auto comp = world.getComponent<PositionComp>(110);
//       comp->x   = 666.0f;
//       comp->y   = 666.0f;
//       comp->z   = 666.0f;
//     }
//
//     void getConstComponentCheck(const WorldType& world)
//     {
//       const auto comp = world.getComponent<PositionComp>(111);
//       std::cout << "Const Component Check " << *comp << "\n";
//     }
//
//     void viewUpdate(WorldType& world)
//     {
//       auto oView = world.tryGetView<CameraArchetype>(100);
//       if (oView)
//       {
//         auto* cam   = oView.value().getPtr<CameraComp>();
//         cam->radius = 1488;
//       }
//     }
//
//     void clearWorld(WorldType& world) { world.clear(); }
//
//     void visitEntity(WorldType& world)
//     {
//       world.visitEntity(
//           m_mainCamera,
//           [](auto& view)
//           {
//             using ViewType = std::remove_reference_t<decltype(view)>;
//
//             if constexpr (ViewType::template hasComponent<CameraComp>)
//             {
//               auto pCam = view.template find<CameraComp>();
//
//               if (pCam)
//                 pCam->radius = 9999;
//             }
//           });
//     }
//   };
// }