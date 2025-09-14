module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RHI.DX12.DeviceManager:MessageCallback;
import Engine.Foundation.Logger;

namespace dx12
{
  export class CD3D12MessageCallBack : public nvrhi::IMessageCallback
  {
    void message(nvrhi::MessageSeverity severity, const char* messageText) final
    {
      switch (severity)
      {
      case nvrhi::MessageSeverity::Info:
        logInfo(messageText);
        break;
      case nvrhi::MessageSeverity::Warning:
        logWarning(messageText);
        break;
      case nvrhi::MessageSeverity::Error:
        logError(messageText);
        break;
      case nvrhi::MessageSeverity::Fatal:
        logFatal(messageText);
        break;
      }
    }
  };
}