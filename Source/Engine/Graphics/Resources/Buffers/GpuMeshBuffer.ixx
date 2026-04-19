module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Buffers.GpuMesh;

import Engine.Graphics.Core.Constants;
import Engine.Foundation.RenderTypes;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;


namespace gfx
{
  constexpr uint32 c_defaultBufferVerticesNum = 65'536;
  constexpr uint32 c_defaultBufferIndexesNum  = 65'536;

  export class CGpuMeshBuffer
  {
  public:
    explicit CGpuMeshBuffer(nvrhi::IDevice*);
    ~CGpuMeshBuffer();

    core::CGpuMesh allocateMesh(const core::SMeshRawData&);

    nvrhi::BufferHandle vertexBuffer() const noexcept { return m_vertexBuffer; }
    nvrhi::BufferHandle indexBuffer() const noexcept { return m_indexBuffer; }

  private:
    nvrhi::BufferHandle createVertexBuffer(uint32) const;
    nvrhi::BufferHandle createIndexBuffer(uint32) const;
    void reallocateVertexBuffer(uint32);
    void reallocateIndexBuffer(uint32);

    nvrhi::DeviceHandle m_device;
    nvrhi::BufferHandle m_vertexBuffer;
    nvrhi::BufferHandle m_indexBuffer;
    uint32 m_currentBufferVertexCount = 0u;
    uint32 m_currentBufferIndexCount  = 0u;
    uint32 m_maxBufferVertices        = 0u;
    uint32 m_maxBufferIndexes         = 0u;

    static constexpr uint64 m_vertexSize = sizeof(core::SMeshRawData::VertexType);
    static constexpr uint64 m_indexSize  = sizeof(core::SMeshRawData::IndexType);
  };
}

gfx::CGpuMeshBuffer::CGpuMeshBuffer(nvrhi::IDevice* device)
  : m_device{device}
{
  assert(m_device);
  m_maxBufferVertices = c_defaultBufferVerticesNum;
  m_maxBufferIndexes  = c_defaultBufferIndexesNum;
  m_vertexBuffer      = createVertexBuffer(m_maxBufferVertices);
  m_indexBuffer       = createIndexBuffer(m_maxBufferIndexes);
}

gfx::CGpuMeshBuffer::~CGpuMeshBuffer()
{
  m_vertexBuffer = nullptr;
  m_indexBuffer  = nullptr;
  m_device->runGarbageCollection();
  m_device = nullptr;
}

core::CGpuMesh gfx::CGpuMeshBuffer::allocateMesh(const core::SMeshRawData& data)
{
  assert(!data.vertices.empty() && !data.indices.empty());

  const uint32 vCount = static_cast<uint32>(data.vertices.size());
  const uint32 iCount = static_cast<uint32>(data.indices.size());

  if (m_currentBufferVertexCount + vCount > m_maxBufferVertices)
    reallocateVertexBuffer(m_currentBufferVertexCount + vCount);

  if (m_currentBufferIndexCount + iCount > m_maxBufferIndexes)
    reallocateIndexBuffer(m_currentBufferIndexCount + iCount);

  auto cmd = m_device->createCommandList();
  cmd->open();
  cmd->writeBuffer(m_vertexBuffer, data.vertices.data(), vCount * m_vertexSize, m_currentBufferVertexCount * m_vertexSize);
  cmd->writeBuffer(m_indexBuffer, data.indices.data(), iCount * m_indexSize, m_currentBufferIndexCount * m_indexSize);
  cmd->close();
  m_device->executeCommandList(cmd);

  core::CGpuMesh mesh{};
  mesh.setVertexDrawingInfo(static_cast<int32>(m_currentBufferVertexCount));
  mesh.setIndexDrawingInfo(static_cast<uint32>(m_currentBufferIndexCount), static_cast<int32>(data.indices.size()));

  m_currentBufferVertexCount += vCount;
  m_currentBufferIndexCount += iCount;
  return mesh;
}

nvrhi::BufferHandle gfx::CGpuMeshBuffer::createVertexBuffer(uint32 numVertices) const
{
  nvrhi::BufferDesc vertexBufferDesc;
  vertexBufferDesc.byteSize       = m_vertexSize * numVertices;
  vertexBufferDesc.debugName      = "Vertex Buffer";
  vertexBufferDesc.canHaveUAVs    = false;
  vertexBufferDesc.isVertexBuffer = true;
  vertexBufferDesc.cpuAccess      = nvrhi::CpuAccessMode::None;
  vertexBufferDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::VertexBuffer);
  auto buffer = m_device->createBuffer(vertexBufferDesc);
  assert(buffer);
  return buffer;
}

nvrhi::BufferHandle gfx::CGpuMeshBuffer::createIndexBuffer(uint32 numIndices) const
{
  nvrhi::BufferDesc indexBufferDesc;
  indexBufferDesc.byteSize      = m_indexSize * numIndices;
  indexBufferDesc.debugName     = "Index Buffer";
  indexBufferDesc.canHaveUAVs   = false;
  indexBufferDesc.isIndexBuffer = true;
  indexBufferDesc.cpuAccess     = nvrhi::CpuAccessMode::None;
  indexBufferDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::IndexBuffer);
  indexBufferDesc.format = c_indexBufferFormat;
  auto buffer            = m_device->createBuffer(indexBufferDesc);
  assert(buffer);
  return buffer;
}

void gfx::CGpuMeshBuffer::reallocateVertexBuffer(uint32 requiredCapacity)
{
  m_maxBufferVertices = std::max(requiredCapacity + c_defaultBufferVerticesNum, m_maxBufferVertices * 2);

  auto newBuffer = createVertexBuffer(m_maxBufferVertices);

  auto cmd = m_device->createCommandList();
  cmd->open();
  cmd->copyBuffer(newBuffer, 0, m_vertexBuffer, 0, m_vertexSize * m_currentBufferVertexCount);
  cmd->close();
  m_device->executeCommandList(cmd);
  m_device->waitForIdle();
  m_vertexBuffer = newBuffer;
  m_device->runGarbageCollection();
}

void gfx::CGpuMeshBuffer::reallocateIndexBuffer(uint32 requiredCapacity)
{
  m_maxBufferIndexes = std::max(requiredCapacity + c_defaultBufferIndexesNum, m_maxBufferIndexes * 2);

  auto newBuffer = createIndexBuffer(m_maxBufferIndexes);

  auto cmd = m_device->createCommandList();
  cmd->open();
  cmd->copyBuffer(newBuffer, 0, m_indexBuffer, 0, m_indexSize * m_currentBufferIndexCount);
  cmd->close();
  m_device->executeCommandList(cmd);
  m_device->waitForIdle();
  m_indexBuffer = newBuffer;
  m_device->runGarbageCollection();
}