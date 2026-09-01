module;
#include <Core/CheckMacros.h>
#include <Shared/SharedRenderTypes.h>
#include <memory>
#include <algorithm>
#include <limits>
#include <utility>

module Engine.Runtime.Assets.SceneManager;
import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.MeshNames;
import Engine.Runtime.Assets.GLTFfImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.Logger;
import Engine.Foundation.Math;


namespace
{
  constexpr float c_lightFixtureThreshold      = 2.5f;
  constexpr float c_lightFixtureIntensityScale = 0.15f;
  constexpr float c_minFixtureIntensity        = 2.0f;
  constexpr float c_maxFixtureIntensity        = 15.0f;

  uint64 textureHash(const core::RawTextureData& image)
  {
    uint64 hash = 1469598103934665603ull;
    for (const auto byte : image.encodedBytes)
    {
      hash ^= static_cast<uint64>(byte);
      hash *= 1099511628211ull;
    }
    return hash;
  }

  Vec4 unionBounds(const FVector<Vec4>& spheres, uint32 firstMesh, uint32 meshCount)
  {
    Vec3 minCorner{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
    Vec3 maxCorner{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};
    for (uint32 idx = firstMesh; idx < firstMesh + meshCount; ++idx)
    {
      const auto& sphere = spheres[idx];
      const auto center  = Vec3{sphere.x(), sphere.y(), sphere.z()};
      const auto radius  = Vec3{sphere.w(), sphere.w(), sphere.w()};
      minCorner = Vec3{std::min(minCorner.x(), center.x() - radius.x()),
                       std::min(minCorner.y(), center.y() - radius.y()),
                       std::min(minCorner.z(), center.z() - radius.z())};
      maxCorner = Vec3{std::max(maxCorner.x(), center.x() + radius.x()),
                       std::max(maxCorner.y(), center.y() + radius.y()),
                       std::max(maxCorner.z(), center.z() + radius.z())};
    }
    const auto center = (minCorner + maxCorner) * 0.5f;
    return Vec4{center.x(), center.y(), center.z(), maxCorner.distance(center)};
  }
}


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

  FVector<core::RawMeshData> meshPrimitives;
  meshPrimitives.reserve(raw.meshes.size());
  for (auto& primitive : raw.meshes)
    if (primitive.meshIndex == 0)
      meshPrimitives.push_back(std::move(primitive));

  auto geometries = buildMeshlets(meshPrimitives);
  if (geometries.empty())
  {
    logError("Mesh has no primitives: ", name);
    return nullptr;
  }

  FVector<CMeshPart> parts;
  parts.reserve(geometries.size());
  for (auto& geometry : geometries)
  {
    CMeshPart part;
    part.bounds = geometry.meshBounds;
    if (geometry.materialIdx >= 0 && geometry.materialIdx < static_cast<int32>(raw.materials.size()))
    {
      const auto materialId = createMaterial(raw, raw.materials[static_cast<size_t>(geometry.materialIdx)]);
      part.materialId       = materialId;
      geometry.materialIdx  = m_materials.at(materialId).globalIndex;
    }
    part.gpuMeshId = m_gfxResourceManager.allocateMesh(std::move(geometry));
    parts.push_back(std::move(part));
  }

  auto meshAsset = std::make_unique<CMeshAsset>(FString{name}, std::move(parts));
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

  auto loadedScene = std::make_unique<core::LoadedScene>();

  loadedScene->lightFixtures.assign(geometries.size(), Vec4{0.0f, 0.0f, 0.0f, 0.0f});
  FVector<std::pair<float, uint32>> fixtureCandidates;
  for (uint32 idx = 0; idx < static_cast<uint32>(geometries.size()); ++idx)
  {
    const auto& geometry = geometries[idx];
    if (geometry.materialIdx < 0 || geometry.materialIdx >= static_cast<int32>(raw.materials.size()))
      continue;

    const auto& factor = raw.materials[static_cast<size_t>(geometry.materialIdx)].emissiveFactor;
    const float maxComponent = std::max(factor.x(), std::max(factor.y(), factor.z()));
    if (maxComponent < c_lightFixtureThreshold)
      continue;

    const float intensity = std::clamp(maxComponent * c_lightFixtureIntensityScale, c_minFixtureIntensity, c_maxFixtureIntensity);
    loadedScene->lightFixtures[idx] = Vec4{factor.x() / maxComponent, factor.y() / maxComponent, factor.z() / maxComponent, intensity};
    fixtureCandidates.emplace_back(intensity, idx);
  }
  std::sort(
      fixtureCandidates.begin(),
      fixtureCandidates.end(),
      [](const auto& lhs, const auto& rhs) { return lhs.first > rhs.first; });
  for (size_t candidateIdx = MAX_LIGHTS; candidateIdx < fixtureCandidates.size(); ++candidateIdx)
    loadedScene->lightFixtures[fixtureCandidates[candidateIdx].second] = Vec4{0.0f, 0.0f, 0.0f, 0.0f};

  loadedScene->materials.reserve(raw.materials.size());
  FVector<int32> globalMaterialIndices;
  globalMaterialIndices.reserve(raw.materials.size());
  for (const auto& material : raw.materials)
  {
    const auto id = createMaterial(raw, material);
    loadedScene->materials.push_back(id);
    globalMaterialIndices.push_back(m_materials.at(id).globalIndex);
  }

  loadedScene->meshes.reserve(geometries.size());
  loadedScene->meshBounds.reserve(geometries.size());
  FVector<int32> globalMaterialIndicesPerGeometry;
  globalMaterialIndicesPerGeometry.reserve(geometries.size());
  for (auto& geometry : geometries)
  {
    if (geometry.materialIdx >= 0 && geometry.materialIdx < static_cast<int32>(globalMaterialIndices.size()))
      geometry.materialIdx = globalMaterialIndices[static_cast<size_t>(geometry.materialIdx)];
    globalMaterialIndicesPerGeometry.push_back(geometry.materialIdx);
    loadedScene->meshBounds.push_back(geometry.meshBounds);
    loadedScene->meshes.push_back(m_gfxResourceManager.allocateMesh(std::move(geometry)));
  }

  int32 maxMeshIndex = -1;
  for (const auto& rawMesh : raw.meshes)
    maxMeshIndex = std::max(maxMeshIndex, rawMesh.meshIndex);

  if (maxMeshIndex >= 0)
  {
    loadedScene->meshRanges.resize(static_cast<size_t>(maxMeshIndex) + 1);
    for (size_t idx = 0; idx < raw.meshes.size(); ++idx)
    {
      const auto meshIndex = raw.meshes[idx].meshIndex;
      if (meshIndex < 0)
        continue;
      auto& range = loadedScene->meshRanges[static_cast<size_t>(meshIndex)];
      if (range.meshCount == 0)
        range.firstMesh = static_cast<uint32>(idx);
      ++range.meshCount;
    }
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

    if (rawNode.meshIndex >= 0 && rawNode.meshIndex < static_cast<int32>(loadedScene->meshRanges.size()))
    {
      const auto range = loadedScene->meshRanges[static_cast<size_t>(rawNode.meshIndex)];
      if (range.meshCount > 0)
      {
        node.materialIndex = globalMaterialIndicesPerGeometry[range.firstMesh];
        node.bounds        = ::unionBounds(loadedScene->meshBounds, range.firstMesh, range.meshCount);
      }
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
    core::ETextureSemantic semantic)
{
  if (imageIndex < 0 || imageIndex >= static_cast<int32>(raw.images.size()))
    return core::CGpuTextureId::invalid();

  const auto& image = raw.images[static_cast<size_t>(imageIndex)];
  const uint64 key  = (textureHash(image) << 3) | static_cast<uint64>(semantic);
  if (auto it = m_textureCache.find(key); it != m_textureCache.end())
    return it->second;

  const auto decoded = m_textureDecoder.decode(image, semantic);
  if (!decoded.valid)
    return core::CGpuTextureId::invalid();

  const auto id = m_gfxResourceManager.allocateTexture(decoded);
  m_textureCache.emplace(key, id);
  return id;
}

core::CMaterialId asset::CSceneManager::createMaterial(
    const core::RawSceneData& raw,
    const core::RawMaterialData& material)
{
  auto id = core::CMaterialId{};

  MaterialData data;
  data.raw               = material;
  data.baseColor         = resolveTexture(raw, material.baseColor.imageIndex, core::ETextureSemantic::BaseColor);
  data.metallicRoughness = resolveTexture(
      raw,
      material.metallicRoughness.imageIndex,
      material.hasSpecGloss ? core::ETextureSemantic::SpecGloss : core::ETextureSemantic::MetallicRoughness);
  data.normal            = resolveTexture(raw, material.normal.imageIndex, core::ETextureSemantic::Normal);
  data.occlusion         = resolveTexture(raw, material.occlusion.imageIndex, core::ETextureSemantic::Occlusion);
  data.emissive          = resolveTexture(raw, material.emissive.imageIndex, core::ETextureSemantic::Emissive);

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
  if (material.hasSpecGloss)
    gpu.flags |= MATERIAL_FLAG_SPEC_GLOSS;
  if (material.alphaMode == core::EAlphaMode::Mask)
    gpu.flags |= MATERIAL_FLAG_ALPHA_MASK;
  else if (material.alphaMode == core::EAlphaMode::Blend)
    gpu.flags |= MATERIAL_FLAG_TRANSPARENT;
  gpu.baseColorFactor        = material.baseColorFactor;
  gpu.emissiveFactor         = material.emissiveFactor;
  gpu.metallicRoughnessFactor = Vec2{material.metallicFactor, material.roughnessFactor};
  gpu.alphaCutoff            = material.alphaCutoff;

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