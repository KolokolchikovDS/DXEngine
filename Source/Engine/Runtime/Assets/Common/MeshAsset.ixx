module;
#include <utility>
export module Engine.Runtime.Assets.MeshAsset;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.Math;


namespace asset
{
  export class CMeshAsset
  {
  public:
    explicit CMeshAsset(
        FStringView name,
        const Vec4& bounds,
        core::CAssetId assetId,
        core::CGpuMeshId gpuMeshId,
        core::CMaterialId materialId)
      : m_name{name},
        m_bounds{bounds},
        m_assetId{assetId},
        m_gpuMeshId{gpuMeshId},
        m_materialId{materialId}
    {
    }

    CMeshAsset(const CMeshAsset&)            = delete;
    CMeshAsset& operator=(const CMeshAsset&) = delete;

    CMeshAsset(CMeshAsset&& rhs) noexcept
      : m_name{std::exchange(rhs.m_name, {})},
        m_bounds{std::exchange(rhs.m_bounds, {})},
        m_assetId{std::exchange(rhs.m_assetId, core::CAssetId::invalid())},
        m_gpuMeshId{std::exchange(rhs.m_gpuMeshId, core::CGpuMeshId::invalid())},
        m_materialId{std::exchange(rhs.m_materialId, core::CMaterialId::invalid())}
    {
    }

    CMeshAsset& operator=(CMeshAsset&& rhs) noexcept
    {
      m_name       = std::exchange(rhs.m_name, {});
      m_bounds     = std::exchange(rhs.m_bounds, {});
      m_assetId    = std::exchange(rhs.m_assetId, core::CAssetId::invalid());
      m_gpuMeshId  = std::exchange(rhs.m_gpuMeshId, core::CGpuMeshId::invalid());
      m_materialId = std::exchange(rhs.m_materialId, core::CMaterialId::invalid());
      return *this;
    }

    core::CAssetId assetId() const noexcept { return m_assetId; }
    const Vec4& bounds() const noexcept { return m_bounds; }
    core::CGpuMeshId gpuId() const noexcept { return m_gpuMeshId; }
    FStringView name() const noexcept { return m_name; }
    core::CMaterialId materialId() const noexcept { return m_materialId; }

  private:
    FString m_name;
    Vec4 m_bounds;
    core::CAssetId m_assetId;
    core::CGpuMeshId m_gpuMeshId;
    core::CMaterialId m_materialId;
  };
}