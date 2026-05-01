module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Utils;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import <string>;

import Engine.Foundation.Logger;


export namespace gfx
{
  bool checkShaderHandle(nvrhi::ShaderHandle handle, const FString& shaderName)
  {
    if (handle)
    {
      logInfo("Created shader with name: ", shaderName);
      return true;
    }
    logError("Failed to create shader with name: ", shaderName);
    return false;
  }
}