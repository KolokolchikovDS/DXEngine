module;
#include <Core/CheckMacros.h>
#include <memory>

module Engine.Runtime.Assets.SceneManager;
import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.MeshNames;
import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.Logger;
import Engine.Foundation.Math;


asset::CSceneManager::CSceneManager(gfx::CRenderResourceManager& manager)
  : m_gfxResourceManager{manager}
{
  loadMesh(c_duckMeshName);
  loadMesh(c_helmetMeshName);
  loadMesh(c_suzanneMeshName);
}

const asset::CMeshAsset* asset::CSceneManager::mesh(FStringView name) const
{
  if (auto it = m_meshes.find(FString{name}); it != m_meshes.end())
    return it->second.get();
  return nullptr;
}

const asset::CMeshAsset* asset::CSceneManager::loadMesh(FStringView name)
{
  if (const auto* existing = mesh(name))
    return existing;

  auto raw = loadGltfScene(name);
  if (!raw.valid)
  {
    logError("Failed to load mesh: ", name);
    return nullptr;
  }

  auto geometries = buildMeshlets(raw.meshes);
  if (geometries.empty())
  {
    logError("Mesh has no primitives: ", name);
    return nullptr;
  }

  auto& geometry      = geometries[0];
  const auto bounds   = geometry.meshBounds;
  const auto materialIdx = geometry.materialIdx;

  auto gpuMeshId = m_gfxResourceManager.allocateMesh(std::move(geometry));

  core::CMaterialId materialId = core::CMaterialId::invalid();
  if (materialIdx >= 0 && materialIdx < static_cast<int32>(raw.materials.size()))
  {
    FHashFlatMap<uint64, core::CGpuTextureId> textureCache;
    materialId = createMaterial(raw, raw.materials[static_cast<size_t>(materialIdx)], textureCache);
  }

  auto meshAsset = std::make_unique<CMeshAsset>(FString{name}, bounds, core::CAssetId{}, gpuMeshId, materialId);
  auto [it, ok]  = m_meshes.emplace(FString{name}, std::move(meshAsset));
  return it->second.get();
}

const core::LoadedScene* asset::CSceneManager::scene(FStringView name) const
{
  if (auto it = m_scenes.find(FString{name}); it != m_scenes.end())
    return it->second.get();
  return nullptr;
}

const core::LoadedScene* asset::CSceneManager::loadScene(FStringView name)
{
  if (const auto* existing = scene(name))
    return existing;

  auto raw = loadGltfScene(name);
  if (!raw.valid)
  {
    logError("Failed to load scene: ", name);
    return nullptr;
  }

  auto geometries = buildMeshlets(raw.meshes);

  FHashFlatMap<uint64, core::CGpuTextureId> textureCache;

  auto loadedScene = std::make_unique<core::LoadedScene>();

  loadedScene->materials.reserve(raw.materials.size());
  for (const auto& material : raw.materials)
    loadedScene->materials.push_back(createMaterial(raw, material, textureCache));

  loadedScene->meshes.reserve(geometries.size());
  for (auto& geometry : geometries)
    loadedScene->meshes.push_back(m_gfxResourceManager.allocateMesh(std::move(geometry)));

  for (int32 i = 0; i < static_cast<int32>(raw.nodes.size()); ++i)
  {
    const auto& rawNode = raw.nodes[static_cast<size_t>(i)];
    if (rawNode.cameraIndex >= 0 && rawNode.cameraIndex < static_cast<int32>(raw.cameras.size()))
      raw.cameras[static_cast<size_t>(rawNode.cameraIndex)].nodeIndex = i;
    if (rawNode.lightIndex >= 0 && rawNode.lightIndex < static_cast<int32>(raw.lights.size()))
      raw.lights[static_cast<size_t>(rawNode.lightIndex)].nodeIndex = i;
  }

  loadedScene->nodes.reserve(raw.nodes.size());
  for (int32 i = 0; i < static_cast<int32>(raw.nodes.size()); ++i)
  {
    const auto& rawNode = raw.nodes[static_cast<size_t>(i)];

    core::SceneNode node;
    node.debugName      = rawNode.debugName;
    node.worldTransform = computeWorldTransform(raw, i);
    node.meshIndex      = rawNode.meshIndex;
    node.cameraIndex    = rawNode.cameraIndex;
    node.lightIndex     = rawNode.lightIndex;

    if (rawNode.meshIndex >= 0 && rawNode.meshIndex < static_cast<int32>(geometries.size()))
    {
      node.materialIndex = geometries[static_cast<size_t>(rawNode.meshIndex)].materialIdx;
      node.bounds        = geometries[static_cast<size_t>(rawNode.meshIndex)].meshBounds;
    }

    loadedScene->nodes.push_back(std::move(node));
  }

  loadedScene->cameras = std::move(raw.cameras);
  loadedScene->lights  = std::move(raw.lights);
  loadedScene->valid   = true;

  auto [it, ok] = m_scenes.emplace(FString{name}, std::move(loadedScene));
  return it->second.get();
}

core::CGpuTextureId asset::CSceneManager::resolveTexture(
    const core::RawSceneData& raw,
    int32 imageIndex,
    bool srgb,
    FHashFlatMap<uint64, core::CGpuTextureId>& cache)
{
  if (imageIndex < 0 || imageIndex >= static_cast<int32>(raw.images.size()))
    return core::CGpuTextureId::invalid();

  const uint64 key = (static_cast<uint64>(imageIndex) << 1) | (srgb ? 1u : 0u);
  if (auto it = cache.find(key); it != cache.end())
    return it->second;

  const auto decoded = m_textureDecoder.decode(raw.images[static_cast<size_t>(imageIndex)], srgb);
  if (!decoded.valid)
    return core::CGpuTextureId::invalid();

  const auto id = m_gfxResourceManager.allocateTexture(decoded);
  cache.emplace(key, id);
  return id;
}

core::CMaterialId asset::CSceneManager::createMaterial(
    const core::RawSceneData& raw,
    const core::RawMaterialData& material,
    FHashFlatMap<uint64, core::CGpuTextureId>& cache)
{
  auto id = core::CMaterialId{};

  MaterialData data;
  data.raw               = material;
  data.baseColor         = resolveTexture(raw, material.baseColor.imageIndex, true, cache);
  data.metallicRoughness = resolveTexture(raw, material.metallicRoughness.imageIndex, false, cache);
  data.normal            = resolveTexture(raw, material.normal.imageIndex, false, cache);
  data.occlusion         = resolveTexture(raw, material.occlusion.imageIndex, false, cache);
  data.emissive          = resolveTexture(raw, material.emissive.imageIndex, false, cache);

  m_materials.emplace(id, std::move(data));
  return id;
}

Matrix asset::CSceneManager::computeWorldTransform(const core::RawSceneData& raw, int32 nodeIndex) const
{
  Matrix world{};
  for (int32 n = nodeIndex; n >= 0; n = raw.nodes[static_cast<size_t>(n)].parentIndex)
    world = world * raw.nodes[static_cast<size_t>(n)].localTransform;
  return world;
}