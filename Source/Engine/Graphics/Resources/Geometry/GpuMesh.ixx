export module Engine.Graphics.GeometryManager:GpuMesh;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.IdExport;
import Engine.Foundation.RenderTypes;


namespace gfx
{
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

    const core::SMeshDrawingInfo& drawingInfo() const noexcept { return m_drawingInfo; }

    bool isInitialized() const
    {
      return m_drawingInfo.vertexCount > 0 && m_drawingInfo.indexCount > 0;
    }

  private:
    core::SMeshDrawingInfo m_drawingInfo;
  };
}
