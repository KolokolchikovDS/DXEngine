module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.AllocatedMeshManager:AllocatedMesh;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.MeshId;


namespace gfx
{
  export struct SMeshDrawingInfo
  {
    nvrhi::BufferHandle vertexBuffer;
    nvrhi::BufferHandle indexBuffer;
    uint64 vertexStart = 0;
    uint64 indexStart  = 0;
    uint64 vertexCount = 0;
    uint64 indexCount  = 0;
  };


  export class CAllocatedMesh
  {
  public:
    explicit CAllocatedMesh(core::CMeshId id)
      : m_id{id},
        m_vertexBufferReallocatedEvent
        {createEventHandler(&getEventStorage().OnVertexBufferReallocated, this, &CAllocatedMesh::setVertexBuffer)},
        m_indexBufferReallocatedEvent
        {createEventHandler(&getEventStorage().OnIndexBufferReallocated, this, &CAllocatedMesh::setIndexBuffer)}
    {
    }

    core::CMeshId meshId() const noexcept { return m_id; }
    void setVertexBuffer(nvrhi::BufferHandle vertexBuffer) { m_drawingInfo.vertexBuffer = vertexBuffer; }
    void setIndexBuffer(nvrhi::BufferHandle indexBuffer) { m_drawingInfo.indexBuffer = indexBuffer; }

    void setVertexDrawingInfo(nvrhi::BufferHandle vertexBuffer, uint64 vertexStart, uint64 vertexCount)
    {
      m_drawingInfo.vertexBuffer = vertexBuffer;
      m_drawingInfo.vertexStart  = vertexStart;
      m_drawingInfo.vertexCount  = vertexCount;
    }

    void setIndexDrawingInfo(nvrhi::BufferHandle indexBuffer, uint64 indexStart, uint64 indexCount)
    {
      m_drawingInfo.indexBuffer = indexBuffer;
      m_drawingInfo.indexStart  = indexStart;
      m_drawingInfo.indexCount  = indexCount;
    }

    const SMeshDrawingInfo& drawingInfo() const noexcept { return m_drawingInfo; }

    bool isInitialized() const
    {
      return m_drawingInfo.vertexBuffer && m_drawingInfo.indexBuffer && m_drawingInfo.vertexCount > 0 && m_drawingInfo.indexCount > 0;
    }

  private:
    core::CMeshId m_id;
    SMeshDrawingInfo m_drawingInfo;
    EventHandler<nvrhi::BufferHandle> m_vertexBufferReallocatedEvent;
    EventHandler<nvrhi::BufferHandle> m_indexBufferReallocatedEvent;
  };
}