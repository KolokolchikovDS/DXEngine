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
    explicit CFontManager(gfx::STextBuffers& textBuffers)
      : m_textBuffers{textBuffers}
    {
      m_fontData.emplace(c_testFontName, loadFont(c_testFontName));
    }

  private:
    gfx::STextBuffers& m_textBuffers;
    FHashFlatMap<FString, core::SFontRawData> m_fontData;
  };
}