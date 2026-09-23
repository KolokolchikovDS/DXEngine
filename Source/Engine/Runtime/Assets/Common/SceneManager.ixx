module;
#include <atomic>
#include <filesystem>

export module Engine.Runtime.Assets.SceneManager;
export import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.PrimitiveCreationData;
import Engine.Runtime.Assets.TextureDecoder;
import Engine.Runtime.Assets.Cache;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdsExport;
import Engine.Foundation.Math;

import Engine.Runtime.Assets.AssetCache;


namespace asset
{
  struct MaterialData
  {
    core::RawMaterialData raw;
    core::CGpuTextureId baseColor         = core::CGpuTextureId::invalid();
    core::CGpuTextureId metallicRoughness = core::CGpuTextureId::invalid();
    core::CGpuTextureId normal            = core::CGpuTextureId::invalid();
    core::CGpuTextureId occlusion         = core::CGpuTextureId::invalid();
    core::CGpuTextureId emissive          = core::CGpuTextureId::invalid();
    core::CGpuTextureId specular          = core::CGpuTextureId::invalid();
    core::CGpuTextureId specularColor     = core::CGpuTextureId::invalid();
    core::CGpuTextureId transmission      = core::CGpuTextureId::invalid();
    core::CGpuTextureId thickness         = core::CGpuTextureId::invalid();
    core::CGpuTextureId clearcoat          = core::CGpuTextureId::invalid();
    core::CGpuTextureId clearcoatRoughness = core::CGpuTextureId::invalid();
    core::CGpuTextureId clearcoatNormal    = core::CGpuTextureId::invalid();
    core::CGpuTextureId sheenColor         = core::CGpuTextureId::invalid();
    core::CGpuTextureId sheenRoughness     = core::CGpuTextureId::invalid();
    core::CGpuTextureId anisotropy         = core::CGpuTextureId::invalid();
    int32 globalIndex = -1;
  };

  constexpr size_t c_materialTextureSlotCount = 15;

  // Result of the CPU half of a load: no GPU object has been created yet.
  struct SPreparedTexture
  {
    uint64 key{0};
    core::DecodedTextureData decoded;
  };

  struct SPreparedMaterial
  {
    uint64 key{0};
    core::RawMaterialData raw;
    uint64 textureKeys[c_materialTextureSlotCount]{};
    uint32 samplerFlags{0};
  };

  struct SPreparedScene
  {
    core::RawSceneData raw;
    FVector<core::MeshletGeometry> geometries;
    FVector<SPreparedTexture> textures;
    FVector<SPreparedMaterial> materials;
    FVector<core::CMaterialId> materialIds;
    FVector<Vec4> lightFixtures;
    // Per primitive: the mesh index it belongs to and the sum of its local triangle normals. Both are
    // cheap to keep and let the assembly work without the raw vertex data, which is what makes a cached
    // load possible at all (the container stores these instead of the source geometry).
    FVector<int32> meshIndexPerPart;
    FVector<Vec3> facingSumPerPart;
    size_t meshletCount{0};
    size_t textureDecodeCount{0};
    size_t textureDecodeBytes{0};
    double textureDecodeMs{0.0};
    double prepareMs{0.0};
    bool fromCache{false};
  };

  struct SCacheCookStats
  {
    size_t texturesWritten{0};
    size_t texturesReused{0};
    uint64 texturesBytes{0};
    uint64 containerBytes{0};
    double containerMs{0.0};
    double textureMs{0.0};
  };

  struct SCacheReadStats
  {
    size_t texturesRead{0};
    uint64 containerBytes{0};
    uint64 texturesBytes{0};
    double containerMs{0.0};
    double textureMs{0.0};
    double rtGeometryMs{0.0};
  };

  // Папка исходного ассета: Resources/Scenes/<name>.
  std::filesystem::path sourceAssetFolder(FStringView name);

  // Точечные источники света из эмиссивных материалов. Считаются и при обычной загрузке, и при чтении из
  // контейнера, поэтому рантаймовые LIGHT_FIXTURE_* не попадают в отпечаток кухни.
  void buildLightFixtures(SPreparedScene& prepared);

  // Наличие закешированного ассета и сводка по кэшу.
  bool isAssetCached(EAssetKind kind, FStringView name);
  FString cacheSummary();

  // Кодек закешированного ассета (SceneCache.cpp): кухня пишет контейнер и отсутствующие блобы текстур,
  // чтение восстанавливает SPreparedScene, не открывая исходные файлы вообще.
  bool cookPreparedScene(FStringView name, EAssetKind kind, const SPreparedScene& prepared, SCacheCookStats& stats);
  bool readCachedScene(FStringView name, bool meshOnly, SPreparedScene& prepared, SCacheReadStats& stats, FString& missReason);

  export enum class ELoadStage : uint8
  {
    None,
    Parse,
    Meshlets,
    Textures,
    Publish,
    Done,
    Failed,
    Cancelled
  };
  export struct SLoadProgress
  {
    ELoadStage stage{ELoadStage::None};
    size_t stageDone{0};
    size_t stageTotal{0};
    float fraction{0.0f};
  };

  export FStringView loadStageName(ELoadStage stage);

  export class CSceneManager
  {
  public:
    explicit CSceneManager(gfx::CRenderResourceManager&);
    ~CSceneManager();

    // Blocking: prepares and publishes on the calling thread.
    const CMeshAsset* loadMesh(FStringView name);
    const core::LoadedScene* loadScene(FStringView name);

    // Non blocking: the CPU half runs on a worker thread, the GPU half is published by pollLoad* on the
    // thread that owns the graphics device. pollLoad* returns the asset exactly once, after publishing.
    void beginLoadScene(FStringView name);
    void beginLoadMesh(FStringView name);
    const core::LoadedScene* pollLoadScene();
    const CMeshAsset* pollLoadMesh();
    void cancelLoad();
    bool loadInProgress() const;
    SLoadProgress loadProgress() const;

    const CMeshAsset* mesh(FStringView name) const;
    const core::LoadedScene* scene(FStringView name) const;
    FVector<FString> availableScenes() const;
    bool isCachedScene(FStringView name) const { return isAssetCached(EAssetKind::Scene, name); }
    FString cacheSummary() const { return asset::cacheSummary(); }

    // Equirectangular source of the environment map, path relative to the deployed Resources
    // folder. Returns an invalid id when the file is missing or cannot be decoded.

  private:
    enum class ELoadKind : uint8
    {
      None,
      Scene,
      Mesh
    };

    enum class ELoadState : uint8
    {
      Idle,
      Preparing,
      Prepared,
      Publishing
    };

    void startLoad(FStringView name, ELoadKind kind);
    void prepareThreadProc();
    void prepareScene(FStringView name, bool meshOnly, SPreparedScene& prepared, std::atomic<bool>& cancel) const;
    void setProgress(ELoadStage stage, size_t done, size_t total, float fraction) const;

    // Publishing is sliced so a single frame never uploads more than c_publishSliceMs worth of assets.
    struct SPublishState;

    void beginPublish(SPublishState& state, SPreparedScene& prepared);
    bool publishSlice(SPublishState& state, SPreparedScene& prepared);
    bool finishPublishGeometry(SPublishState& state, SPreparedScene& prepared);
    void logPublishSummary(FStringView name, SPublishState& state, const SPreparedScene& prepared) const;

    core::CGpuTextureId publishTexture(const SPreparedTexture& texture);
    core::CMaterialId publishMaterial(const SPreparedMaterial& material);
    core::CGpuTextureId textureFromKey(uint64 key) const;
    const core::LoadedScene* assembleScene(FStringView name, SPreparedScene& prepared, SPublishState& state);
    const CMeshAsset* assembleMesh(FStringView name, SPreparedScene& prepared, SPublishState& state);
    const core::LoadedScene* publishScene(FStringView name, SPreparedScene& prepared);
    const CMeshAsset* publishMesh(FStringView name, SPreparedScene& prepared);

    Matrix computeWorldTransform(const core::RawSceneData& raw, int32 nodeIndex) const;

    // Worker thread, cancellation flag and the prepared scene live in the implementation unit: including
    // <thread> in a module interface breaks MSVC with an unrecoverable module import error.
    struct SAsyncLoad;


    gfx::CRenderResourceManager& m_gfxResourceManager;

    CTextureDecoder m_textureDecoder;

    FHashFlatMap<uint64, core::CGpuTextureId> m_textureCache;
    FHashFlatMap<uint64, core::CMaterialId> m_materialCache;
    CAssetCache<FString, FUniquePtr<CMeshAsset>> m_meshes;
    CAssetCache<FString, FUniquePtr<core::LoadedScene>> m_scenes;
    FHashFlatMap<core::CMaterialId, MaterialData> m_materials;

    FUniquePtr<SAsyncLoad> m_asyncLoad;
  };
}
