module;
#include <Core/CheckMacros.h>
#include <Shared/SharedRenderTypes.h>
#include <meshoptimizer.h>
#include <memory>
#include <algorithm>
// FString allocates through TBB, and sorting a container of them needs the allocator's
// comparison operators: without this include the debug STL fails inside _Pocs with
// "binary '==': no operator found ... _Alloc = tbb::detail::d1::scalable_allocator<char>".
#include <oneapi/tbb/scalable_allocator.h>
#pragma warning(push, 0)
#include <oneapi/tbb/blocked_range.h>
#include <oneapi/tbb/parallel_for.h>
#pragma warning(pop)
#include <utility>
#include <bit>
#include <chrono>
#include <atomic>
#include <filesystem>
#include <mutex>
#include <thread>

module Engine.Runtime.Assets.SceneManager;
import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.GLTFImporter;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.FileSystem;
import Engine.Foundation.ScopedTimer;
import Engine.Foundation.StringUtils;


namespace
{
  // Share of the prepare phase per stage, taken from the [TIMER] profile of bistro.
  constexpr float c_parseFraction            = 0.05f;
  constexpr float c_meshletsFraction         = 0.35f;
  constexpr float c_texturesFractionStart    = 0.35f;
  constexpr float c_texturesFractionEnd      = 0.80f;
  constexpr float c_publishTexturesStart     = 0.80f;
  constexpr float c_publishMaterialsFraction = 0.93f;
  constexpr float c_publishGeometryFraction  = 0.96f;
  constexpr float c_publishAssemblyFraction  = 0.99f;

  core::EImageEncoding encodingForPath(const std::filesystem::path& path)
  {
    const auto extension = path.extension().string();
    if (extension == ".png")
      return core::EImageEncoding::PNG;
    if (extension == ".jpg" || extension == ".jpeg")
      return core::EImageEncoding::JPEG;
    if (extension == ".hdr")
      return core::EImageEncoding::HDR;
    if (extension == ".dds")
      return core::EImageEncoding::DDS;
    if (extension == ".ktx2")
      return core::EImageEncoding::KTX2;
    if (extension == ".tga")
      return core::EImageEncoding::TGA;
    return core::EImageEncoding::Unknown;
  }

  // Upper bound for the GPU work a single publish slice is allowed to add to one frame.
  constexpr double c_publishSliceMs = 6.0;

  double elapsedMsSince(const std::chrono::steady_clock::time_point& start)
  {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
  }

  struct TextureSlotDesc
  {
    const core::TextureSlot& slot;
    core::ETextureSemantic semantic;
  };

  // One decode job per texture that survived the content-key deduplication, in discovery order.
  struct STextureDecode
  {
    const core::RawTextureData* image{nullptr};
    core::ETextureSemantic semantic{core::ETextureSemantic::BaseColor};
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

  // The material cache is session-wide, so the key must cover the texture content as well: the
  // raw slots only carry per-scene image indices, and two scenes whose materials share the same
  // parameters would otherwise reuse one material and sample the other scene's textures.
  uint64 materialCacheKey(uint64 parametersHash, const uint64* textureKeys)
  {
    uint64 hash = parametersHash;
    for (size_t idx = 0; idx < asset::c_materialTextureSlotCount; ++idx)
    {
      hash ^= textureKeys[idx];
      hash *= 1099511628211ull;
    }
    return hash;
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
    hashTextureSlot(mix, material.specular);
    hashTextureSlot(mix, material.specularColor);
    hashTextureSlot(mix, material.transmission);
    hashTextureSlot(mix, material.thickness);
    hashTextureSlot(mix, material.clearcoat);
    hashTextureSlot(mix, material.clearcoatRoughness);
    hashTextureSlot(mix, material.clearcoatNormal);
    hashTextureSlot(mix, material.sheenColor);
    hashTextureSlot(mix, material.sheenRoughness);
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
    mix(std::bit_cast<uint32>(material.transmissionFactor));
    mix(std::bit_cast<uint32>(material.thicknessFactor));
    mix(std::bit_cast<uint32>(material.attenuationColor.x()));
    mix(std::bit_cast<uint32>(material.attenuationColor.y()));
    mix(std::bit_cast<uint32>(material.attenuationColor.z()));
    mix(std::bit_cast<uint32>(material.attenuationDistance));
    mix(std::bit_cast<uint32>(material.clearcoatFactor));
    mix(std::bit_cast<uint32>(material.clearcoatRoughnessFactor));
    mix(std::bit_cast<uint32>(material.clearcoatNormalScale));
    mix(std::bit_cast<uint32>(material.sheenColorFactor.x()));
    mix(std::bit_cast<uint32>(material.sheenColorFactor.y()));
    mix(std::bit_cast<uint32>(material.sheenColorFactor.z()));
    mix(std::bit_cast<uint32>(material.sheenRoughnessFactor));
    mix(std::bit_cast<uint32>(material.anisotropyStrength));
    mix(std::bit_cast<uint32>(material.anisotropyRotation));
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
        &material.baseColor, &material.metallicRoughness, &material.normal, &material.occlusion, &material.emissive,
        &material.specular, &material.specularColor, &material.transmission, &material.thickness,
        &material.clearcoat, &material.clearcoatRoughness, &material.clearcoatNormal,
        &material.sheenColor, &material.sheenRoughness, &material.anisotropy};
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

  Vec3 dequantizedPosition(const RawVertex& vertex)
  {
    return Vec3{meshopt_dequantizeHalf(vertex.x), meshopt_dequantizeHalf(vertex.y), meshopt_dequantizeHalf(vertex.z)};
  }

  // Сумма локальных нормалей примитива. На сборке сцены она вращается мировой матрицей узла: поворот
  // линеен, поэтому результат тот же, что у прохода по сырым треугольникам, но сырая геометрия для
  // него больше не нужна - именно это позволяет собирать сцену из контейнера кэша.
  Vec3 computeFacingSum(const core::RawMeshData& mesh)
  {
    Vec3 sum{0.0f, 0.0f, 0.0f};
    for (size_t idx = 0; idx + 2 < mesh.indices.size(); idx += 3)
    {
      const auto vertexA = dequantizedPosition(mesh.vertices[mesh.indices[idx]]);
      const auto vertexB = dequantizedPosition(mesh.vertices[mesh.indices[idx + 1]]);
      const auto vertexC = dequantizedPosition(mesh.vertices[mesh.indices[idx + 2]]);
      sum += (vertexB - vertexA).cross(vertexC - vertexA);
    }
    return sum;
  }

  void fillPartData(asset::SPreparedScene& prepared, const FVector<core::RawMeshData>& meshes)
  {
    const size_t partCount = prepared.geometries.size();
    prepared.meshIndexPerPart.resize(partCount);
    prepared.facingSumPerPart.assign(partCount, Vec3{0.0f, 0.0f, 0.0f});

    for (size_t idx = 0; idx < partCount && idx < meshes.size(); ++idx)
    {
      prepared.meshIndexPerPart[idx] = meshes[idx].meshIndex;
      prepared.facingSumPerPart[idx]  = computeFacingSum(meshes[idx]);
    }
  }

  void accumulateNodeFacing(
      const asset::SPreparedScene& prepared,
      const core::MeshRange& range,
      const Matrix& worldTransform,
      Vec3& facingSum)
  {
    const auto worldRotation = math::decomposeWorldMatrix(worldTransform).rotation;
    const auto lastPart      = static_cast<size_t>(range.firstMesh) + range.meshCount;
    for (size_t partIdx = range.firstMesh; partIdx < lastPart && partIdx < prepared.facingSumPerPart.size(); ++partIdx)
    {
      const auto rotated = prepared.facingSumPerPart[partIdx].rotateSIMD(worldRotation);
      facingSum += Vec3{rotated.x(), 0.0f, rotated.z()};
    }
  }

  void fillLightFixtures(asset::SPreparedScene& prepared)
  {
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
  }

  bool directoryHasSceneFile(const std::filesystem::path& dir)
  {
    std::error_code iterError;
    std::filesystem::directory_iterator current{dir, iterError};
    const std::filesystem::directory_iterator end;
    while (!iterError && current != end)
    {
      std::error_code entryError;
      if (current->is_regular_file(entryError) && !entryError)
      {
        const auto extension = current->path().extension().string();
        if (extension == ".glb" || extension == ".gltf")
          return true;
      }
      current.increment(iterError);
    }
    return false;
  }
}


struct asset::CSceneManager::SPublishState
{
  enum class EStep : uint8
  {
    Textures,
    Materials,
    Geometry,
    Done
  };

  EStep step             = EStep::Textures;
  size_t cursor          = 0;
  size_t publishedBytes  = 0;
  size_t totalBytes      = 0;
  size_t slices          = 0;
  double textureMs       = 0.0;
  double materialMs      = 0.0;
  double geometryMs      = 0.0;
  double assemblyMs      = 0.0;
  FVector<core::CGpuMeshId> meshIds;
};

struct asset::CSceneManager::SAsyncLoad
{
  std::mutex mutex;
  SLoadProgress progress;
  ELoadState state = ELoadState::Idle;
  ELoadKind kind   = ELoadKind::None;
  FString name;
  SPreparedScene prepared;
  SPublishState publish;
  std::atomic<bool> cancelRequested{false};
  std::thread worker;
};

void asset::buildLightFixtures(SPreparedScene& prepared)
{
  fillLightFixtures(prepared);
}

bool asset::isAssetCached(EAssetKind kind, FStringView name)
{
  return isCached(kind, name);
}

FString asset::cacheSummary()
{
  return describeCacheInventory(scanCache());
}

asset::CSceneManager::CSceneManager(gfx::CRenderResourceManager& manager)
  : m_gfxResourceManager{manager},
    m_asyncLoad{new SAsyncLoad{}}
{
#if ASSET_CACHE_ENABLED
  logInfo("[CACHE] ", cacheSummary());
#if ASSET_CACHE_GC
  {
    const auto pruned = pruneOrphanTextureBlobs();
    if (pruned.removedBlobs > 0)
      logInfo(
          "[CACHE] pruned ", pruned.removedBlobs, " orphan texture blobs (", formatBytes(pruned.freedBytes),
          "), kept ", pruned.keptBlobs);
  }
#endif
#endif
}

const asset::CMeshAsset* asset::CSceneManager::mesh(FStringView name) const
{
  auto pMesh = m_meshes.get(FString{name});
  return pMesh ? pMesh->get() : nullptr;
}

FVector<FString> asset::CSceneManager::availableScenes() const
{
  FVector<FString> scenes;
  const auto scenesDir = core::getDirectoryWithExecutable() / "Resources" / "Scenes";

  std::error_code iterError;
  std::filesystem::directory_iterator current{scenesDir, iterError};
  const std::filesystem::directory_iterator end;
  if (iterError)
  {
    logError("Scenes folder not found: ", scenesDir.string());
    return scenes;
  }

  while (!iterError && current != end)
  {
    std::error_code entryError;
    const bool isSceneDir = current->is_directory(entryError) && !entryError && directoryHasSceneFile(current->path());
    if (isSceneDir)
    {
      const auto folderName = current->path().filename().string();
      scenes.push_back(FString{FStringView{folderName}});
    }
    current.increment(iterError);
  }

  std::sort(scenes.begin(), scenes.end());
  if (scenes.empty())
    logError("No scenes found in: ", scenesDir.string());
  return scenes;
}

const asset::CMeshAsset* asset::CSceneManager::loadMesh(FStringView name)
{
  if (const auto* existing = mesh(name))
    return existing;

  const core::CScopedTimer loadTimer{"mesh load"};

  SPreparedScene prepared;
  std::atomic<bool> cancel{false};
  const auto prepareStart = std::chrono::steady_clock::now();
  prepareScene(name, true, prepared, cancel);
  prepared.prepareMs = elapsedMsSince(prepareStart);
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

#if ASSET_CACHE_ENABLED && !ASSET_CACHE_RECOOK
  // Попадание в кэш закрывает весь CPU-путь загрузки: ни исходных файлов, ни кухни, дальше обычная
  // публикация на GPU.
  {
    SCacheReadStats cacheStats;
    FString missReason;
    if (readCachedScene(name, meshOnly, prepared, cacheStats, missReason))
    {
      setProgress(ELoadStage::Textures, 1, 1, c_texturesFractionEnd);
      logInfo(
          "[CACHE] hit ",
          name,
          ": container ",
          formatBytes(cacheStats.containerBytes),
          " + ",
          prepared.textures.size(),
          " textures (",
          formatBytes(cacheStats.texturesBytes),
          ") read in ",
          cacheStats.containerMs + cacheStats.textureMs,
          " ms (rt geometry ",
          cacheStats.rtGeometryMs,
          " ms)");
      return;
    }
    logInfo("[CACHE] miss ", name, ": ", missReason);
  }
#endif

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

  fillPartData(prepared, meshOnly ? meshPrimitives : prepared.raw.meshes);
  buildLightFixtures(prepared);

  const size_t materialCount = prepared.raw.materials.size();
  const float materialScale  = 1.0f / static_cast<float>(std::max<size_t>(materialCount, 1));
  prepared.materials.reserve(materialCount);
  FHashFlatMap<uint64, size_t> decodedTextures;
  FVector<STextureDecode> decodes;
  decodes.reserve(prepared.raw.images.size());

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
        {material.emissive, core::ETextureSemantic::Emissive},
        {material.specular, core::ETextureSemantic::Specular},
        {material.specularColor, core::ETextureSemantic::SpecularColor},
        {material.transmission, core::ETextureSemantic::Transmission},
        {material.thickness, core::ETextureSemantic::Thickness},
        {material.clearcoat, core::ETextureSemantic::Clearcoat},
        {material.clearcoatRoughness, core::ETextureSemantic::ClearcoatRoughness},
        {material.clearcoatNormal, core::ETextureSemantic::Normal},
        {material.sheenColor, core::ETextureSemantic::SheenColor},
        {material.sheenRoughness, core::ETextureSemantic::SheenRoughness},
        {material.anisotropy, core::ETextureSemantic::Anisotropy}};

    SPreparedMaterial preparedMaterial;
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

      decodedTextures.emplace(key, prepared.textures.size());
      prepared.textures.push_back(SPreparedTexture{.key = key});
      decodes.push_back(STextureDecode{.image = &image, .semantic = slots[slot].semantic});
    }

    preparedMaterial.key = materialCacheKey(materialHash(material), preparedMaterial.textureKeys);
    prepared.materials.push_back(std::move(preparedMaterial));
  }

  // Decoding is pure CPU work on independent buffers: run the whole batch across the pool instead of
  // one texture at a time. DirectXTex parallelises the block compression of a single texture itself.
#pragma warning(push)
#pragma warning(disable : 4365)
  prepared.textureDecodeMs = measureMs(
      [&]
      {
        tbb::parallel_for(
            tbb::blocked_range<size_t>(0, decodes.size()),
            [&](const tbb::blocked_range<size_t>& range)
            {
              // WIC decodes through COM, so every pool thread needs an apartment of its own.
              const bool comInitialized = CTextureDecoder::initCallingThread();
              for (size_t idx = range.begin(); idx != range.end(); ++idx)
                prepared.textures[idx].decoded = m_textureDecoder.decode(*decodes[idx].image, decodes[idx].semantic);
              if (comInitialized)
                CTextureDecoder::releaseCallingThread();
            });
      });
#pragma warning(pop)

  for (const auto& texture : prepared.textures)
  {
    if (!texture.decoded.valid)
      continue;

    ++prepared.textureDecodeCount;
    prepared.textureDecodeBytes += texture.decoded.pixels.size();
  }

#if ASSET_CACHE_ENABLED && ASSET_CACHE_WRITE
  // Кухня идёт на том же воркер-потоке сразу после подготовки: контейнер на диске готов раньше, чем
  // пользователь успеет запустить следующую загрузку этого ассета.
  if (!cancel.load())
  {
    SCacheCookStats cookStats;
    cookPreparedScene(name, meshOnly ? EAssetKind::Mesh : EAssetKind::Scene, prepared, cookStats);
  }
#endif
}

const asset::CMeshAsset* asset::CSceneManager::publishMesh(FStringView name, SPreparedScene& prepared)
{
  SPublishState state;
  beginPublish(state, prepared);
  while (!publishSlice(state, prepared))
  {
  }

  return assembleMesh(name, prepared, state);
}

const asset::CMeshAsset* asset::CSceneManager::assembleMesh(
    FStringView name,
    SPreparedScene& prepared,
    SPublishState& state)
{
  const core::CScopedTimer assemblyTimer{"mesh assembly"};

  FVector<CMeshPart> parts;
  parts.reserve(prepared.geometries.size());
  for (size_t idx = 0; idx < prepared.geometries.size(); ++idx)
  {
    const auto& geometry = prepared.geometries[idx];

    CMeshPart part;
    part.bounds    = geometry.meshBounds;
    part.gpuMeshId = idx < state.meshIds.size() ? state.meshIds[idx] : core::CGpuMeshId::invalid();
    if (geometry.materialIdx >= 0 && geometry.materialIdx < static_cast<int32>(prepared.materialIds.size()))
      part.materialId = prepared.materialIds[static_cast<size_t>(geometry.materialIdx)];
    parts.push_back(std::move(part));
  }

  state.assemblyMs = assemblyTimer.elapsedMs();
  logPublishSummary(name, state, prepared);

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
  const auto prepareStart = std::chrono::steady_clock::now();
  prepareScene(name, false, prepared, cancel);
  prepared.prepareMs = elapsedMsSince(prepareStart);
  if (!prepared.raw.valid || prepared.geometries.empty())
    return nullptr;

  return publishScene(name, prepared);
}

const core::LoadedScene* asset::CSceneManager::publishScene(FStringView name, SPreparedScene& prepared)
{
  SPublishState state;
  beginPublish(state, prepared);
  while (!publishSlice(state, prepared))
  {
  }

  return assembleScene(name, prepared, state);
}

void asset::CSceneManager::beginPublish(SPublishState& state, SPreparedScene& prepared)
{
  state = SPublishState{};
  prepared.materialIds.clear();
  for (const auto& texture : prepared.textures)
    state.totalBytes += texture.decoded.pixels.size();
}

bool asset::CSceneManager::publishSlice(SPublishState& state, SPreparedScene& prepared)
{
  const auto sliceStart = std::chrono::steady_clock::now();
  m_gfxResourceManager.beginAssetUpload();
  ++state.slices;

  auto sliceFull = false;
  while (!sliceFull)
  {
    if (state.step == SPublishState::EStep::Textures)
    {
      if (state.cursor >= prepared.textures.size())
      {
        state.step   = SPublishState::EStep::Materials;
        state.cursor = 0;
        continue;
      }

      const auto& texture = prepared.textures[state.cursor];
      state.textureMs += measureMs([&] { publishTexture(texture); });
      state.publishedBytes += texture.decoded.pixels.size();
      ++state.cursor;

      const float byteFraction = state.totalBytes > 0
                                     ? static_cast<float>(state.publishedBytes) / static_cast<float>(state.totalBytes)
                                     : 1.0f;
      setProgress(
          ELoadStage::Publish,
          state.publishedBytes,
          state.totalBytes,
          c_publishTexturesStart + (c_publishMaterialsFraction - c_publishTexturesStart) * byteFraction);
      sliceFull = elapsedMsSince(sliceStart) >= c_publishSliceMs;
      continue;
    }

    if (state.step == SPublishState::EStep::Materials)
    {
      if (state.cursor >= prepared.materials.size())
      {
        setProgress(
            ELoadStage::Publish,
            prepared.materials.size(),
            prepared.materials.size(),
            c_publishMaterialsFraction);
        state.step   = SPublishState::EStep::Geometry;
        state.cursor = 0;
        continue;
      }

      const auto materialIndex = state.cursor;
      state.materialMs += measureMs([&] { prepared.materialIds.push_back(publishMaterial(prepared.materials[materialIndex])); });
      ++state.cursor;

      const float materialFraction = prepared.materials.empty()
                                         ? 1.0f
                                         : static_cast<float>(state.cursor) / static_cast<float>(prepared.materials.size());
      setProgress(
          ELoadStage::Publish,
          state.cursor,
          prepared.materials.size(),
          c_publishMaterialsFraction + (c_publishGeometryFraction - c_publishMaterialsFraction) * materialFraction);
      sliceFull = elapsedMsSince(sliceStart) >= c_publishSliceMs;
      continue;
    }

    // Geometry stays in one slice: it is bounded (~150 ms for bistro) and profits from the batched,
    // buffer reserving upload path.
    state.geometryMs += measureMs([&] { finishPublishGeometry(state, prepared); });
    setProgress(ELoadStage::Publish, prepared.geometries.size(), prepared.geometries.size(), c_publishGeometryFraction);
    state.step = SPublishState::EStep::Done;
    sliceFull  = true;
  }

  m_gfxResourceManager.flushAssetUpload();
  return state.step == SPublishState::EStep::Done;
}

bool asset::CSceneManager::finishPublishGeometry(SPublishState& state, SPreparedScene& prepared)
{
  FVector<int32> globalMaterialIndices;
  globalMaterialIndices.reserve(prepared.materialIds.size());
  for (const auto materialId : prepared.materialIds)
    globalMaterialIndices.push_back(m_materials.at(materialId).globalIndex);

  for (auto& geometry : prepared.geometries)
  {
    if (geometry.materialIdx >= 0 && geometry.materialIdx < static_cast<int32>(globalMaterialIndices.size()))
      geometry.materialIdx = globalMaterialIndices[static_cast<size_t>(geometry.materialIdx)];
  }

  state.meshIds = m_gfxResourceManager.allocateMeshes(prepared.geometries);
  return true;
}

void asset::CSceneManager::logPublishSummary(FStringView name, SPublishState& state, const SPreparedScene& prepared) const
{
  logInfo(
      "[LOAD] ",
      name,
      ": ",
      prepared.prepareMs,
      " ms prepare + ",
      state.textureMs + state.materialMs + state.geometryMs + state.assemblyMs,
      " ms publish (textures ",
      state.textureMs,
      ", materials ",
      state.materialMs,
      ", geometry ",
      state.geometryMs,
      ", assembly ",
      state.assemblyMs,
      " in ",
      state.slices,
      " slices) | meshlets ",
      prepared.meshletCount,
      " | textures ",
      prepared.textureDecodeCount,
      " (",
      static_cast<double>(prepared.textureDecodeBytes) / (1024.0 * 1024.0),
      " MB) in ",
      prepared.textureDecodeMs,
      " ms | meshes ",
      prepared.geometries.size(),
      " | materials ",
      prepared.materials.size());
}

const core::LoadedScene* asset::CSceneManager::assembleScene(
    FStringView name,
    SPreparedScene& prepared,
    SPublishState& state)
{
  const core::CScopedTimer assemblyTimer{"scene assembly"};

  auto loadedScene = std::make_unique<core::LoadedScene>();
  loadedScene->lightFixtures = std::move(prepared.lightFixtures);
  loadedScene->materials     = prepared.materialIds;
  loadedScene->meshes        = state.meshIds;

  loadedScene->meshBounds.reserve(prepared.geometries.size());
  FVector<int32> globalMaterialIndicesPerGeometry;
  globalMaterialIndicesPerGeometry.reserve(prepared.geometries.size());
  for (const auto& geometry : prepared.geometries)
  {
    globalMaterialIndicesPerGeometry.push_back(geometry.materialIdx);
    loadedScene->meshBounds.push_back(geometry.meshBounds);
  }

  int32 maxMeshIndex = -1;
  for (const auto meshIndex : prepared.meshIndexPerPart)
    maxMeshIndex = std::max(maxMeshIndex, meshIndex);

  if (maxMeshIndex >= 0)
  {
    loadedScene->meshRanges.resize(static_cast<size_t>(maxMeshIndex) + 1);
    for (size_t idx = 0; idx < prepared.meshIndexPerPart.size(); ++idx)
    {
      const auto meshIndex = prepared.meshIndexPerPart[idx];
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
  Vec3 facingSum{0.0f, 0.0f, 0.0f};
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
        accumulateNodeFacing(prepared, range, node.worldTransform, facingSum);
      }
    }

    loadedScene->nodes.push_back(std::move(node));
  }

  const Vec3 horizontalFacing{facingSum.x(), 0.0f, facingSum.z()};
  if (horizontalFacing.lengthSq() > 1e-6f)
    loadedScene->dominantFacing = horizontalFacing.normalize();

  loadedScene->cameras = std::move(prepared.raw.cameras);
  loadedScene->lights  = std::move(prepared.raw.lights);
  loadedScene->valid   = true;

  state.assemblyMs = assemblyTimer.elapsedMs();
  setProgress(ELoadStage::Done, 1, 1, 1.0f);
  logPublishSummary(name, state, prepared);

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
  data.specular          = textureFromKey(material.textureKeys[5]);
  data.specularColor     = textureFromKey(material.textureKeys[6]);
  data.transmission      = textureFromKey(material.textureKeys[7]);
  data.thickness         = textureFromKey(material.textureKeys[8]);
  data.clearcoat          = textureFromKey(material.textureKeys[9]);
  data.clearcoatRoughness = textureFromKey(material.textureKeys[10]);
  data.clearcoatNormal    = textureFromKey(material.textureKeys[11]);
  data.sheenColor         = textureFromKey(material.textureKeys[12]);
  data.sheenRoughness     = textureFromKey(material.textureKeys[13]);
  data.anisotropy         = textureFromKey(material.textureKeys[14]);

  GpuMaterialData gpu{};
  gpu.baseColorTextureIndex          = m_gfxResourceManager.textureDescriptorIndex(data.baseColor);
  gpu.metallicRoughnessTextureIndex  = m_gfxResourceManager.textureDescriptorIndex(data.metallicRoughness);
  gpu.normalTextureIndex             = m_gfxResourceManager.textureDescriptorIndex(data.normal);
  gpu.occlusionTextureIndex          = m_gfxResourceManager.textureDescriptorIndex(data.occlusion);
  gpu.emissiveTextureIndex           = m_gfxResourceManager.textureDescriptorIndex(data.emissive);
  gpu.specularTextureIndex           = m_gfxResourceManager.textureDescriptorIndex(data.specular);
  gpu.specularColorTextureIndex      = m_gfxResourceManager.textureDescriptorIndex(data.specularColor);
  gpu.transmissionTextureIndex       = m_gfxResourceManager.textureDescriptorIndex(data.transmission);
  gpu.thicknessTextureIndex          = m_gfxResourceManager.textureDescriptorIndex(data.thickness);
  gpu.clearcoatTextureIndex          = m_gfxResourceManager.textureDescriptorIndex(data.clearcoat);
  gpu.clearcoatRoughnessTextureIndex = m_gfxResourceManager.textureDescriptorIndex(data.clearcoatRoughness);
  gpu.clearcoatNormalTextureIndex    = m_gfxResourceManager.textureDescriptorIndex(data.clearcoatNormal);
  gpu.sheenColorTextureIndex         = m_gfxResourceManager.textureDescriptorIndex(data.sheenColor);
  gpu.sheenRoughnessTextureIndex     = m_gfxResourceManager.textureDescriptorIndex(data.sheenRoughness);
  gpu.anisotropyTextureIndex         = m_gfxResourceManager.textureDescriptorIndex(data.anisotropy);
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
  if (material.raw.specular.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_SPECULAR;
  if (material.raw.specularColor.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_SPECULAR_COLOR;
  if (material.raw.transmission.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_TRANSMISSION;
  if (material.raw.thickness.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_THICKNESS;
  if (material.raw.clearcoat.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_CLEARCOAT;
  if (material.raw.clearcoatRoughness.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_CLEARCOAT_ROUGHNESS;
  if (material.raw.clearcoatNormal.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_CLEARCOAT_NORMAL;
  if (material.raw.sheenColor.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_SHEEN_COLOR;
  if (material.raw.sheenRoughness.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_SHEEN_ROUGHNESS;
  if (material.raw.anisotropy.imageIndex >= 0)
    gpu.flags |= MATERIAL_FLAG_HAS_ANISOTROPY;
  // The factor gates the extension (the texture only modulates it), and the draw list follows the
  // flag: a transmissive material is drawn with the transparents to read the frame behind it.
  if (material.raw.transmissionFactor > 0.0f)
    gpu.flags |= MATERIAL_FLAG_TRANSMISSIVE;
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
  gpu.transmissionFactor      = material.raw.transmissionFactor;
  gpu.thicknessFactor         = material.raw.thicknessFactor;
  gpu.attenuationParams       = Vec4{material.raw.attenuationColor.x(), material.raw.attenuationColor.y(),
                                     material.raw.attenuationColor.z(), material.raw.attenuationDistance};
  gpu.specularColorFactor     = Vec4{material.raw.specularColorFactor.x(), material.raw.specularColorFactor.y(),
                                     material.raw.specularColorFactor.z(), material.raw.specularFactor};
  gpu.ior                     = material.raw.ior;
  gpu.clearcoatFactor          = material.raw.clearcoatFactor;
  gpu.clearcoatRoughnessFactor = material.raw.clearcoatRoughnessFactor;
  gpu.clearcoatNormalScale     = material.raw.clearcoatNormalScale;
  gpu.sheenFactors             = Vec4{material.raw.sheenColorFactor.x(), material.raw.sheenColorFactor.y(),
                                      material.raw.sheenColorFactor.z(), material.raw.sheenRoughnessFactor};
  gpu.anisotropyParams         = Vec4{material.raw.anisotropyStrength, material.raw.anisotropyRotation, 0.0f, 0.0f};
  gpu.padding0                = 0u;
  gpu.padding1                = 0u;
  gpu.padding2                = 0u;
  gpu.baseColorTransform          = makeGpuUvTransform(material.raw.baseColor);
  gpu.metallicRoughnessTransform  = makeGpuUvTransform(material.raw.metallicRoughness);
  gpu.normalTransform             = makeGpuUvTransform(material.raw.normal);
  gpu.occlusionTransform          = makeGpuUvTransform(material.raw.occlusion);
  gpu.emissiveTransform           = makeGpuUvTransform(material.raw.emissive);
  gpu.specularTransform           = makeGpuUvTransform(material.raw.specular);
  gpu.specularColorTransform      = makeGpuUvTransform(material.raw.specularColor);
  gpu.transmissionTransform       = makeGpuUvTransform(material.raw.transmission);
  gpu.thicknessTransform          = makeGpuUvTransform(material.raw.thickness);
  gpu.clearcoatTransform          = makeGpuUvTransform(material.raw.clearcoat);
  gpu.clearcoatRoughnessTransform = makeGpuUvTransform(material.raw.clearcoatRoughness);
  gpu.clearcoatNormalTransform    = makeGpuUvTransform(material.raw.clearcoatNormal);
  gpu.sheenColorTransform         = makeGpuUvTransform(material.raw.sheenColor);
  gpu.sheenRoughnessTransform     = makeGpuUvTransform(material.raw.sheenRoughness);
  gpu.anisotropyTransform         = makeGpuUvTransform(material.raw.anisotropy);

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
    case ELoadStage::Failed:
      return "failed";
    case ELoadStage::Cancelled:
      return "cancelled";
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
      m_asyncLoad->state          = ELoadState::Idle;
      m_asyncLoad->kind           = ELoadKind::None;
      m_asyncLoad->progress.stage = ELoadStage::Cancelled;
    }
    else if (!prepared.raw.valid || prepared.geometries.empty())
    {
      m_asyncLoad->state          = ELoadState::Idle;
      m_asyncLoad->kind           = ELoadKind::None;
      m_asyncLoad->progress.stage = ELoadStage::Failed;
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
  if (m_asyncLoad->state != ELoadState::Idle)
    m_asyncLoad->progress.stage = ELoadStage::Cancelled;

  m_asyncLoad->state = ELoadState::Idle;
  m_asyncLoad->kind  = ELoadKind::None;
}

const core::LoadedScene* asset::CSceneManager::pollLoadScene()
{
  {
    const std::lock_guard lock{m_asyncLoad->mutex};
    if (m_asyncLoad->state == ELoadState::Prepared)
    {
      if (!m_asyncLoad->prepared.raw.valid || m_asyncLoad->prepared.geometries.empty())
      {
        m_asyncLoad->state = ELoadState::Idle;
        m_asyncLoad->kind  = ELoadKind::None;
        return nullptr;
      }

      m_asyncLoad->state = ELoadState::Publishing;
      beginPublish(m_asyncLoad->publish, m_asyncLoad->prepared);
    }
    else if (m_asyncLoad->state != ELoadState::Publishing)
      return nullptr;

    if (m_asyncLoad->cancelRequested.load())
    {
      m_asyncLoad->state    = ELoadState::Idle;
      m_asyncLoad->kind     = ELoadKind::None;
      m_asyncLoad->prepared = SPreparedScene{};
      return nullptr;
    }
  }

  if (m_asyncLoad->worker.joinable())
    m_asyncLoad->worker.join();

  if (!publishSlice(m_asyncLoad->publish, m_asyncLoad->prepared))
    return nullptr;

  const auto* pScene = assembleScene(m_asyncLoad->name, m_asyncLoad->prepared, m_asyncLoad->publish);

  const std::lock_guard lock{m_asyncLoad->mutex};
  m_asyncLoad->state = ELoadState::Idle;
  m_asyncLoad->kind  = ELoadKind::None;
  return pScene;
}

const asset::CMeshAsset* asset::CSceneManager::pollLoadMesh()
{
  {
    const std::lock_guard lock{m_asyncLoad->mutex};
    if (m_asyncLoad->state == ELoadState::Prepared)
    {
      if (!m_asyncLoad->prepared.raw.valid || m_asyncLoad->prepared.geometries.empty())
      {
        m_asyncLoad->state = ELoadState::Idle;
        m_asyncLoad->kind  = ELoadKind::None;
        return nullptr;
      }

      m_asyncLoad->state = ELoadState::Publishing;
      beginPublish(m_asyncLoad->publish, m_asyncLoad->prepared);
    }
    else if (m_asyncLoad->state != ELoadState::Publishing)
      return nullptr;

    if (m_asyncLoad->cancelRequested.load())
    {
      m_asyncLoad->state    = ELoadState::Idle;
      m_asyncLoad->kind     = ELoadKind::None;
      m_asyncLoad->prepared = SPreparedScene{};
      return nullptr;
    }
  }

  if (m_asyncLoad->worker.joinable())
    m_asyncLoad->worker.join();

  if (!publishSlice(m_asyncLoad->publish, m_asyncLoad->prepared))
    return nullptr;

  const auto* pMesh = assembleMesh(m_asyncLoad->name, m_asyncLoad->prepared, m_asyncLoad->publish);

  const std::lock_guard lock{m_asyncLoad->mutex};
  m_asyncLoad->state = ELoadState::Idle;
  m_asyncLoad->kind  = ELoadKind::None;
  return pMesh;
}