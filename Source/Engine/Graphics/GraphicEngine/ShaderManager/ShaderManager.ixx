module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.ShaderManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Blob;
import <filesystem>;

namespace gfx
{
  class CShaderManager
  {
  public:
    CShaderManager();

    

  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<FString, FUniquePtr<efs::CBlob>> m_bytecodeCache;
    std::filesystem::path m_basePath;
  };
}