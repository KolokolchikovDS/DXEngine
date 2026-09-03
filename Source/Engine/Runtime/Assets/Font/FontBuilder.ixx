export module Engine.Runtime.Assets.Font.Builder;

import Engine.Foundation.TextTypes;
import Engine.Foundation.CoreTypes;


namespace asset
{
  export core::FontRawData loadFontImpl(const FString& fontName);

  // Names (file stems) of all .ttf fonts in Resources/Fonts
  export FVector<FString> getFontFileNames();
}