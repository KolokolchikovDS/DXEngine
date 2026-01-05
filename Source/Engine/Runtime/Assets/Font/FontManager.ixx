export module Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Assets.Font.Builder;
import Engine.Foundation.CoreTypes;


namespace asset
{
  export class CFontManager
  {
  public:
    CFontManager()
    {
      auto fontData = loadFont("Roboto-Light.ttf");
    }

  private:
    
    
  };
}