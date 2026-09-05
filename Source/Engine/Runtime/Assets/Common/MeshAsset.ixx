module;
#include <utility>
export module Engine.Runtime.Assets.MeshAsset;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.IdsExport;
import Engine.Foundation.Math;


namespace asset
{
  export struct CMeshPart
  {
    core::CGpuMeshId gpuMeshId = core::CGpuMeshId::invalid();
    Vec4 bounds{};
    core::CMaterialId materialId = core::CMaterialId::invalid();
  };

  export class CMeshAsset
  {
  public:
    explicit CMeshAsset(FStringView name, FVector<CMeshPart> parts)
      : m_name{name},
        m_parts{std::move(parts)}
    {
      FVector<Vec4> partBounds;
      partBounds.reserve(m_parts.size());
      for (const auto& part : m_parts)
        partBounds.push_back(part.bounds);
      m_bounds = core::boundsFromSpheres(partBounds);
    }

    CMeshAsset(const CMeshAsset&)            = delete;
    CMeshAsset& operator=(const CMeshAsset&) = delete;

    CMeshAsset(CMeshAsset&&) noexcept            = default;
    CMeshAsset& operator=(CMeshAsset&&) noexcept = default;

    const FVector<CMeshPart>& parts() const noexcept { return m_parts; }
    const Vec4& bounds() const noexcept { return m_bounds; }
    FStringView name() const noexcept { return m_name; }

  private:
    FString m_name;
    FVector<CMeshPart> m_parts;
    Vec4 m_bounds{};
  };
}