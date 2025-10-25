export module Engine.Runtime.Assets.PrimitiveMeshManager;
import :PrimitiveCreationData;
import :PrimitiveGenerator;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;
import <optional>;


namespace asset
{
  export enum class EPrimitiveType : int32
  {
    Box,
    Sphere,
    Geosphere,
    Cylinder,
    Grid,
  };
  
  export class CPrimitiveMeshManager
  {
  public:
    explicit CPrimitiveMeshManager(gfx::CAllocatedMeshManager& resourceManager);

    std::optional<gfx::CAllocatedMeshHandle> createBox(const SBoxCreatingData&);
    std::optional<gfx::CAllocatedMeshHandle> createSphere(const SSphereCreatingData&);
    std::optional<gfx::CAllocatedMeshHandle> createGeosphere(const SGeosphereCreatingData&);
    std::optional<gfx::CAllocatedMeshHandle> createCylinder(const SCylinderCreatingData&);
    std::optional<gfx::CAllocatedMeshHandle> createGrid(const SGridCreatingData&);

    std::optional<gfx::CAllocatedMeshHandle> builtInPrimitive(EPrimitiveType);
    std::optional<gfx::CAllocatedMeshHandle> primitive(EntityId);
  
  private:
    void createBuiltInPrimitives();
    std::optional<gfx::CAllocatedMeshHandle> emplaceHandle(std::optional<gfx::CAllocatedMeshHandle>);
    
    gfx::CAllocatedMeshManager& m_meshManager;

    FHashFlatMap<EntityId, gfx::CAllocatedMeshHandle> m_meshHandles;
    FHashFlatMap<EPrimitiveType, EntityId> m_builtInPrimitiveIds{};
  };
}