module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.MeshManager;
import Engine.Graphics.GraphicsEngine.Mesh;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export class CMeshManager
  {
  public:
    explicit CMeshManager(nvrhi::IDevice*);

  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<FString, CMesh> m_meshes;
  };
}