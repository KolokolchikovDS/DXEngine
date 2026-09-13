module;
#include <Core/CheckMacros.h>
#include <Shared/SharedRenderTypes.h>
#include <memory>
#include <algorithm>
#include <utility>
#include <bit>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>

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
  // Share of the prepare phase per stage, taken from the [TIMER] profile of bistro.
  constexpr float c_parseFraction         = 0.10f;
  constexpr float c_meshletsFraction      = 0.40f;
  constexpr float c_texturesFractionStart = 0.40f;
  constexpr float c_texturesFractionEnd   = 0.95f;
  constexpr float c_publishFraction       = 0.98f;

  struct TextureSlotDesc
  {
    const core::TextureSlot& slot;
    core::ETextureSemantic semantic;
  };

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


struct asset::CSceneManager::SAsyncLoad
{
  std::mutex mutex;
  SLoadProgress progress;
  ELoadState state = ELoadState::Idle;
  ELoadKind kind   = ELoadKind::None;
  FString name;
  SPreparedScene prepared;
  std::atomic<bool> cancelRequested{false};
  std::thread worker;
};

asset::CSceneManager::CSceneManager(gfx::CRenderResourceManager& manager)
  : m_gfxResourceManager{manager},
    m_asyncLoad{new SAsyncLoad{}}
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

  SPreparedScene prepared;
  std::atomic<bool> cancel{false};
  prepareScene(name, true, prepared, cancel);
  if (prepared.geometries.empty())
    return nullptr;

  return publishMesh(name, prepared);
}

void asset::CSceneManager::prepareScene(
    FStringView name,
    bool meshOnly,
    SPreparedScene& prepared,
    std::atomic<bool>& cancel) const
{
  setProgress(ELoadStage::Parse, 0, 0, c_parseFraction);

  prepared.raw = loadGltfScene(name);
  if (!prepared.raw.valid)
  {
    logError(meshOnly ? "Failed to load mesh: " : "Failed to load scene: ", name);
    return;
  }

  if (cancel.load())
    return;

  FVector<core::RawMeshData> meshPrimitives;
  if (meshOnly)
  {
    meshPrimitives.reserve(prepared.raw.meshes.size());
    for (auto& primitive : prepared.raw.meshes)
      if (primitive.meshIndex == 0)
        meshPrimitives.push_back(std::move(primitive));
  }

  setProgress(ELoadStage::Meshlets, 0, 0, c_meshletsFraction);
  prepared.geometries = buildMeshlets(meshOnly ? meshPrimitives : prepared.raw.meshes);
  if (prepared.geometries.empty())
  {
    logError(meshOnly ? "Mesh has no primitives: " : "Scene has no primitives: ", name);
    return;
  }

  if (cancel.load())
    return;

  for (const auto& geometry : prepared.geometries)
    prepared.meshletCount += geometry.meshlets.size();

  prepared.lightFixtures.assign(prepared.geometries.size(), Vec4{0.0f, 0.0f, 0.0f, 0.0f});
  FVector<std::pair<float, uint32>> fixtureCandidates;
  for (uint32 idx = 0; idx < static_cast<uint32>(prepared.geometries.size()); ++idx)
  {
    const auto& geometry = prepared.geometries[idx];
    if (geometry.materialIdx < 0 || geometry.materialIdx >= static_cast<int32>(prepared.raw.materials.size()))
      continue;

    const auto& emissiveMat = prepared.raw.materials[static_cast<size_t>(geometry.materialIdx)];
    const auto& factor      = emissiveMat.emissiveFactor;
    const float factorMax   = std::max(factor.x(), std::max(factor.y(), factor.z()));
    const float maxComponent = factorMax * emissiveMat.emissiveStrength;
    if (maxComponent < LIGHT_FIXTURE_THRESHOLD)
      continue;

    const float intensity = std::clamp(maxComponent * LIGHT_FIXTURE_INTENSITY_SCALE, LIGHT_FIXTURE_MIN_INTENSITY, LIGHT_FIXTURE_MAX_INTENSITY);
    prepared.lightFixtures[idx] = Vec4{factor.x() / factorMax, factor.y() / factorMax, factor.z() / factorMax, intensity};
    fixtureCandidates.emplace_back(intensity, idx);
  }

  std::sort(
      fixtureCandidates.begin(),
      fixtureCandidates.end(),
      [](const auto& lhs, const auto& rhs) { return lhs.first > rhs.first; });
  for (size_t candidateIdx = MAX_LIGHTS; candidateIdx < fixtureCandidates.size(); ++candidateIdx)
    prepared.lightFixtures[fixtureCandidates[candidateIdx].second] = Vec4{0.0f, 0.0f, 0.0f, 0.0f};

  const size_t materialCount = prepared.raw.materials.size();
  const float materialScale  = 1.0f / static_cast<float>(std::max<size_t>(materialCount, 1));
  prepared.materials.reserve(materialCount);
  FHashFlatMap<uint64, size_t> decodedTextures;

  for (size_t materialIdx = 0; materialIdx < materialCount; ++materialIdx)
  {
    setProgress(
        ELoadStage::Textures,
        materialIdx,
        materialCount,
        c_texturesFractionStart + (c_texturesFractionEnd - c_texturesFractionStart) * static_cast<float>(materialIdx) * materialScale);

    if (cancel.load())
      return;

    const auto& material = prepared.raw.materials[materialIdx];
    const TextureSlotDesc slots[c_materialTextureSlotCount] = {
        {material.baseColor, core::ETextureSemantic::BaseColor},
        {material.metallicRoughness, material.hasSpecGloss ? core::ETextureSemantic::SpecGloss : core::ETextureSemantic::MetallicRoughness},
        {material.normal, core::ETextureSemantic::Normal},
        {material.occlusion, core::ETextureSemantic::Occlusion},
        {material.emissive, core::ETextureSemantic::Emissive}};

    SPreparedMaterial preparedMaterial;
    preparedMaterial.key          = materialHash(material);
    preparedMaterial.raw          = material;
    preparedMaterial.samplerFlags = resolveSamplerFlags(prepared.raw, material);

    for (size_t slot = 0; slot < c_materialTextureSlotCount; ++slot)
    {
      const auto imageIndex = slots[slot].slot.imageIndex;
      if (imageIndex < 0 || imageIndex >= static_cast<int32>(prepared.raw.images.size()))
        continue;

      const auto& image = prepared.raw.images[static_cast<size_t>(imageIndex)];
      if (image.encodedBytes.empty())
        continue;

      const uint64 key                   = textureCacheKey(image.contentHash, slots[slot].semantic);
      preparedMaterial.textureKeys[slot] = key;

      if (decodedTextures.find(key) != decodedTextures.end())
        continue;

      SPreparedTexture preparedTexture;
      preparedTexture.key = key;
      prepared.textureDecodeMs += measureMs([&] { preparedTexture.decoded = m_textureDecoder.decode(image, slots[slot].semantic); });
      if (preparedTexture.decoded.valid)
      {
        ++prepared.textureDecodeCount;
        prepared.textureDecodeBytes += preparedTexture.decoded.pixels.size();
      }

      decodedTextures.emplace(key, prepared.textures.size());
      prepared.textures.push_back(std::move(preparedTexture));
    }

    prepared.materials.push_back(std::move(preparedMaterial));
  }
}

const asset::CMeshAsset* asset::CSceneManager::publishMesh(FStringView name, SPreparedScene& prepared)
{
  m_gfxResourceManager.beginAssetUpload();

  for (const auto& texture : prepared.textures)
    publishTexture(texture);

  FVector<CMeshPart> parts;
  parts.reserve(prepared.geometries.size());
  for (auto& geometry : prepared.geometries)
  {
    CMeshPart part;
    part.bounds = geometry.meshBounds;
    if (geometry.materialIdx >= 0 && geometry.materialIdx < static_cast<int32>(prepared.materials.size()))
    {
      const auto materialId = publishMaterial(prepared.materials[static_cast<size_t>(geometry.materialIdx)]);
      part.materialId       = materialId;
      geometry.materialIdx  = m_materials.at(materialId).globalIndex;
    }
    parts.push_back(std::move(part));
  }

  const auto meshIds = m_gfxResourceManager.allocateMeshes(prepared.geometries);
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

  SPreparedScene prepared;
  std::atomic<bool> cancel{false};
  prepareScene(name, false, prepared, cancel);
  if (!prepared.raw.valid || prepared.geometries.empty())
    return nullptr;

  return publishScene(name, prepared);
}

const core::LoadedScene* asset::CSceneManager::publishScene(FStringView name, SPreparedScene& prepared)
{
  const core::CScopedTimer publishTimer{"scene publish"};
  setProgress(ELoadStage::Publish, 0, 0, c_publishFraction);

  auto loadedScene = std::make_unique<core::LoadedScene>();
  loadedScene->lightFixtures = std::move(prepared.lightFixtures);

  m_gfxResourceManager.beginAssetUpload();

  for (const auto& texture : prepared.textures)
    publishTexture(texture);

  loadedScene->materials.reserve(prepared.materials.size());
  FVector<int32> globalMaterialIndices;
  globalMaterialIndices.reserve(prepared.materials.size());
  {
    const core::CScopedTimer timer{"scene materials"};
    for (const auto& material : prepared.materials)
    {
      const auto id = publishMaterial(material);
      loadedScene->materials.push_back(id);
      globalMaterialIndices.push_back(m_materials.at(id).globalIndex);
    }
  }

  loadedScene->meshes.reserve(prepared.geometries.size());
  loadedScene->meshBounds.reserve(prepared.geometries.size());
  FVector<int32> globalMaterialIndicesPerGeometry;
  globalMaterialIndicesPerGeometry.reserve(prepared.geometries.size());
  for (auto& geometry : prepared.geometries)
  {
    if (geometry.materialIdx >= 0 && geometry.materialIdx < static_cast<int32>(globalMaterialIndices.size()))
      geometry.materialIdx = globalMaterialIndices[static_cast<size_t>(geometry.materialIdx)];
    globalMaterialIndicesPerGeometry.push_back(geometry.materialIdx);
    loadedScene->meshBounds.push_back(geometry.meshBounds);
  }

  {
    const core::CScopedTimer timer{"scene mesh upload"};
    const auto meshIds = m_gfxResourceManager.allocateMeshes(prepared.geometries);
    m_gfxResourceManager.flushAssetUpload();
    loadedScene->meshes.insert(loadedScene->meshes.end(), meshIds.begin(), meshIds.end());
  }

  int32 maxMeshIndex = -1;
  for (const auto& rawMesh : prepared.raw.meshes)
    maxMeshIndex = std::max(maxMeshIndex, rawMesh.meshIndex);

  if (maxMeshIndex >= 0)
  {
    loadedScene->meshRanges.resize(static_cast<size_t>(maxMeshIndex) + 1);
    for (size_t idx = 0; idx < prepared.raw.meshes.size(); ++idx)
    {
      const auto meshIndex = prepared.raw.meshes[idx].meshIndex;
      if (meshIndex < 0)
        continue;
      auto& range = loadedScene->meshRanges[static_cast<size_t>(meshIndex)];
      if (range.meshCount == 0)
        range.firstMesh = static_cast<uint32>(idx);
      ++range.meshCount;
    }
  }

  for (int32 idx = 0; idx < static_cast<int32>(prepared.raw.nodes.size()); ++idx)
  {
    const auto& rawNode = prepared.raw.nodes[static_cast<size_t>(idx)];
    if (rawNode.cameraIndex >= 0 && rawNode.cameraIndex < static_cast<int32>(prepared.raw.cameras.size()))
      prepared.raw.cameras[static_cast<size_t>(rawNode.cameraIndex)].nodeIndex = idx;
    if (rawNode.lightIndex >= 0 && rawNode.lightIndex < static_cast<int32>(prepared.raw.lights.size()))
      prepared.raw.lights[static_cast<size_t>(rawNode.lightIndex)].nodeIndex = idx;
  }

  loadedScene->nodes.reserve(prepared.raw.nodes.size());
  for (int32 idx = 0; idx < static_cast<int32>(prepared.raw.nodes.size()); ++idx)
  {
    const auto& rawNode = prepared.raw.nodes[static_cast<size_t>(idx)];

    core::SceneNode node;
    node.debugName      = rawNode.debugName;
    node.worldTransform = computeWorldTransform(prepared.raw, idx);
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

  loadedScene->cameras = std::move(prepared.raw.cameras);
  loadedScene->lights  = std::move(prepared.raw.lights);
  loadedScene->valid   = true;

  setProgress(ELoadStage::Done, prepared.materials.size(), prepared.materials.size(), 1.0f);

  logInfo(utils::formatToFstring(
      "[LOAD] {}: {} ms prepare + {} ms publish | meshlets {} | textures {} ({} MB) in {} ms | meshes {} | materials {}",
      name,
      prepared.prepareMs,
      publishTimer.elapsedMs(),
      prepared.meshletCount,
      prepared.textureDecodeCount,
      static_cast<double>(prepared.textureDecodeBytes) / (1024.0 * 1024.0),
      prepared.textureDecodeMs,
      prepared.geometries.size(),
      prepared.materials.size()));

  return m_scenes.emplace(FString{name}, std::move(loadedScene))->get();
}

core::CGpuTextureId asset::CSceneManager::textureFromKey(uint64 key) const
{
  if (key == 0)
    return core::CGpuTextureId::invalid();

  auto it = m_textureCache.find(key);
  return it != m_textureCache.end() ? it->second : core::CGpuTextureId::invalid();
}

core::CGpuTextureId asset::CSceneManager::publishTexture(const SPreparedTexture& texture)
{
  if (auto it = m_textureCache.find(texture.key); it != m_textureCache.end())
    return it->second;

  if (!texture.decoded.valid)
    return core::CGpuTextureId::invalid();

  const auto id = m_gfxResourceManager.allocateTexture(texture.decoded);
  m_textureCache.emplace(texture.key, id);
  return id;
}

core::CMaterialId asset::CSceneManager::publishMaterial(const SPreparedMaterial& material)
{
  if (auto it = m_materialCache.find(material.key); it != m_materialCache.end())
    return it->second;

  auto id = core::CMaterialId{};

  MaterialData data;
  data.raw               = material.raw;
  data.baseColor         = textureFromKey(material.textureKeys[0]);
  data.metallicRoughness = textureFromKey(material.textureKeys[1]);
  data.normal            = textureFromKey(material.textureKeys[2]);
  data.occlusion         = textureFromKey(material.textureKeys[3]);
  data.emissive          = textureFromKey(material.textureKeys[4]);

  GpuMaterialData gpu{};
  gpu.baseColorTextureIndex          = m_gfxResourceManager.textureDescriptorIndex(data.baseColor);
  gpu.metallicRoughnessTextureIndex  = m_gfxResourceManager.textureDescriptorIndex(data.metallicRoughness);
  gpu.normalTextureIndex             = m_gfxResourceManager.textureDescriptorIndex(data.normal);
  gpu.occlusionTextureIndex          = m_gfxResourceManager.textureDescriptorIndex(data.occlusion);
  gpu.emissiveTextureIndex           = m_gfxResourceManager.textureDescriptorIndex(data.emissive);
  gpu.flags                          = material.samplerFlags;
  if (material.raw.baseColor.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_BASE_COLOR;
  if (material.raw.metallicRoughness.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS;
  if (material.raw.normal.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_NORMAL;
  if (material.raw.occlusion.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_OCCLUSION;
  if (material.raw.emissive.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_EMISSIVE;
  if (material.raw.hasSpecGloss)
    gpu.flags |= MATERIAL_FLAG_SPEC_GLOSS;
  if (material.raw.doubleSided)
    gpu.flags |= MATERIAL_FLAG_DOUBLE_SIDED;
  if (material.raw.unlit)
    gpu.flags |= MATERIAL_FLAG_UNLIT;
  if (material.raw.alphaMode == core::EAlphaMode::Mask)
    gpu.flags |= MATERIAL_FLAG_ALPHA_MASK;
  else if (material.raw.alphaMode == core::EAlphaMode::Blend)
    gpu.flags |= MATERIAL_FLAG_TRANSPARENT;
  gpu.baseColorFactor         = material.raw.baseColorFactor;
  gpu.emissiveFactor          = material.raw.emissiveFactor;
  gpu.metallicRoughnessFactor = Vec2{material.raw.metallicFactor, material.raw.roughnessFactor};
  gpu.alphaCutoff             = material.raw.alphaCutoff;
  gpu.normalScale             = material.raw.normalScale;
  gpu.occlusionStrength       = material.raw.occlusionStrength;
  gpu.emissiveStrength        = material.raw.emissiveStrength;
  gpu.padding0                = 0.0f;
  gpu.specularColorFactor     = Vec4{material.raw.specularColorFactor.x(), material.raw.specularColorFactor.y(),
                                     material.raw.specularColorFactor.z(), material.raw.specularFactor};
  gpu.ior                     = material.raw.ior;
  gpu.padding1                = 0.0f;
  gpu.padding2                = 0.0f;
  gpu.padding3                = 0.0f;
  gpu.baseColorTransform          = makeGpuUvTransform(material.raw.baseColor);
  gpu.metallicRoughnessTransform  = makeGpuUvTransform(material.raw.metallicRoughness);
  gpu.normalTransform             = makeGpuUvTransform(material.raw.normal);
  gpu.occlusionTransform          = makeGpuUvTransform(material.raw.occlusion);
  gpu.emissiveTransform           = makeGpuUvTransform(material.raw.emissive);

  data.globalIndex = m_gfxResourceManager.allocateMaterial(gpu);

  m_materials.emplace(id, std::move(data));
  m_materialCache.emplace(material.key, id);
  return id;
}

Matrix asset::CSceneManager::computeWorldTransform(const core::RawSceneData& raw, int32 nodeIndex) const
{
  Matrix world{};
  for (int32 currentNodeIndex = nodeIndex; currentNodeIndex >= 0; currentNodeIndex = raw.nodes[static_cast<size_t>(currentNodeIndex)].parentIndex)
    world = world * raw.nodes[static_cast<size_t>(currentNodeIndex)].localTransform;
  return world;
}

FStringView asset::loadStageName(ELoadStage stage)
{
  switch (stage)
  {
    case ELoadStage::None:
      return "idle";
    case ELoadStage::Parse:
      return "parse";
    case ELoadStage::Meshlets:
      return "meshlets";
    case ELoadStage::Textures:
      return "textures";
    case ELoadStage::Publish:
      return "publish";
    case ELoadStage::Done:
      return "done";
  }
  return "idle";
}

asset::CSceneManager::~CSceneManager()
{
  cancelLoad();
}

void asset::CSceneManager::setProgress(ELoadStage stage, size_t done, size_t total, float fraction) const
{
  const std::lock_guard lock{m_asyncLoad->mutex};
  m_asyncLoad->progress.stage      = stage;
  m_asyncLoad->progress.stageDone  = done;
  m_asyncLoad->progress.stageTotal = total;
  m_asyncLoad->progress.fraction   = fraction;
}

asset::SLoadProgress asset::CSceneManager::loadProgress() const
{
  const std::lock_guard lock{m_asyncLoad->mutex};
  return m_asyncLoad->progress;
}

bool asset::CSceneManager::loadInProgress() const
{
  const std::lock_guard lock{m_asyncLoad->mutex};
  return m_asyncLoad->state != ELoadState::Idle;
}

void asset::CSceneManager::beginLoadScene(FStringView name)
{
  startLoad(name, ELoadKind::Scene);
}

void asset::CSceneManager::beginLoadMesh(FStringView name)
{
  startLoad(name, ELoadKind::Mesh);
}

void asset::CSceneManager::startLoad(FStringView name, ELoadKind kind)
{
  cancelLoad();

  m_asyncLoad->cancelRequested.store(false);
  {
    const std::lock_guard lock{m_asyncLoad->mutex};
    m_asyncLoad->name     = FString{name};
    m_asyncLoad->kind     = kind;
    m_asyncLoad->state    = ELoadState::Preparing;
    m_asyncLoad->progress = SLoadProgress{};
  }

  m_asyncLoad->worker = std::thread{&CSceneManager::prepareThreadProc, this};
}

void asset::CSceneManager::prepareThreadProc()
{
  // WIC decoding runs on this thread, so it needs its own COM apartment.
  const bool comInitialized = CTextureDecoder::initCallingThread();

  FString name;
  bool meshOnly = false;
  {
    const std::lock_guard lock{m_asyncLoad->mutex};
    name     = m_asyncLoad->name;
    meshOnly = m_asyncLoad->kind == ELoadKind::Mesh;
  }

  SPreparedScene prepared;
  const auto prepareStart = std::chrono::steady_clock::now();
  prepareScene(name, meshOnly, prepared, m_asyncLoad->cancelRequested);
  prepared.prepareMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - prepareStart).count();

  {
    const std::lock_guard lock{m_asyncLoad->mutex};
    if (m_asyncLoad->cancelRequested.load())
    {
      m_asyncLoad->state = ELoadState::Idle;
      m_asyncLoad->kind  = ELoadKind::None;
    }
    else
    {
      m_asyncLoad->prepared = std::move(prepared);
      m_asyncLoad->state    = ELoadState::Prepared;
    }
  }

  if (comInitialized)
    CTextureDecoder::releaseCallingThread();
}

void asset::CSceneManager::cancelLoad()
{
  m_asyncLoad->cancelRequested.store(true);
  if (m_asyncLoad->worker.joinable())
    m_asyncLoad->worker.join();

  const std::lock_guard lock{m_asyncLoad->mutex};
  m_asyncLoad->state = ELoadState::Idle;
  m_asyncLoad->kind  = ELoadKind::None;
}

const core::LoadedScene* asset::CSceneManager::pollLoadScene()
{
  {
    const std::lock_guard lock{m_asyncLoad->mutex};
    if (m_asyncLoad->state != ELoadState::Prepared || m_asyncLoad->kind != ELoadKind::Scene)
      return nullptr;
    m_asyncLoad->state = ELoadState::Idle;
    m_asyncLoad->kind  = ELoadKind::None;
  }

  if (m_asyncLoad->worker.joinable())
    m_asyncLoad->worker.join();

  if (!m_asyncLoad->prepared.raw.valid || m_asyncLoad->prepared.geometries.empty())
    return nullptr;

  return publishScene(m_asyncLoad->name, m_asyncLoad->prepared);
}

const asset::CMeshAsset* asset::CSceneManager::pollLoadMesh()
{
  {
    const std::lock_guard lock{m_asyncLoad->mutex};
    if (m_asyncLoad->state != ELoadState::Prepared || m_asyncLoad->kind != ELoadKind::Mesh)
      return nullptr;
    m_asyncLoad->state = ELoadState::Idle;
    m_asyncLoad->kind  = ELoadKind::None;
  }

  if (m_asyncLoad->worker.joinable())
    m_asyncLoad->worker.join();

  if (!m_asyncLoad->prepared.raw.valid || m_asyncLoad->prepared.geometries.empty())
    return nullptr;

  return publishMesh(m_asyncLoad->name, m_asyncLoad->prepared);
}