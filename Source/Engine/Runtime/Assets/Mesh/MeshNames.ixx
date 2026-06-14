module;
#include <string>
export module Engine.Runtime.Assets.MeshNames;

using namespace std::literals;

export namespace asset
{
  constexpr auto c_duckMeshName = "Duck"sv;
  constexpr auto c_helmetMeshName = "Helmet"sv;
  constexpr auto c_suzanneMeshName = "Suzanne"sv;
}