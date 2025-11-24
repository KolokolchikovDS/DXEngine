module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GeometryManager:GpuMesh;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.IdExport;


namespace gfx
{
  export struct SMeshDrawingInfo
  {
    uint64 vertexStart = 0;
    uint64 indexStart  = 0;
    uint64 vertexCount = 0;
    uint64 indexCount  = 0;
  };


  export class CGpuMesh
  {
  public:
    explicit CGpuMesh()
    {}
    
    void setVertexDrawingInfo(uint64 vertexStart, uint64 vertexCount)
    {
      m_drawingInfo.vertexStart  = vertexStart;
      m_drawingInfo.vertexCount  = vertexCount;
    }

    void setIndexDrawingInfo(uint64 indexStart, uint64 indexCount)
    {
      m_drawingInfo.indexStart  = indexStart;
      m_drawingInfo.indexCount  = indexCount;
    }

    const SMeshDrawingInfo& drawingInfo() const noexcept { return m_drawingInfo; }

    bool isInitialized() const
    {
      return m_drawingInfo.vertexCount > 0 && m_drawingInfo.indexCount > 0;
    }

  private:
    SMeshDrawingInfo m_drawingInfo;
  };
}
