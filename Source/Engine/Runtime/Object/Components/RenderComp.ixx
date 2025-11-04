export module Engine.Runtime.GameObject.RenderComp;
import Engine.Foundation.EntityExport;
import Engine.Runtime.Assets.MeshManager;


namespace object
{
  class CRenderComp
  {
  public:
    explicit CRenderComp(EntityId);

  private:
    EntityId m_ownerId;
    asset::CMeshHandle m_mesh;
    
  };
}