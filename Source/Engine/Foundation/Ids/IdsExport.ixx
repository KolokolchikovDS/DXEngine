export module Engine.Foundation.IdsExport;

export import Engine.Foundation.Id;

namespace core
{
  export struct CAssetIdTag
  {
  };

  export struct CGpuBufferIdTag
  {
  };

  export struct CGpuMeshIdTag
  {
  };

  export struct CGpuTextureIdTag
  {
  };

  export struct CMaterialIdTag
  {
  };

  export struct CObjectIdTag
  {
  };

  export using CAssetId     = CId<CAssetIdTag, c_startAssetIdGeneration>;
  export using CGpuBufferId = CId<CGpuBufferIdTag, c_startGpuBufferIdGeneration>;
  export using CGpuMeshId   = CId<CGpuMeshIdTag, c_startGpuMeshIdGeneration>;
  export using CGpuTextureId = CId<CGpuTextureIdTag, c_startGpuTextureIdGeneration>;
  export using CMaterialId  = CId<CMaterialIdTag, c_startMaterialIdGeneration>;
  export using CObjectId    = CId<CObjectIdTag, c_startObjectIdGeneration>;
}