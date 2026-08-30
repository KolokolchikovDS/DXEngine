module;
#include <Core/CheckMacros.h>
#include <Shared/SharedRenderTypes.h>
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

  core::CMaterialId materialId = core::CMaterialId::invalid();
  if (materialIdx >= 0 && materialIdx < static_cast<int32>(raw.materials.size()))
  {
    FHashFlatMap<uint64, core::CGpuTextureId> textureCache;
    materialId = createMaterial(raw, raw.materials[static_cast<size_t>(materialIdx)], textureCache);
    geometry.materialIdx = m_materials.at(materialId).globalIndex;
  }

  auto gpuMeshId = m_gfxResourceManager.allocateMesh(std::move(geometry));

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

  FVector<int32> globalMaterialIndices;
  globalMaterialIndices.reserve(raw.materials.size());

  loadedScene->materials.reserve(raw.materials.size());
  for (const auto& material : raw.materials)
  {
    auto id = createMaterial(raw, material, textureCache);
    loadedScene->materials.push_back(id);
    globalMaterialIndices.push_back(m_materials.at(id).globalIndex);
  }

  loadedScene->meshes.reserve(geometries.size());
  for (auto& geometry : geometries)
  {
    if (geometry.materialIdx >= 0 && geometry.materialIdx < static_cast<int32>(globalMaterialIndices.size()))
      geometry.materialIdx = globalMaterialIndices[static_cast<size_t>(geometry.materialIdx)];
    loadedScene->meshes.push_back(m_gfxResourceManager.allocateMesh(std::move(geometry)));
  }

  for (int32 idx = 0; idx < static_cast<int32>(raw.nodes.size()); ++idx)
  {
    const auto& rawNode = raw.nodes[static_cast<size_t>(idx)];
    if (rawNode.cameraIndex >= 0 && rawNode.cameraIndex < static_cast<int32>(raw.cameras.size()))
      raw.cameras[static_cast<size_t>(rawNode.cameraIndex)].nodeIndex = idx;
    if (rawNode.lightIndex >= 0 && rawNode.lightIndex < static_cast<int32>(raw.lights.size()))
      raw.lights[static_cast<size_t>(rawNode.lightIndex)].nodeIndex = idx;
  }

  loadedScene->nodes.reserve(raw.nodes.size());
  for (int32 idx = 0; idx < static_cast<int32>(raw.nodes.size()); ++idx)
  {
    const auto& rawNode = raw.nodes[static_cast<size_t>(idx)];

    core::SceneNode node;
    node.debugName      = rawNode.debugName;
    node.worldTransform = computeWorldTransform(raw, idx);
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
    core::ETextureSemantic semantic,
    FHashFlatMap<uint64, core::CGpuTextureId>& cache)
{
  if (imageIndex < 0 || imageIndex >= static_cast<int32>(raw.images.size()))
    return core::CGpuTextureId::invalid();

  const uint64 key = (static_cast<uint64>(imageIndex) << 3) | static_cast<uint64>(semantic);
  if (auto it = cache.find(key); it != cache.end())
    return it->second;

  const auto decoded = m_textureDecoder.decode(raw.images[static_cast<size_t>(imageIndex)], semantic);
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
  data.baseColor         = resolveTexture(raw, material.baseColor.imageIndex, core::ETextureSemantic::BaseColor, cache);
  data.metallicRoughness = resolveTexture(raw, material.metallicRoughness.imageIndex, core::ETextureSemantic::MetallicRoughness, cache);
  data.normal            = resolveTexture(raw, material.normal.imageIndex, core::ETextureSemantic::Normal, cache);
  data.occlusion         = resolveTexture(raw, material.occlusion.imageIndex, core::ETextureSemantic::Occlusion, cache);
  data.emissive          = resolveTexture(raw, material.emissive.imageIndex, core::ETextureSemantic::Emissive, cache);

  GpuMaterialData gpu{};
  gpu.baseColorTextureIndex          = m_gfxResourceManager.textureDescriptorIndex(data.baseColor);
  gpu.metallicRoughnessTextureIndex  = m_gfxResourceManager.textureDescriptorIndex(data.metallicRoughness);
  gpu.normalTextureIndex             = m_gfxResourceManager.textureDescriptorIndex(data.normal);
  gpu.occlusionTextureIndex          = m_gfxResourceManager.textureDescriptorIndex(data.occlusion);
  gpu.emissiveTextureIndex           = m_gfxResourceManager.textureDescriptorIndex(data.emissive);
  gpu.flags                          = 0;
  if (material.baseColor.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_BASE_COLOR;
  if (material.metallicRoughness.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS;
  if (material.normal.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_NORMAL;
  if (material.occlusion.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_OCCLUSION;
  if (material.emissive.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_EMISSIVE;
  gpu.baseColorFactor        = material.baseColorFactor;
  gpu.emissiveFactor         = material.emissiveFactor;
  gpu.metallicRoughnessFactor = Vec2{material.metallicFactor, material.roughnessFactor};

  data.globalIndex = m_gfxResourceManager.allocateMaterial(gpu);

  m_materials.emplace(id, std::move(data));
  return id;
}

Matrix asset::CSceneManager::computeWorldTransform(const core::RawSceneData& raw, int32 nodeIndex) const
{
  Matrix world{};
  for (int32 currentNodeIndex = nodeIndex; currentNodeIndex >= 0; currentNodeIndex = raw.nodes[static_cast<size_t>(currentNodeIndex)].parentIndex)
    world = world * raw.nodes[static_cast<size_t>(currentNodeIndex)].localTransform;
  return world;
}