module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Utils;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import <string>;

import Engine.Foundation.Logger;


export namespace gfx
{
  nvrhi::VertexAttributeDesc createVertexAttributeDesc(core::EVertexAttribute attribute, std::string_view name, int32 bufferIndex);

  bool checkShaderHandle(nvrhi::ShaderHandle handle, std::string_view shaderName);





  
  template <typename Type>
  nvrhi::BufferHandle createUploadBuffer(nvrhi::DeviceHandle device, int32 countTypes, std::string_view name)
  {
    nvrhi::BufferDesc uploadDesc;
    uploadDesc.byteSize     = sizeof(Type) * countTypes;
    uploadDesc.debugName    = name;
    uploadDesc.structStride = sizeof(Type);
    uploadDesc.cpuAccess    = nvrhi::CpuAccessMode::Write;
    uploadDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopySource);
    return device->createBuffer(uploadDesc);
  }

  template <typename Type>
  nvrhi::BufferHandle createGpuStructuredBuffer(nvrhi::DeviceHandle device, int32 countTypes, std::string_view name)
  {
    nvrhi::BufferDesc gpuDesc;
    gpuDesc.byteSize     = sizeof(Type) * countTypes;
    gpuDesc.structStride = sizeof(Type);
    gpuDesc.debugName    = name;
    gpuDesc.cpuAccess    = nvrhi::CpuAccessMode::None;
    gpuDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);
    gpuDesc.canHaveUAVs     = true;
    gpuDesc.canHaveRawViews = true;
    return device->createBuffer(gpuDesc);
  }

  template <typename Type>
  void updateGpuBuffer(
      nvrhi::DeviceHandle device,
      nvrhi::BufferHandle uploadBuffer,
      nvrhi::BufferHandle gpuBuffer,
      const void* data,
      size_t size)
  {
    auto pBuffer = device->mapBuffer(uploadBuffer, nvrhi::CpuAccessMode::Write);
    assert(pBuffer);
    
    memcpy(pBuffer, data, size * sizeof(Type));
    device->unmapBuffer(uploadBuffer);

    auto commandList = device->createCommandList();
    commandList->open();

    commandList->copyBuffer(
        gpuBuffer,
        0,
        uploadBuffer,
        0,
        size * sizeof(Type));

    commandList->close();

    device->executeCommandList(commandList); // TODO: return command list instead execute
  }
}