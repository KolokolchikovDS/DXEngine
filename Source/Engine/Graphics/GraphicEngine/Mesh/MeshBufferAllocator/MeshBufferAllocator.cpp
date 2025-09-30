module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.MeshBufferAllocator;
import Engine.Graphics.GraphicsEngine.Vertex;
import Engine.Graphics.GraphicsEngine.Mesh;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import <cassert>;
import <memory>;


gfx::CMeshBufferAllocator::CMeshBufferAllocator(nvrhi::IDevice* device)
  : m_device{device}
{
  assert(m_device);
  m_maxBufferVertexes = c_defaultBufferVerticesNum;
  m_maxBufferIndexes  = c_defaultBufferIndexesNum;
  m_vertexBuffer      = createVertexBuffer(m_maxBufferVertexes);
  m_indexBuffer       = createIndexBuffer(m_maxBufferIndexes);
}

gfx::CMeshBufferAllocator::~CMeshBufferAllocator()
{
  m_device       = nullptr;
  m_vertexBuffer = nullptr;
  m_indexBuffer  = nullptr;
}

FUniquePtr<gfx::CMesh> gfx::CMeshBufferAllocator::allocateMesh(const SMeshRawData& data)
{
  assert(!data.vertices.empty() && !data.indices.empty());
  if (data.vertices.empty() || data.indices.empty())
    return nullptr;

  if (m_currentBufferVertexCount + data.vertices.size() > m_maxBufferVertexes)
    reallocateVertexBuffer(m_currentBufferVertexCount + data.vertices.size());

  if (m_currentBufferIndexCount + data.indices.size() > m_maxBufferIndexes)
    reallocateIndexBuffer(m_currentBufferIndexCount + data.indices.size());

  auto cmd = m_device->createCommandList();
  cmd->open();
  cmd->writeBuffer(m_vertexBuffer, data.vertices.data(), data.vertices.size() * m_vertexSize, m_currentBufferVertexCount * m_vertexSize);
  cmd->writeBuffer(m_indexBuffer, data.indices.data(), data.indices.size() * m_indexSize, m_currentBufferIndexCount * m_indexSize);
  cmd->close();
  m_device->executeCommandList(cmd);

  FUniquePtr<CMesh> pMesh = std::make_unique<CMesh>();
  pMesh->setVertexDrawingInfo(m_vertexBuffer, m_currentBufferVertexCount, data.vertices.size());
  pMesh->setIndexDrawingInfo(m_indexBuffer, m_currentBufferIndexCount, data.indices.size());

  m_currentBufferVertexCount += data.vertices.size();
  m_currentBufferIndexCount += data.indices.size();
  return pMesh;
}

nvrhi::BufferHandle gfx::CMeshBufferAllocator::createVertexBuffer(uint64 numVertices) const
{
  nvrhi::BufferDesc vertexBufferDesc;
  vertexBufferDesc.byteSize       = static_cast<uint64>(m_vertexSize) * numVertices;
  vertexBufferDesc.debugName      = "Static Geo Vertex Buffer";
  vertexBufferDesc.canHaveUAVs    = false;
  vertexBufferDesc.isVertexBuffer = true;
  vertexBufferDesc.cpuAccess      = nvrhi::CpuAccessMode::None;
  vertexBufferDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::VertexBuffer);
  auto buffer = m_device->createBuffer(vertexBufferDesc);
  assert(buffer);
  return buffer;
}

nvrhi::BufferHandle gfx::CMeshBufferAllocator::createIndexBuffer(uint64 numIndices) const
{
  nvrhi::BufferDesc indexBufferDesc;
  indexBufferDesc.byteSize      = static_cast<uint64>(m_indexSize) * numIndices;
  indexBufferDesc.debugName     = "Static Geo Index Buffer";
  indexBufferDesc.canHaveUAVs   = false;
  indexBufferDesc.isIndexBuffer = true;
  indexBufferDesc.cpuAccess     = nvrhi::CpuAccessMode::None;
  indexBufferDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::IndexBuffer);
  auto buffer = m_device->createBuffer(indexBufferDesc);
  assert(buffer);
  return buffer;
}

void gfx::CMeshBufferAllocator::reallocateVertexBuffer(uint64 requiredSize)
{
  if (requiredSize < m_maxBufferVertexes * 2)
    m_maxBufferVertexes *= 2;
  else
    m_maxBufferVertexes = (m_maxBufferVertexes + requiredSize) * 2;

  auto newBuffer = createVertexBuffer(m_maxBufferVertexes);
  auto cmd       = m_device->createCommandList();
  cmd->open();
  cmd->copyBuffer(newBuffer, 0, m_vertexBuffer, 0, m_vertexSize * m_currentBufferVertexCount);
  cmd->close();
  m_device->executeCommandList(cmd);
  m_device->waitForIdle();
  m_vertexBuffer = newBuffer;
  m_device->runGarbageCollection();
  getEventStorage().OnVertexBufferReallocated.invokeAll(m_vertexBuffer);
}

void gfx::CMeshBufferAllocator::reallocateIndexBuffer(uint64 requiredSize)
{
  if (requiredSize < m_maxBufferIndexes * 2)
    m_maxBufferIndexes *= 2;
  else
    m_maxBufferIndexes = (m_maxBufferIndexes + requiredSize) * 2;

  auto newBuffer = createIndexBuffer(m_maxBufferIndexes);
  auto cmd       = m_device->createCommandList();
  cmd->open();
  cmd->copyBuffer(newBuffer, 0, m_indexBuffer, 0, m_indexSize * m_currentBufferIndexCount);
  cmd->close();
  m_device->executeCommandList(cmd);
  m_device->waitForIdle();
  m_indexBuffer = newBuffer;
  m_device->runGarbageCollection();
  getEventStorage().OnIndexBufferReallocated.invokeAll(m_indexBuffer);
}