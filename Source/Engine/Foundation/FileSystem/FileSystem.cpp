module;

module Engine.Foundation.FileSystem;
import Engine.Foundation.Blob;
import Engine.Foundation.Check;
import <filesystem>;
import <fstream>;
import <windows.h>;

bool efs::folderExists(const std::filesystem::path& name) noexcept
{
  std::error_code ec;
  return std::filesystem::is_directory(name, ec);
}

bool efs::fileExists(const std::filesystem::path& name) noexcept
{
  std::error_code ec;
  return std::filesystem::is_regular_file(name, ec);
}

std::unique_ptr<efs::CBlob> efs::readFile(const std::filesystem::path& name)
{
  std::error_code ec;
  auto fsize = std::filesystem::file_size(name, ec);
  if (!check::ensure(!ec, "failed to get file size"))
    return nullptr;

  const size_t size = static_cast<size_t>(fsize);

  if (check::ensure(size == 0, "size of file is zero"))
    return nullptr;

  std::ifstream file(name, std::ios::binary);
  if (!check::ensure(file.is_open(), "cannot open file for reading"))
    return nullptr;

  std::unique_ptr<char[]> buf{new(std::nothrow) char[size]};
  if (!check::ensure(buf != nullptr, "failed to allocate memory"))
    return nullptr;

  file.read(buf.get(), static_cast<std::streamsize>(size));
  if (!check::ensure(file.good(), "read error"))
    return nullptr;

  return std::make_unique<CBlob>(buf.release(), size);
}

bool efs::writeFile(const std::filesystem::path& name, const void* data, size_t size)
{
  std::ofstream file(name, std::ios::binary);

  if (!check::ensure(file.is_open(), "file does not exist or is locked"))
    return false;

  if (size > 0)
    file.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));

  if (!check::ensure(file.good(), "write error"))
    return false;

  return true;
}

std::filesystem::path efs::getDirectoryWithExecutable()
{
  namespace fs = std::filesystem;
  std::wstring buf(260, L'\0');

  DWORD len = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
  if (check::ensure(len == 0, "GetModuleFileNameW was failed"))
    return std::filesystem::path();

  fs::path result = buf;
  return result.parent_path();
}