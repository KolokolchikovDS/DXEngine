module;
#include <utility>
#include <algorithm>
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
      Vec3 minCorner{FLT_MAX, FLT_MAX, FLT_MAX};
      Vec3 maxCorner{-FLT_MAX, -FLT_MAX, -FLT_MAX};
      for (const auto& part : m_parts)
      {
        const auto center = Vec3{part.bounds.x(), part.bounds.y(), part.bounds.z()};
        const auto radius = Vec3{part.bounds.w(), part.bounds.w(), part.bounds.w()};
        minCorner = Vec3{std::min(minCorner.x(), center.x() - radius.x()),
                         std::min(minCorner.y(), center.y() - radius.y()),
                         std::min(minCorner.z(), center.z() - radius.z())};
        maxCorner = Vec3{std::max(maxCorner.x(), center.x() + radius.x()),
                         std::max(maxCorner.y(), center.y() + radius.y()),
                         std::max(maxCorner.z(), center.z() + radius.z())};
      }
      const auto center = (minCorner + maxCorner) * 0.5f;
      m_bounds          = Vec4{center.x(), center.y(), center.z(), maxCorner.distance(center)};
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