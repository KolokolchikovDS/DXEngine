export module Engine.Graphics.GraphicsEngine.Mesh:Data;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine.Vertex;


export namespace gfx
{
  struct SMeshRawData
  {
    using VertexType = SVertex;
    using IndexType = uint32;
    
    FVector<VertexType> vertices;
    FVector<IndexType> indices;    
  };
} 