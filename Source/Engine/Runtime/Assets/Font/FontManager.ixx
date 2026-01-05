module;
#include <oneapi/tbb/scalable_allocator.h>
export module Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Assets.Font.Builder;

import Engine.Foundation.TextTypes;
import Engine.Foundation.CoreTypes;


namespace asset
{
  export class CFontManager
  {
  public:
    CFontManager()
    {
      FString testFontName = "Roboto-Light";
      m_fontData.emplace(testFontName, loadFont(testFontName));
    }

  private:
    FHashFlatMap<FString, core::SFontData> m_fontData;
  };
}