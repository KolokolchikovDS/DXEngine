export module Engine.Runtime.Assets.MeshManager:Mesh;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;


namespace asset
{
  export class CMesh : public core::CEntity
  {
  public:
    explicit CMesh(const FString& name, EntityId id, gfx::CAllocatedMeshHandle handle)
      : CEntity{id},
        m_name{name},
        m_gfxHandle{handle}
    {
    }

  private:
    FString m_name;
    gfx::CAllocatedMeshHandle m_gfxHandle;
  };
}