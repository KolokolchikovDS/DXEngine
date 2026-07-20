module;
#include <filesystem>
#include <memory>
export module Engine.Foundation.FileSystem;
import Engine.Foundation.Blob;


export namespace core
{
  bool folderExists(const std::filesystem::path& name) noexcept;
  bool fileExists(const std::filesystem::path& name) noexcept;
  bool exists(const std::filesystem::path& name) noexcept;
  
  std::unique_ptr<CBlob> readFile(const std::filesystem::path& name);
  bool writeFile(const std::filesystem::path& name, const void* data, size_t size);
  
  std::filesystem::path getDirectoryWithExecutable();
}