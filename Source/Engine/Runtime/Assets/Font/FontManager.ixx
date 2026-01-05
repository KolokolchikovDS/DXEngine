module;
#include <oneapi/tbb/scalable_allocator.h>
export module Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Assets.Font.Builder;

import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.TextTypes;
import Engine.Foundation.CoreTypes;


namespace asset
{
  export const FString c_testFontName = "Roboto-Light";

  export class CFontManager
  {
  public:
    explicit CFontManager(gfx::CGpuBuffersManager& buffManager)
      : m_bufferManager{buffManager}
    {
      m_fontData.emplace(c_testFontName, loadFont(c_testFontName));
    }

  private:
    gfx::CGpuBuffersManager& m_bufferManager;
    FHashFlatMap<FString, core::SFontData> m_fontData;
  };
}