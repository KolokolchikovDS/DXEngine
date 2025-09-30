module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.MeshBufferAllocator;
import Engine.Graphics.GraphicsEngine.Mesh;
import Engine.Foundation.CoreTypes;


namespace gfx
{
  constexpr uint64 c_defaultBufferVerticesNum = 4096;
  constexpr uint64 c_defaultBufferIndexesNum  = 4096;

  export class CMeshBufferAllocator
  {
  public:
    explicit CMeshBufferAllocator(nvrhi::IDevice*);
    ~CMeshBufferAllocator();

    FUniquePtr<CMesh> allocateMesh(const SMeshRawData&);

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