module;
#include <nvrhi/nvrhi.h>
#include <DirectXPackedVector.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/SharedConstants.h>
#include <Core/CheckMacros.h>
#include <algorithm>
#include <cmath>
module Engine.Graphics.RtScene;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.BufferManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;

namespace
{
  // Mirrors of the packed instance decode the culling shader does (decodeRotation and decodeScale in
  // Include/Utils.hlsli): the render queue quantizes every instance on the way in, and the
  // acceleration structure needs the world space transform of each of them on the CPU side.
  math::CMatrix instanceWorldMatrix(const InstanceTransform& instance)
  {
    const float axisX = static_cast<float>(instance.rotX) / QUATERNION_COMPONENT_SCALE;
    const float axisY = static_cast<float>(instance.rotY) / QUATERNION_COMPONENT_SCALE;
    const float axisZ = static_cast<float>(instance.rotZ) / QUATERNION_COMPONENT_SCALE;
    const float w     = std::sqrt(std::max(0.0f, 1.0f - (axisX * axisX + axisY * axisY + axisZ * axisZ)));

    const auto rotation = Quat{axisX, axisY, axisZ, w};
    const auto scale    = Vec3{DirectX::PackedVector::XMConvertHalfToFloat(instance.scaleX),
                               DirectX::PackedVector::XMConvertHalfToFloat(instance.scaleY),
                               DirectX::PackedVector::XMConvertHalfToFloat(instance.scaleZ)};

    return math::createWorldMatrixTRS(instance.position, rotation, scale);
  }

  // The engine keeps world matrices in the row vector convention (the translation sits in the last
  // row), while a ray tracing instance transform is a 3x4 matrix with the translation in the last
  // column: the linear part is transposed, the translation moves over.
  void writeInstanceTransform(const math::CMatrix& world, nvrhi::rt::AffineTransform& transform)
  {
    DirectX::XMFLOAT4X4 elements;
    DirectX::XMStoreFloat4x4(&elements, world.toSIMD());

    for (uint32 row = 0; row < 3; ++row)
    {
      transform[row * 4 + 0] = elements.m[0][row];
      transform[row * 4 + 1] = elements.m[1][row];
      transform[row * 4 + 2] = elements.m[2][row];
      transform[row * 4 + 3] = elements.m[3][row];
    }
  }

  // Whether two instance lists describe the same instances, that is whether rebuilding the structure
  // over them would produce the structure it already has.
  bool sameInstances(const FVector<nvrhi::rt::InstanceDesc>& left, const FVector<nvrhi::rt::InstanceDesc>& right)
  {
    if (left.size() != right.size())
      return false;

    for (size_t index = 0; index < left.size(); ++index)
    {
      const auto& leftInstance  = left[index];
      const auto& rightInstance = right[index];

      if (leftInstance.bottomLevelAS != rightInstance.bottomLevelAS || leftInstance.instanceID != rightInstance.instanceID ||
          leftInstance.instanceMask != rightInstance.instanceMask ||
          leftInstance.instanceContributionToHitGroupIndex != rightInstance.instanceContributionToHitGroupIndex ||
          leftInstance.flags != rightInstance.flags)
        return false;

      for (uint32 element = 0; element < 12; ++element)
      {
        if (leftInstance.transform[element] != rightInstance.transform[element])
          return false;
      }
    }

    return true;
  }
}

bool gfx::CRtScene::ensureCapacity(nvrhi::DeviceHandle device, size_t instanceCount)
{
  if (m_tlas && instanceCount <= m_capacity)
    return false;

  const size_t capacity = std::max(instanceCount, static_cast<size_t>(RT_INITIAL_TOP_LEVEL_INSTANCES));

  m_tlas = device->createAccelStruct(nvrhi::rt::AccelStructDesc{}
                                         .setTopLevelMaxInstances(capacity)
                                         .setBuildFlags(nvrhi::rt::AccelStructBuildFlags::PreferFastBuild)
                                         .setDebugName("SceneTlas"));
  CHECK_MSG(m_tlas, "Failed to create the top level acceleration structure of the scene")

  m_capacity = capacity;
  // The new structure holds nothing yet, so the next update has to build it even when the instances
  // are the ones the previous structure was already built from.
  m_tlasInvalidated = true;
  logInfo("Ray tracing scene: top level structure created for up to ", static_cast<uint64>(capacity), " instances");
  return true;
}

bool gfx::CRtScene::update(nvrhi::CommandListHandle cmdList, const core::RenderPayload& payload, const CRenderResourceManager& resources)
{
  if (!m_tlas)
    return false;

  m_instances.clear();
  m_instanceData.clear();
  m_instanceData.resize(payload.batches.size());
  m_nonOpaqueInstanceCount = 0;

  for (uint32 batchIndex = 0; batchIndex < static_cast<uint32>(payload.batches.size()); ++batchIndex)
  {
    const auto& batch = payload.batches[batchIndex];
    const auto blas   = resources.meshBlas(batch.meshId);
    if (!blas)
      continue;

    // What a shadow ray hit of this instance needs besides the transform: the material to alpha test
    // against and where the mesh's triangles sit in the shared ray tracing buffers. The material comes
    // from the mesh's render item, the same one the meshlet draws read. Indexed by the batch index,
    // which is the instance id the structure carries, so gaps for batches without a structure are
    // harmless.
    const auto geometryOffsets = resources.rtGeometryOffsets(batch.meshId);
    const auto& renderItem     = resources.meshletRenderItem(batch.meshId);
    m_instanceData[batchIndex] = GpuRtInstanceData{
        static_cast<uint32>(renderItem.materialIdx), geometryOffsets.vertexOffsetBytes, geometryOffsets.indexOffsetBytes, 0};

    // The traced lighting asks the structure which instances it may see through (RAY_FLAG_CULL_NON_OPAQUE,
    // see the RtxdiBridge headers): a transparent or transmissive material is drawn past the opaque list
    // in raster and casts nothing there, so its instances are built as non-opaque and the visibility rays
    // pass through them. Alpha masked geometry stays opaque: it blocks, as its alpha test says.
    const uint32 materialFlags = resources.materialFlags(static_cast<int32>(renderItem.materialIdx));
    const bool   isNonOpaque   = (materialFlags & (MATERIAL_FLAG_TRANSPARENT | MATERIAL_FLAG_TRANSMISSIVE)) != 0;

    for (uint32 offset = 0; offset < batch.instanceCount; ++offset)
    {
      const auto instanceIndex = static_cast<size_t>(batch.firstInstance) + offset;
      if (instanceIndex >= payload.instanceTransforms.size())
        break;

      auto descriptor = nvrhi::rt::InstanceDesc{};
      descriptor.setInstanceID(batchIndex);
      descriptor.setInstanceMask(1);
      descriptor.setBLAS(blas);
      // Rays are not allowed to slip through geometry the way a rasterizer lets a back face through, so
      // the triangle cull stays disabled; what the traced lighting does have to know is whether the
      // material is one raster never lets cast (see the material flags above).
      auto instanceFlags = nvrhi::rt::InstanceFlags::TriangleCullDisable;
      if (isNonOpaque)
      {
        instanceFlags = instanceFlags | nvrhi::rt::InstanceFlags::ForceNonOpaque;
        ++m_nonOpaqueInstanceCount;
      }
      descriptor.setFlags(instanceFlags);
      writeInstanceTransform(instanceWorldMatrix(payload.instanceTransforms[instanceIndex]), descriptor.transform);

      m_instances.push_back(descriptor);
    }
  }

  if (m_instances.size() > m_capacity)
  {
    logError("Ray tracing scene: the frame submitted ", static_cast<uint64>(m_instances.size()), " instances, more than the structure was created for");
    m_instances.resize(m_capacity);
  }

  m_instanceCount = static_cast<uint32>(m_instances.size());
  if (m_instances.empty())
    return false;

  // Rebuilding the structure is a synchronization point against the frame's own work, so it is only
  // built when the instances it holds changed: a scene that stands still keeps the structure it has,
  // which is what lets the ray traced modes run without a stall per frame.
  if (!m_tlasInvalidated && sameInstances(m_instances, m_previousInstances))
    return false;

  m_previousInstances = m_instances;
  m_tlasInvalidated   = false;

  // The per instance data rides with the rebuild: it describes the same list, and writing it costs a
  // few kilobytes of CPU side copy.
  if (const auto instanceDataBuffer = resources.bufferHandle(EBufferInstance::RtInstanceData))
  {
    const size_t capacity = instanceDataBuffer->getDesc().byteSize / sizeof(GpuRtInstanceData);
    if (m_instanceData.size() > capacity)
    {
      logError("Ray tracing scene: the frame submitted ", static_cast<uint64>(m_instanceData.size()),
               " instance data entries, more than the buffer was created for");
      m_instanceData.resize(capacity);
    }
    if (!m_instanceData.empty())
      cmdList->writeBuffer(instanceDataBuffer, m_instanceData.data(), m_instanceData.size() * sizeof(GpuRtInstanceData));

  }

  cmdList->buildTopLevelAccelStruct(m_tlas, m_instances.data(), m_instances.size(), nvrhi::rt::AccelStructBuildFlags::PreferFastBuild);
  logInfo("Ray tracing scene: ", m_nonOpaqueInstanceCount, " of ", m_instanceCount,
          " instances are non-opaque (transparent or transmissive materials)");
  return true;
}
