export module Engine.Foundation.IResourceHandle;
import Engine.Foundation.EntityId;
import Engine.Foundation.Entity;

namespace core
{
  export enum class EResourceType
  {
    GpuMesh,
    AssetMesh,
    
  };


  export class IResourceHandle
  {
  public:
    virtual ~IResourceHandle() = default;
    virtual EntityId id() const = 0;
    virtual bool exist() const = 0;
    virtual const CEntity* resource() const = 0;
    virtual EResourceType type() const = 0;
    virtual void clear() = 0;
  };
}