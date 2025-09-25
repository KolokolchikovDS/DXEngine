export module Engine.Foundation.FileSystem;
import Engine.Foundation.Blob;
import <filesystem>;
import <memory>;

export namespace fs
{
  [[nodiscard]] bool folderExists(const std::filesystem::path& name) noexcept;
  [[nodiscard]] bool fileExists(const std::filesystem::path& name) noexcept;
  [[nodiscard]] std::unique_ptr<CBlob> readFile(const std::filesystem::path& name);
  [[nodiscard]] bool writeFile(const std::filesystem::path& name, const void* data, size_t size);
}