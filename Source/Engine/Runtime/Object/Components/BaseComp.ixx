export module Engine.Runtime.GameObject.BaseComp;
import Engine.Foundation.EntityExport;

namespace object
{
  export class CBaseComp
  {
  public:
    void setOwner(EntityId ownerId) noexcept
    {
      m_ownerId = ownerId;
    }

  protected:
    EntityId m_ownerId = -1;
  };
}