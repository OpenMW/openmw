#include <components/testing/util.hpp>
#include <components/vfs/filemap.hpp>
#include <components/vfs/filesystemarchive.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace VFS
{
    namespace
    {
        using namespace testing;

        void createFile(const std::filesystem::path& path)
        {
            std::filesystem::create_directories(path.parent_path());
            std::ofstream file(path);
        }

        std::vector<std::string> listResources(FileSystemArchive& archive)
        {
            FileMap files;
            archive.listResources(files);
            std::vector<std::string> result;
            for (const auto& [path, file] : files)
                result.push_back(path.value());
            return result;
        }

        struct VFSFileSystemArchiveTest : Test
        {
            const std::filesystem::path mDir = TestingOpenMW::currentTestDirPath();

            VFSFileSystemArchiveTest()
            {
                createFile(mDir / ".DS_Store");
                createFile(mDir / ".git" / "HEAD");
                createFile(mDir / "music" / ".git");
                createFile(mDir / "music" / "track.mp3");
            }
        };

        TEST_F(VFSFileSystemArchiveTest, shouldListAllFilesWhenNothingIsIgnored)
        {
            FileSystemArchive archive(mDir, {});
            EXPECT_THAT(listResources(archive), ElementsAre(".ds_store", ".git/head", "music/.git", "music/track.mp3"));
        }

        TEST_F(VFSFileSystemArchiveTest, shouldSkipOnlyFilesForIgnoredNameWithoutTrailingSlash)
        {
            FileSystemArchive archive(mDir, { ".git" });
            EXPECT_THAT(listResources(archive), ElementsAre(".ds_store", ".git/head", "music/track.mp3"));
        }

        TEST_F(VFSFileSystemArchiveTest, shouldSkipOnlyDirectoriesForIgnoredNameWithTrailingSlash)
        {
            FileSystemArchive archive(mDir, { ".git/" });
            EXPECT_THAT(listResources(archive), ElementsAre(".ds_store", "music/.git", "music/track.mp3"));
        }

        TEST_F(VFSFileSystemArchiveTest, shouldMatchIgnoredNamesCaseInsensitively)
        {
            FileSystemArchive archive(mDir, { ".ds_store" });
            EXPECT_THAT(listResources(archive), ElementsAre(".git/head", "music/.git", "music/track.mp3"));
        }
    }
}
