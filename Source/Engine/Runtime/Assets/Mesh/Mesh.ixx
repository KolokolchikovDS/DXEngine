export module Engine.Runtime.Assets.MeshManager:Mesh;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;


namespace asset
{
  export class CMesh : public core::CEntity
  {
  public:
    explicit CMesh(const FString& name, EntityId id, EntityId id)
      : CEntity{id},
        m_name{name},
        m_id{handle}
    {
    }

  private:
    FString m_name;
    EntityId m_id;
  };
}