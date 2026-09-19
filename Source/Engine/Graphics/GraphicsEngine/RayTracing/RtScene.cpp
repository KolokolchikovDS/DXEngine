module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
module Engine.Graphics.RtScene;

import Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

namespace
{
  constexpr uint32 c_vertexStride = sizeof(float) * 3;

  // Half extent of the ground plane of the debug set, meters: it has to reach past everything the
  // default camera sees of the scene floor.
  constexpr float c_groundHalfExtent = 60.0f;

  uint32 appendVertex(FVector<float>& vertices, float x, float y, float z)
  {
    const auto index = static_cast<uint32>(vertices.size() / 3);
    vertices.push_back(x);
    vertices.push_back(y);
    vertices.push_back(z);
    return index;
  }

  void appendGroundPlane(FVector<float>& vertices, FVector<uint32>& indices)
  {
    const uint32 first = appendVertex(vertices, -c_groundHalfExtent, 0.0f, -c_groundHalfExtent);
    appendVertex(vertices, c_groundHalfExtent, 0.0f, -c_groundHalfExtent);
    appendVertex(vertices, c_groundHalfExtent, 0.0f, c_groundHalfExtent);
    appendVertex(vertices, -c_groundHalfExtent, 0.0f, c_groundHalfExtent);

    indices.insert(indices.end(), {first + 0, first + 2, first + 1, first + 0, first + 3, first + 2});
  }

  // Box of the debug set: eight corners in xyz sign bit order, then two triangles per face. The
  // winding does not matter - the debug instance is built with triangle culling disabled, the way
  // two sided scene geometry will be.
  void appendBox(FVector<float>& vertices, FVector<uint32>& indices, float centerX, float centerY, float centerZ, float halfX, float halfY, float halfZ)
  {
    const uint32 first = static_cast<uint32>(vertices.size() / 3);
    for (uint32 corner = 0; corner < 8; ++corner)
    {
      const float offsetX = (corner & 1) != 0 ? halfX : -halfX;
      const float offsetY = (corner & 2) != 0 ? halfY : -halfY;
      const float offsetZ = (corner & 4) != 0 ? halfZ : -halfZ;
      appendVertex(vertices, centerX + offsetX, centerY + offsetY, centerZ + offsetZ);
    }

    constexpr uint32 c_boxTriangles[36] = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7, 0, 4, 6, 0, 6, 2,
                                           1, 5, 7, 1, 7, 3, 0, 1, 5, 0, 5, 4, 2, 6, 7, 2, 7, 3};
    for (const uint32 corner : c_boxTriangles)
      indices.push_back(first + corner);
  }
}

void gfx::CRtScene::create(nvrhi::DeviceHandle device)
{
  if (m_tlas)
    return;

  buildDebugGeometry(device.Get());
}

void gfx::CRtScene::buildDebugGeometry(nvrhi::IDevice* device)
{
  FVector<float> vertices;
  FVector<uint32> indices;
  appendGroundPlane(vertices, indices);
  appendBox(vertices, indices, 0.0f, 2.0f, 0.0f, 2.0f, 2.0f, 2.0f);
  appendBox(vertices, indices, 8.0f, 1.0f, -6.0f, 1.0f, 1.0f, 1.0f);
  appendBox(vertices, indices, -7.0f, 3.0f, 5.0f, 3.0f, 3.0f, 3.0f);
  appendBox(vertices, indices, 14.0f, 6.0f, 3.0f, 1.0f, 6.0f, 1.0f);

  m_vertexBuffer = createRtGeometryBuffer(device, vertices.size(), sizeof(float), "RtDebugSceneVertices", false);
  m_indexBuffer  = createRtGeometryBuffer(device, indices.size(), sizeof(uint32), "RtDebugSceneIndices", true);
  CHECK_MSG(m_vertexBuffer && m_indexBuffer, "Failed to create the ray tracing geometry buffers");

  const auto geometry = nvrhi::rt::GeometryDesc{}
                            .setTriangles(nvrhi::rt::GeometryTriangles{}
                                              .setIndexBuffer(m_indexBuffer)
                                              .setVertexBuffer(m_vertexBuffer)
                                              .setIndexFormat(nvrhi::Format::R32_UINT)
                                              .setVertexFormat(nvrhi::Format::RGB32_FLOAT)
                                              .setVertexStride(c_vertexStride)
                                              .setIndexCount(static_cast<uint32>(indices.size()))
                                              .setVertexCount(static_cast<uint32>(vertices.size() / 3)))
                            .setFlags(nvrhi::rt::GeometryFlags::Opaque);

  m_blas = device->createAccelStruct(nvrhi::rt::AccelStructDesc{}
                                         .addBottomLevelGeometry(geometry)
                                         .setBuildFlags(nvrhi::rt::AccelStructBuildFlags::PreferFastTrace)
                                         .setDebugName("RtDebugSceneBlas"));
  m_tlas = device->createAccelStruct(nvrhi::rt::AccelStructDesc{}
                                         .setTopLevelMaxInstances(1)
                                         .setBuildFlags(nvrhi::rt::AccelStructBuildFlags::PreferFastTrace)
                                         .setDebugName("RtDebugSceneTlas"));
  CHECK_MSG(m_blas && m_tlas, "Failed to create the ray tracing acceleration structures");

  const auto instance = nvrhi::rt::InstanceDesc{}
                            .setInstanceID(0)
                            .setInstanceMask(1)
                            .setFlags(nvrhi::rt::InstanceFlags::TriangleCullDisable)
                            .setBLAS(m_blas);

  // The set is static, so it is uploaded and built once, before the first frame traces against it.
  auto cmdList = device->createCommandList();
  cmdList->open();
  cmdList->writeBuffer(m_vertexBuffer, vertices.data(), vertices.size() * sizeof(float));
  cmdList->writeBuffer(m_indexBuffer, indices.data(), indices.size() * sizeof(uint32));
  cmdList->buildBottomLevelAccelStruct(m_blas, &geometry, 1, nvrhi::rt::AccelStructBuildFlags::PreferFastTrace);
  cmdList->buildTopLevelAccelStruct(m_tlas, &instance, 1, nvrhi::rt::AccelStructBuildFlags::PreferFastTrace);
  cmdList->close();
  device->executeCommandList(cmdList);
  device->waitForIdle();

  m_instanceCount = 1;
  m_triangleCount = static_cast<uint32>(indices.size() / 3);
  logInfo("Ray tracing debug geometry: ", m_triangleCount, " triangles, ", m_instanceCount, " instance in the top level structure");
}
