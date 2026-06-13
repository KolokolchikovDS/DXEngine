// module;
// #include <nvrhi/nvrhi.h>
// #include <Core/CheckMacros.h>
// export module Engine.Graphics.BindlessTextureArray;
//
// import Engine.Graphics.Texture;
// import Engine.Foundation.CoreTypes;
//
//
// export namespace gfx
// {
//   struct TextureAsset
//   {
//     uint32 width  = 0;
//     uint32 height = 0;
//     nvrhi::Format format = nvrhi::Format::SRGBA8_UNORM;
//     const void* pixels   = nullptr; 
//   };
//   
//   constexpr uint32 c_invalidTextureIndex = 0xFFFFFFFFu;
//
//   class CBindlessTextureArray
//   {
//   public:
//     CBindlessTextureArray() = default;
//
//     explicit CBindlessTextureArray(nvrhi::IDevice* device, uint32 capacity, const FString& debugName)
//       : m_device{device}
//     {
//       auto desc = nvrhi::BindlessLayoutDesc{}
//                   .setVisibility(nvrhi::ShaderType::All)
//                   .addRegisterSpace(nvrhi::BindingLayoutItem::Texture_SRV(0));
//       m_bindlessLayout = m_device->createBindlessLayout(desc);
//       CHECK_MSG(m_bindlessLayout, "Failed to create bindless layout")
//
//       m_descriptorTable = m_device->createDescriptorTable(m_bindlessLayout);
//       m_device->resizeDescriptorTable(m_descriptorTable, capacity, false);
//       CHECK_MSG(m_descriptorTable, "Failed to create descriptor table")
//
//       m_textures.reserve(capacity);
//     }
//     
//     uint32 allocate(nvrhi::CommandListHandle cmdList, const TextureAsset& asset)
//     {
//       CHECK_MSG(asset.pixels, "Texture asset has no pixel data")
//
//       TextureParams params = sampled2D(asset.width, asset.height, asset.format, 1);
//
//       const auto index = static_cast<uint32>(m_textures.size());
//       const auto name  = FString("AssetTexture [" + std::to_string(index) + "]");
//
//       CTexture texture{m_device, params, name, 1};
//       texture.uploadData(cmdList, asset.pixels);
//       
//       auto item = nvrhi::BindingSetItem::Texture_SRV(index, texture.handle());
//       m_device->writeDescriptorTable(m_descriptorTable, item);
//
//       m_textures.push_back(std::move(texture));
//       return index;
//     }
//
//     uint32 count() const noexcept { return static_cast<uint32>(m_textures.size()); }
//     nvrhi::DescriptorTableHandle descriptorTable() const noexcept { return m_descriptorTable; }
//     nvrhi::BindingLayoutHandle layout() const noexcept { return m_bindlessLayout; }
//     nvrhi::TextureHandle texture(uint32 index) const { return m_textures.at(index).handle(); }
//
//   private:
//     nvrhi::IDevice* m_device = nullptr;
//     nvrhi::BindingLayoutHandle m_bindlessLayout;
//     nvrhi::DescriptorTableHandle m_descriptorTable;
//     FVector<CTexture> m_textures;
//   };
// }