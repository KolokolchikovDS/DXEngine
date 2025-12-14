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
    explicit CGpuMesh() = default;
    
    void setVertexDrawingInfo(uint32 vertexStart )
    {
      m_renderItem.vertexStart  = vertexStart;
    }

    void setIndexDrawingInfo(uint32 indexStart, uint32 indexCount)
    {
      m_renderItem.indexStart  = indexStart;
      m_renderItem.indexCount  = indexCount;
    }

    const core::SMeshDrawingInfo& renderItem() const noexcept { return m_renderItem; }

    bool isInitialized() const
    {
      return m_renderItem.indexCount > 0;
    }

  private:
    core::SMeshDrawingInfo m_renderItem;
  };
}
