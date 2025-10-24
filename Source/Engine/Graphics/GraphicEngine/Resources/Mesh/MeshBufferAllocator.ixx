module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.AllocatedMeshManager:MeshBufferAllocator;
import :AllocatedMesh;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetTypes;
import Engine.Foundation.EntityIdGenerator;


namespace gfx
{
  constexpr uint64 c_defaultBufferVerticesNum = 4096;
  constexpr uint64 c_defaultBufferIndexesNum  = 4096;

  export class CMeshBufferAllocator
  {
  public:
    explicit CMeshBufferAllocator(nvrhi::IDevice*);
    ~CMeshBufferAllocator();

    FUniquePtr<CAllocatedMesh> allocateMesh(const SMeshRawData&);

  private:
    nvrhi::BufferHandle createVertexBuffer(uint64) const;
    nvrhi::BufferHandle createIndexBuffer(uint64) const;
    void reallocateVertexBuffer(uint64);
    void reallocateIndexBuffer(uint64);
    
    nvrhi::DeviceHandle m_device;
    nvrhi::BufferHandle m_vertexBuffer;
    nvrhi::BufferHandle m_indexBuffer;
    uint64 m_currentBufferVertexCount = 0u;
    uint64 m_currentBufferIndexCount = 0u;
    uint64 m_maxBufferVertices = 0u;
    uint64 m_maxBufferIndexes = 0u;
    
    static constexpr uint64 m_vertexSize = sizeof(SMeshRawData::VertexType);
    static constexpr uint64 m_indexSize = sizeof(SMeshRawData::IndexType);
  };
}

gfx::CMeshBufferAllocator::CMeshBufferAllocator(nvrhi::IDevice* device)
  : m_device{device}
{
  assert(m_device);
  m_maxBufferVertices = c_defaultBufferVerticesNum;
  m_maxBufferIndexes  = c_defaultBufferIndexesNum;
  m_vertexBuffer      = createVertexBuffer(m_maxBufferVertices);
  m_indexBuffer       = createIndexBuffer(m_maxBufferIndexes);
}

gfx::CMeshBufferAllocator::~CMeshBufferAllocator()
{
  m_vertexBuffer = nullptr;
  m_indexBuffer  = nullptr;
  m_device->runGarbageCollection();
  m_device = nullptr;
}

FUniquePtr<gfx::CAllocatedMesh> gfx::CMeshBufferAllocator::allocateMesh(const SMeshRawData& data)
{
  assert(!data.vertices.empty() && !data.indices.empty());
  if (data.vertices.empty() || data.indices.empty())
    return nullptr;

  const uint64 vCount = static_cast<uint64>(data.vertices.size());
  const uint64 iCount = static_cast<uint64>(data.indices.size());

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

  FUniquePtr<CAllocatedMesh> pMesh = makeUniquePtr<CAllocatedMesh>(generateEntityId());
  pMesh->setVertexDrawingInfo(m_vertexBuffer, m_currentBufferVertexCount, vCount);
  pMesh->setIndexDrawingInfo(m_indexBuffer, m_currentBufferIndexCount, data.indices.size());

  m_currentBufferVertexCount += vCount;
  m_currentBufferIndexCount += iCount;
  return pMesh;
}

nvrhi::BufferHandle gfx::CMeshBufferAllocator::createVertexBuffer(uint64 numVertices) const
{
  nvrhi::BufferDesc vertexBufferDesc;
  vertexBufferDesc.byteSize       = m_vertexSize * numVertices;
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
  indexBufferDesc.byteSize      = m_indexSize * numIndices;
  indexBufferDesc.debugName     = "Static Geo Index Buffer";
  indexBufferDesc.canHaveUAVs   = false;
  indexBufferDesc.isIndexBuffer = true;
  indexBufferDesc.cpuAccess     = nvrhi::CpuAccessMode::None;
  indexBufferDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::IndexBuffer);
  auto buffer = m_device->createBuffer(indexBufferDesc);
  assert(buffer);
  return buffer;
}

void gfx::CMeshBufferAllocator::reallocateVertexBuffer(uint64 requiredCapacity)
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
  getEventStorage().OnVertexBufferReallocated.invokeAll(m_vertexBuffer);
}

void gfx::CMeshBufferAllocator::reallocateIndexBuffer(uint64 requiredCapacity)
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
  getEventStorage().OnIndexBufferReallocated.invokeAll(m_indexBuffer);
}