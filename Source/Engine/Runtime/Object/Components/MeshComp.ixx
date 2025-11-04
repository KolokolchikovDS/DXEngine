export module Engine.Runtime.GameObject.MeshComp;
import Engine.Foundation.EntityExport;

namespace object
{
  class CMeshComp
  {
    public:
    explicit CMeshComp(EntityId);


  private:
    EntityId m_ownerId;
  };
}