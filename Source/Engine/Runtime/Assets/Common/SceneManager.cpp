module;
#include <Core/CheckMacros.h>
#include <Shared/SharedRenderTypes.h>
#include <memory>
#include <algorithm>
#include <utility>
#include <bit>
#include <chrono>

module Engine.Runtime.Assets.SceneManager;
import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.MeshNames;
import Engine.Runtime.Assets.GLTFImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.ScopedTimer;
import Engine.Foundation.StringUtils;


namespace
{
  template <typename TFunc>
  double measureMs(TFunc&& func)
  {
    const auto start = std::chrono::steady_clock::now();
    func();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
  }

  uint64 textureCacheKey(uint64 fingerprint, core::ETextureSemantic semantic)
  {
    return (fingerprint ^ static_cast<uint64>(semantic)) * 1099511628211ull;
  }

  void hashTextureSlot(auto& mix, const core::TextureSlot& slot)
  {
    mix(static_cast<uint64>(slot.imageIndex));
    mix(static_cast<uint64>(slot.uvChannel));
    mix(static_cast<uint64>(slot.samplerIndex));
    mix(std::bit_cast<uint32>(slot.uvOffset.x()));
    mix(std::bit_cast<uint32>(slot.uvOffset.y()));
    mix(std::bit_cast<uint32>(slot.uvScale.x()));
    mix(std::bit_cast<uint32>(slot.uvScale.y()));
    mix(std::bit_cast<uint32>(slot.uvRotation));
    mix(slot.hasTransform ? 1u : 0u);
  }

  uint64 materialHash(const core::RawMaterialData& material)
  {
    uint64 hash = 1469598103934665603ull;
    const auto mix = [&hash](uint64 value)
    {
      hash ^= value;
      hash *= 1099511628211ull;
    };
    hashTextureSlot(mix, material.baseColor);
    hashTextureSlot(mix, material.metallicRoughness);
    hashTextureSlot(mix, material.normal);
    hashTextureSlot(mix, material.occlusion);
    hashTextureSlot(mix, material.emissive);
    mix(std::bit_cast<uint32>(material.baseColorFactor.x()));
    mix(std::bit_cast<uint32>(material.baseColorFactor.y()));
    mix(std::bit_cast<uint32>(material.baseColorFactor.z()));
    mix(std::bit_cast<uint32>(material.baseColorFactor.w()));
    mix(std::bit_cast<uint32>(material.metallicFactor));
    mix(std::bit_cast<uint32>(material.roughnessFactor));
    mix(std::bit_cast<uint32>(material.emissiveFactor.x()));
    mix(std::bit_cast<uint32>(material.emissiveFactor.y()));
    mix(std::bit_cast<uint32>(material.emissiveFactor.z()));
    mix(std::bit_cast<uint32>(material.emissiveFactor.w()));
    mix(static_cast<uint64>(material.alphaMode));
    mix(std::bit_cast<uint32>(material.alphaCutoff));
    mix(material.hasSpecGloss ? 1u : 0u);
    mix(material.doubleSided ? 1u : 0u);
    mix(material.unlit ? 1u : 0u);
    mix(std::bit_cast<uint32>(material.normalScale));
    mix(std::bit_cast<uint32>(material.occlusionStrength));
    mix(std::bit_cast<uint32>(material.emissiveStrength));
    mix(std::bit_cast<uint32>(material.specularFactor));
    mix(std::bit_cast<uint32>(material.specularColorFactor.x()));
    mix(std::bit_cast<uint32>(material.specularColorFactor.y()));
    mix(std::bit_cast<uint32>(material.specularColorFactor.z()));
    mix(std::bit_cast<uint32>(material.ior));
    return hash;
  }

  GpuUvTransform makeGpuUvTransform(const core::TextureSlot& slot)
  {
    GpuUvTransform transform;
    transform.offset   = {slot.uvOffset.x(), slot.uvOffset.y()};
    transform.scale    = {slot.uvScale.x(), slot.uvScale.y()};
    transform.rotation = slot.uvRotation;
    transform.texCoord = slot.uvChannel;
    return transform;
  }

  uint32 resolveSamplerFlags(const core::RawSceneData& raw, const core::RawMaterialData& material)
  {
    // One sampler per material: the baseColor slot wins, others fall back in texture order.
    // MirroredRepeat has no GPU counterpart here and maps to Repeat.
    const core::TextureSlot* slots[] = {
        &material.baseColor, &material.metallicRoughness, &material.normal, &material.occlusion, &material.emissive};
    const core::RawSamplerData* sampler = nullptr;
    for (const auto* slot : slots)
    {
      if (slot->imageIndex >= 0 && slot->samplerIndex >= 0 &&
          slot->samplerIndex < static_cast<int32>(raw.samplers.size()))
      {
        sampler = &raw.samplers[static_cast<size_t>(slot->samplerIndex)];
        break;
      }
    }
    if (!sampler)
      return 0;

    uint32 flags = 0;
    if (sampler->magFilter == core::ESamplerMagFilter::Nearest ||
        sampler->minFilter == core::ESamplerMinFilter::Nearest ||
        sampler->minFilter == core::ESamplerMinFilter::NearestMipmapNearest ||
        sampler->minFilter == core::ESamplerMinFilter::NearestMipmapLinear)
      flags |= MATERIAL_FLAG_SAMPLER_POINT;
    if (sampler->wrapS == core::ESamplerWrap::Clamp && sampler->wrapT == core::ESamplerWrap::Clamp)
      flags |= MATERIAL_FLAG_SAMPLER_CLAMP;
    return flags;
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
  auto pMesh = m_meshes.get(FString{name});
  return pMesh ? pMesh->get() : nullptr;
}

const asset::CMeshAsset* asset::CSceneManager::loadMesh(FStringView name)
{
  if (const auto* existing = mesh(name))
    return existing;

  const core::CScopedTimer loadTimer{"mesh load"};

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

  m_gfxResourceManager.beginAssetUpload();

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
    parts.push_back(std::move(part));
  }

  const auto meshIds = m_gfxResourceManager.allocateMeshes(geometries);
  m_gfxResourceManager.flushAssetUpload();

  for (size_t idx = 0; idx < meshIds.size(); ++idx)
    parts[idx].gpuMeshId = meshIds[idx];

  auto meshAsset = std::make_unique<CMeshAsset>(FString{name}, std::move(parts));
  return m_meshes.emplace(FString{name}, std::move(meshAsset))->get();
}

const core::LoadedScene* asset::CSceneManager::scene(FStringView name) const
{
  auto pScene = m_scenes.get(FString{name});
  return pScene ? pScene->get() : nullptr;
}

const core::LoadedScene* asset::CSceneManager::loadScene(FStringView name)
{
  if (const auto* existing = scene(name))
    return existing;

  const core::CScopedTimer loadTimer{"scene load"};
  m_decodedTextureCount = 0;
  m_decodedTextureBytes = 0;
  m_textureDecodeMs     = 0.0;

  auto raw = loadGltfScene(name);
  if (!raw.valid)
  {
    logError("Failed to load scene: ", name);
    return nullptr;
  }

  FVector<core::MeshletGeometry> geometries;
  {
    const core::CScopedTimer timer{"scene meshlets"};
    geometries = buildMeshlets(raw.meshes);
  }

  auto loadedScene = std::make_unique<core::LoadedScene>();

  loadedScene->lightFixtures.assign(geometries.size(), Vec4{0.0f, 0.0f, 0.0f, 0.0f});
  FVector<std::pair<float, uint32>> fixtureCandidates;
  for (uint32 idx = 0; idx < static_cast<uint32>(geometries.size()); ++idx)
  {
    const auto& geometry = geometries[idx];
    if (geometry.materialIdx < 0 || geometry.materialIdx >= static_cast<int32>(raw.materials.size()))
      continue;

    const auto& emissiveMat = raw.materials[static_cast<size_t>(geometry.materialIdx)];
    const auto& factor      = emissiveMat.emissiveFactor;
    const float factorMax   = std::max(factor.x(), std::max(factor.y(), factor.z()));
    const float maxComponent = factorMax * emissiveMat.emissiveStrength;
    if (maxComponent < LIGHT_FIXTURE_THRESHOLD)
      continue;

    const float intensity = std::clamp(maxComponent * LIGHT_FIXTURE_INTENSITY_SCALE, LIGHT_FIXTURE_MIN_INTENSITY, LIGHT_FIXTURE_MAX_INTENSITY);
    loadedScene->lightFixtures[idx] = Vec4{factor.x() / factorMax, factor.y() / factorMax, factor.z() / factorMax, intensity};
    fixtureCandidates.emplace_back(intensity, idx);
  }
  
  std::sort(
      fixtureCandidates.begin(),
      fixtureCandidates.end(),
      [](const auto& lhs, const auto& rhs) { return lhs.first > rhs.first; });
  for (size_t candidateIdx = MAX_LIGHTS; candidateIdx < fixtureCandidates.size(); ++candidateIdx)
    loadedScene->lightFixtures[fixtureCandidates[candidateIdx].second] = Vec4{0.0f, 0.0f, 0.0f, 0.0f};

  m_gfxResourceManager.beginAssetUpload();

  loadedScene->materials.reserve(raw.materials.size());
  FVector<int32> globalMaterialIndices;
  globalMaterialIndices.reserve(raw.materials.size());
  {
    const core::CScopedTimer timer{"scene materials"};
    for (const auto& material : raw.materials)
    {
      const auto id = createMaterial(raw, material);
      loadedScene->materials.push_back(id);
      globalMaterialIndices.push_back(m_materials.at(id).globalIndex);
    }
  }

  loadedScene->meshes.reserve(geometries.size());
  loadedScene->meshBounds.reserve(geometries.size());
  FVector<int32> globalMaterialIndicesPerGeometry;
  globalMaterialIndicesPerGeometry.reserve(geometries.size());
  size_t meshletCount = 0;
  for (auto& geometry : geometries)
  {
    if (geometry.materialIdx >= 0 && geometry.materialIdx < static_cast<int32>(globalMaterialIndices.size()))
      geometry.materialIdx = globalMaterialIndices[static_cast<size_t>(geometry.materialIdx)];
    globalMaterialIndicesPerGeometry.push_back(geometry.materialIdx);
    loadedScene->meshBounds.push_back(geometry.meshBounds);
    meshletCount += geometry.meshlets.size();
  }

  {
    const core::CScopedTimer timer{"scene mesh upload"};
    const auto meshIds = m_gfxResourceManager.allocateMeshes(geometries);
    m_gfxResourceManager.flushAssetUpload();
    loadedScene->meshes.insert(loadedScene->meshes.end(), meshIds.begin(), meshIds.end());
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
        node.bounds        = core::boundsFromSpheres(loadedScene->meshBounds, range.firstMesh, range.meshCount);
      }
    }

    loadedScene->nodes.push_back(std::move(node));
  }

  loadedScene->cameras = std::move(raw.cameras);
  loadedScene->lights  = std::move(raw.lights);
  loadedScene->valid   = true;

  logInfo(utils::formatToFstring(
      "[LOAD] {}: {} ms | meshlets {} | textures {} ({} MB) in {} ms | meshes {} | materials {}",
      name,
      loadTimer.elapsedMs(),
      meshletCount,
      m_decodedTextureCount,
      static_cast<double>(m_decodedTextureBytes) / (1024.0 * 1024.0),
      m_textureDecodeMs,
      geometries.size(),
      raw.materials.size()));

  return m_scenes.emplace(FString{name}, std::move(loadedScene))->get();
}

core::CGpuTextureId asset::CSceneManager::resolveTexture(
    const core::RawSceneData& raw,
    int32 imageIndex,
    core::ETextureSemantic semantic)
{
  if (imageIndex < 0 || imageIndex >= static_cast<int32>(raw.images.size()))
    return core::CGpuTextureId::invalid();

  const auto& image = raw.images[static_cast<size_t>(imageIndex)];
  const uint64 key  = textureCacheKey(image.contentHash, semantic);
  if (auto it = m_textureCache.find(key); it != m_textureCache.end())
    return it->second;

  core::DecodedTextureData decoded;
  m_textureDecodeMs += measureMs([&] { decoded = m_textureDecoder.decode(image, semantic); });
  if (!decoded.valid)
    return core::CGpuTextureId::invalid();

  ++m_decodedTextureCount;
  m_decodedTextureBytes += decoded.pixels.size();

  const auto id = m_gfxResourceManager.allocateTexture(decoded);
  m_textureCache.emplace(key, id);
  return id;
}

core::CMaterialId asset::CSceneManager::createMaterial(
    const core::RawSceneData& raw,
    const core::RawMaterialData& material)
{
  const uint64 key = materialHash(material);
  if (auto it = m_materialCache.find(key); it != m_materialCache.end())
    return it->second;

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
  gpu.flags                          = resolveSamplerFlags(raw, material);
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
  if (material.doubleSided)
    gpu.flags |= MATERIAL_FLAG_DOUBLE_SIDED;
  if (material.unlit)
    gpu.flags |= MATERIAL_FLAG_UNLIT;
  if (material.alphaMode == core::EAlphaMode::Mask)
    gpu.flags |= MATERIAL_FLAG_ALPHA_MASK;
  else if (material.alphaMode == core::EAlphaMode::Blend)
    gpu.flags |= MATERIAL_FLAG_TRANSPARENT;
  gpu.baseColorFactor         = material.baseColorFactor;
  gpu.emissiveFactor          = material.emissiveFactor;
  gpu.metallicRoughnessFactor = Vec2{material.metallicFactor, material.roughnessFactor};
  gpu.alphaCutoff             = material.alphaCutoff;
  gpu.normalScale             = material.normalScale;
  gpu.occlusionStrength       = material.occlusionStrength;
  gpu.emissiveStrength        = material.emissiveStrength;
  gpu.padding0                = 0.0f;
  gpu.specularColorFactor     = Vec4{material.specularColorFactor.x(), material.specularColorFactor.y(),
                                     material.specularColorFactor.z(), material.specularFactor};
  gpu.ior                     = material.ior;
  gpu.padding1                = 0.0f;
  gpu.padding2                = 0.0f;
  gpu.padding3                = 0.0f;
  gpu.baseColorTransform          = makeGpuUvTransform(material.baseColor);
  gpu.metallicRoughnessTransform  = makeGpuUvTransform(material.metallicRoughness);
  gpu.normalTransform             = makeGpuUvTransform(material.normal);
  gpu.occlusionTransform          = makeGpuUvTransform(material.occlusion);
  gpu.emissiveTransform           = makeGpuUvTransform(material.emissive);

  data.globalIndex = m_gfxResourceManager.allocateMaterial(gpu);

  m_materials.emplace(id, std::move(data));
  m_materialCache.emplace(key, id);
  return id;
}

Matrix asset::CSceneManager::computeWorldTransform(const core::RawSceneData& raw, int32 nodeIndex) const
{
  Matrix world{};
  for (int32 currentNodeIndex = nodeIndex; currentNodeIndex >= 0; currentNodeIndex = raw.nodes[static_cast<size_t>(currentNodeIndex)].parentIndex)
    world = world * raw.nodes[static_cast<size_t>(currentNodeIndex)].localTransform;
  return world;
}