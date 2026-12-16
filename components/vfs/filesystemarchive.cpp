#include "filesystemarchive.hpp"

#include <algorithm>
#include <filesystem>

#include "pathutil.hpp"

#include <components/debug/debuglog.hpp>
#include <components/files/constrainedfilestream.hpp>
#include <components/files/conversion.hpp>
#include <components/loadinglistener/loadinglistener.hpp>
#include <components/misc/strings/algorithm.hpp>

namespace VFS
{
    namespace
    {
        bool isIgnored(const std::filesystem::directory_entry& entry, const std::vector<std::string>& ignoredNames)
        {
            const std::string name = Files::pathToUnicodeString(entry.path().filename());
            return std::ranges::any_of(ignoredNames, [&](std::string_view ignoredName) {
                const bool directory = ignoredName.ends_with('/');
                if (directory)
                    ignoredName.remove_suffix(1);
                return Misc::StringUtils::ciEqual(name, ignoredName) && entry.is_directory() == directory;
            });
        }
    }

    FileSystemArchive::FileSystemArchive(
        const std::filesystem::path& path, const std::vector<std::string>& ignoredNames, Loading::Listener* listener)
        : mPath(path)
    {
        const auto str = mPath.u8string();
        std::size_t prefix = str.size();

        if (prefix > 0 && str[prefix - 1] != '\\' && str[prefix - 1] != '/')
            ++prefix;

        std::filesystem::recursive_directory_iterator iterator(
            mPath, std::filesystem::directory_options::follow_directory_symlink);

        for (auto it = std::filesystem::begin(iterator), end = std::filesystem::end(iterator); it != end;)
        {
            const std::filesystem::directory_entry& entry = *it;

            if (isIgnored(entry, ignoredNames))
            {
                Log(Debug::Verbose) << "Ignoring " << entry.path();
                it.disable_recursion_pending();
            }
            else if (!entry.is_directory())
            {
                const std::filesystem::path& filePath = entry.path();
                const std::string proper = Files::pathToUnicodeString(filePath);
                VFS::Path::Normalized searchable(std::string_view{ proper }.substr(prefix));
                FileSystemArchiveFile file(filePath);

                const auto inserted = mIndex.emplace(std::move(searchable), std::move(file));
                if (!inserted.second)
                    Log(Debug::Warning)
                        << "Found duplicate file for '" << proper
                        << "', please check your file system for two files with the same name in different cases.";

                if (listener != nullptr)
                    listener->increaseProgress();
            }

            // Exception thrown by the operator++ may not contain the context of the error like what exact path caused
            // the problem which makes it hard to understand what's going on when iteration happens over a directory
            // with thousands of files and subdirectories.
            const std::filesystem::path prevPath = entry.path();
            std::error_code ec;
            it.increment(ec);
            if (ec != std::error_code())
                throw std::runtime_error("Failed to recursively iterate over \"" + Files::pathToUnicodeString(mPath)
                    + "\" when incrementing to the next item from \"" + Files::pathToUnicodeString(prevPath)
                    + "\": " + ec.message());
        }
    }

    void FileSystemArchive::listResources(FileMap& out)
    {
        for (auto& [k, v] : mIndex)
            out[k] = &v;
    }

    bool FileSystemArchive::contains(Path::NormalizedView file) const
    {
        return mIndex.find(file) != mIndex.end();
    }

    std::string FileSystemArchive::getDescription() const
    {
        return "DIR: " + Files::pathToUnicodeString(mPath);
    }

    // ----------------------------------------------------------------------------------

    FileSystemArchiveFile::FileSystemArchiveFile(const std::filesystem::path& path)
        : mPath(path)
    {
    }

    Files::IStreamPtr FileSystemArchiveFile::open()
    {
        return Files::openConstrainedFileStream(mPath);
    }

    std::filesystem::file_time_type FileSystemArchiveFile::getLastModified() const
    {
        return std::filesystem::last_write_time(mPath);
    }

    std::string FileSystemArchiveFile::getStem() const
    {
        return Files::pathToUnicodeString(mPath.stem());
    }

}
