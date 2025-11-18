export module Engine.Foundation.IdConstants;
import Engine.Foundation.CoreTypes;

export namespace core
{
  using IdType = int32;
  
  constexpr IdType c_invalidId   = -1;

  constexpr IdType c_startMeshIdGeneration = 1'000;
  constexpr IdType c_startMaterialIdGeneration = 50'000;
  constexpr IdType c_startAssetIdGeneration = 100'000;
  
  constexpr IdType c_startObjectIdGeneration = 10'000'000;

}