module;
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <windows.h>
module Engine.Foundation.FileSystem;
import Engine.Foundation.Blob;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;



bool core::folderExists(const std::filesystem::path& name) noexcept
{
  std::error_code ec;
  if (!std::filesystem::is_directory(name, ec))
  {
    logError("Folder ", name.c_str(), " does not exist - ", ec.message());
    return false;
  }
  return true;
}

bool core::fileExists(const std::filesystem::path& name) noexcept
{
  std::error_code ec;
  if (!std::filesystem::is_regular_file(name, ec))
  {
    logError("File ", name.c_str(), " does not exist - ", ec.message());
    return false;
  }
  return true;
}

bool core::exists(const std::filesystem::path& name) noexcept
{
  std::error_code ec;
  if (!std::filesystem::exists(name, ec))
  {
    logError("Path ", name.c_str(), " does not exist - ", ec.message());
    return false;
  }
  return true;
}

std::unique_ptr<core::CBlob> core::readFile(const std::filesystem::path& name)
{
  std::error_code ec;
  auto fsize = std::filesystem::file_size(name, ec);
  if (ec)
  {
    logError("failed to get file size, file Path: ", name.c_str());
    return nullptr;
  }

  const size_t size = static_cast<size_t>(fsize);

  if (size == 0)
  {
    logError("size of file is zero, file Path:", name.c_str());
    return nullptr;
  }

  std::ifstream file(name, std::ios::binary);
  if (!file.is_open())
  {
    logError("cannot open file for reading, file Path:", name.c_str());
    return nullptr;
  }

  void* buf = std::malloc(size);
  if (buf == nullptr)
  {
    logError("failed to allocate memory");
    return nullptr;
  }

  file.read(static_cast<char*>(buf), static_cast<std::streamsize>(size));
  if (!file.good())
  {
    std::free(buf);
    logError("read error");
    return nullptr;
  }

  return makeUniquePtr<CBlob>(buf, size);
}

bool core::writeFile(const std::filesystem::path& name, const void* data, size_t size)
{
  std::ofstream file(name, std::ios::binary);

  if (!file.is_open())
  {
    logError("file does not exist or is locked, file Path:", name.c_str());
    return false;
  }

  if (size > 0)
    file.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));

  if (!file.good())
  {
    logError("write error, file Path:", name.c_str());
    return false;
  }

  return true;
}

std::filesystem::path core::getDirectoryWithExecutable()
{
  namespace fs = std::filesystem;

  std::wstring buffer(260, L'\0');
  for (;;)
  {
    const DWORD written = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (written == 0)
    {
      logError("GetModuleFileNameW was failed");
      return std::filesystem::path();
    }

    if (written < buffer.size())
    {
      buffer.resize(written);
      return fs::path(buffer).parent_path();
    }

    buffer.resize(buffer.size() * 2);
  }
}