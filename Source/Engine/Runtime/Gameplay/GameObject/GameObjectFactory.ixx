
export module Engine.Runtime.Gameplay.GameObjectFactory;

import Engine.Runtime.Gameplay.GameObject;
import Engine.Runtime.Gameplay.Systems.Export;

import Engine.Runtime.Assets.MeshManager;

import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.CoreTypes;

import <functional>;


namespace gameplay
{
  export class CGameObjectFactory
  {
  public:
    explicit CGameObjectFactory(CSystemsManager& manager)
      : m_systemManager{manager}
    {
    }

    CGameObjectFactory(const CGameObjectFactory&)            = delete;
    CGameObjectFactory& operator=(const CGameObjectFactory&) = delete;

    FUniquePtr<CGameObject> createEmptyObject() const { return makeUniquePtr<CGameObject>(&m_systemManager); }

    FUniquePtr<CGameObject> createRenderableGameObject(
        const Transform& transform,
        const asset::CMeshAsset* pMeshAsset) const;

    FUniquePtr<CGameObject> createMainCamera(
        const Transform& transform,
        const SPerspectiveCameraInfo& info = SPerspectiveCameraInfo{});

  private:
    CSystemsManager& m_systemManager;
  };
}