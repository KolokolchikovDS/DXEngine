#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <string_view>
#include <array>

import Engine.Foundation.FileSystem;

namespace fileSystemTest
{
  struct FFileSystemTest : ::testing::Test
  {
    std::filesystem::path tmp;

    void SetUp() override
    {
      auto base = std::filesystem::temp_directory_path();
      tmp       = base / std::filesystem::path("efs-%%%%-%%%%-%%%%-%%%%");
      std::filesystem::create_directories(tmp);
    }

    void TearDown() override
    {
      std::error_code ec;
      std::filesystem::remove_all(tmp, ec);
    }

    std::filesystem::path p(std::string_view rel) const
    {
      return tmp / std::filesystem::path(std::string(rel));
    }
  };


  TEST_F(FFileSystemTest, FolderExists_Basic)
  {
    auto dir = p("subdir");
    std::filesystem::create_directories(dir);

    EXPECT_TRUE(efs::folderExists(dir));
    EXPECT_FALSE(efs::fileExists(dir));
  }

  TEST_F(FFileSystemTest, FileExists_Basic)
  {
    auto f = p("file.bin");
    {
      std::ofstream out(f, std::ios::binary | std::ios::trunc);
      ASSERT_TRUE(out.is_open());
      out << "abc";
    }

    EXPECT_TRUE(efs::fileExists(f));
    EXPECT_FALSE(efs::folderExists(f));
  }

  TEST_F(FFileSystemTest, Exists_NonExistingPath)
  {
    auto f = p("nope.bin");
    EXPECT_FALSE(efs::fileExists(f));
    EXPECT_FALSE(efs::folderExists(f));
  }

  // ---- writeFile ----

  TEST_F(FFileSystemTest, WriteFile_Roundtrip_CreateNew)
  {
    auto f = p("roundtrip.bin");

    const std::vector<unsigned char> data = {0x00, 0x11, 0x22, 0x00, 0xFF};

    EXPECT_TRUE(efs::writeFile(f, data.data(), data.size()));
    EXPECT_TRUE(efs::fileExists(f));

    std::ifstream in(f, std::ios::binary);
    ASSERT_TRUE(in.is_open());
    std::vector<unsigned char> got(data.size());
    in.read(reinterpret_cast<char*>(got.data()), static_cast<std::streamsize>(got.size()));
    EXPECT_TRUE(in.good());
    EXPECT_EQ(got, data);
  }

  TEST_F(FFileSystemTest, WriteFile_OverwriteExisting)
  {
    auto f = p("overwrite.bin");

    const std::string s1 = "Hello, world!";
    ASSERT_TRUE(efs::writeFile(f, s1.data(), s1.size()));

    const std::string s2 = "Bye";
    EXPECT_TRUE(efs::writeFile(f, s2.data(), s2.size()));

    std::ifstream in(f, std::ios::binary);
    ASSERT_TRUE(in.is_open());
    std::string got((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    EXPECT_EQ(got, s2);
  }

#ifndef NDEBUG
  TEST_F(FFileSystemTest, WriteFile_NonExistingParent_AssertsInDebug)
  {
    auto f                         = p("no_such_dir/child.bin");
    const std::array<char, 3> data = {'x', 'y', 'z'};

    EXPECT_DEATH(
        {
        (void)efs::writeFile(f, data.data(), data.size());
        },
        ".*"
        );
  }
#else
  TEST_F(FFileSystemTest, WriteFile_NonExistingParent_ReturnsFalse)
  {
    auto f                         = p("no_such_dir/child.bin");
    const std::array<char, 3> data = {'x', 'y', 'z'};

    EXPECT_FALSE(efs::writeFile(f, data.data(), data.size()));
  }
#endif

  // ---- readFile ----

#ifndef NDEBUG
  TEST_F(FFileSystemTest, ReadFile_NonExisting_AssertsInDebug)
  {
    auto f = p("missing.bin");
    EXPECT_DEATH(
        {
        auto blob = efs::readFile(f);
        (void)blob;
        },
        ".*"
        );
  }
#else
  TEST_F(FFileSystemTest, ReadFile_NonExisting_ReturnsNull)
  {
    auto f    = p("missing.bin");
    auto blob = efs::readFile(f);
    EXPECT_EQ(blob, nullptr);
  }
#endif
  

  TEST_F(FFileSystemTest, ReadFile_EmptyFile_ReturnsNullByDesign)
  {
    auto f = p("empty.bin");
    {
      std::ofstream out(f, std::ios::binary | std::ios::trunc);
      ASSERT_TRUE(out.is_open());
    }
    auto blob = efs::readFile(f);
    EXPECT_EQ(blob, nullptr);
  }
}