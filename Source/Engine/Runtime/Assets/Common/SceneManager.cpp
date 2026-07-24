module;
#include <Core/CheckMacros.h>

module Engine.Runtime.Assets.SceneManager;
import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.MeshNames;
import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.Logger;


asset::CSceneManager::CSceneManager(gfx::CRenderResourceManager& manager)
  : m_gfxResourceManager{manager}
{
  loadMesh(c_duckMeshName);
  loadMesh(c_helmetMeshName);
  loadMesh(c_suzanneMeshName);
}

const asset::CMeshAsset* asset::CSceneManager::mesh(FStringView name) const
{

}

const asset::CMeshAsset* asset::CSceneManager::loadMesh(FStringView name)
{

}

const core::LoadedScene* asset::CSceneManager::loadScene(FStringView name)
{
  auto scene = loadGltfScene(name);
  auto meshlets = buildMeshlets(scene.meshes);
}

const core::LoadedScene* asset::CSceneManager::scene(FStringView name) const
{
}