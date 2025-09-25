module Engine.Foundation.FileSystem;
import Engine.Foundation.Blob;
import Engine.Foundation.Check;
import <filesystem>;
import <fstream>;

bool fs::folderExists(const std::filesystem::path& name) noexcept
{
  std::error_code ec;
  return std::filesystem::is_directory(name, ec);
}

bool fs::fileExists(const std::filesystem::path& name) noexcept
{
  std::error_code ec;
  return std::filesystem::is_regular_file(name, ec);
}

std::unique_ptr<fs::CBlob> fs::readFile(const std::filesystem::path& name)
{
  std::error_code ec;
  auto fsize = std::filesystem::file_size(name, ec);
  if (!check::ensure(!ec, "failed to get file size"))
    return nullptr;

  if (!check::ensure(
      fsize <= std::numeric_limits<size_t>::max(),
      "file is too large"))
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

bool fs::writeFile(const std::filesystem::path& name, const void* data, size_t size)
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