#include "registerarchives.hpp"

#include <filesystem>
#include <set>
#include <stdexcept>
#include <string_view>

#include <components/debug/debuglog.hpp>
#include <components/loadinglistener/loadinglistener.hpp>

#include <components/vfs/bsaarchive.hpp>
#include <components/vfs/filesystemarchive.hpp>
#include <components/vfs/manager.hpp>

namespace VFS
{
    namespace
    {
        void logInvalidIgnoredNames(const std::vector<std::string>& ignoredNames)
        {
            for (std::string_view name : ignoredNames)
            {
                std::string_view base = name;
                if (base.ends_with('/'))
                    base.remove_suffix(1);

                if (base.empty() || base.find('/') != std::string_view::npos)
                    Log(Debug::Warning) << "Ignored data name \"" << name
                                        << "\" can't match anything: a single file or directory name is expected";
            }
        }
    }

    void registerArchives(VFS::Manager* vfs, const Files::Collections& collections,
        const std::vector<std::string>& archives, bool useLooseFiles, const std::vector<std::string>& ignoredNames,
        const ToUTF8::StatelessUtf8Encoder* encoder, Loading::Listener* listener)
    {
        const Files::PathContainer& dataDirs = collections.getPaths();

        for (std::vector<std::string>::const_iterator archive = archives.begin(); archive != archives.end(); ++archive)
        {
            if (collections.doesExist(*archive))
            {
                // Last BSA has the highest priority
                const auto archivePath = collections.getPath(*archive);
                Log(Debug::Info) << "Adding BSA archive " << archivePath;
                vfs->addArchive(makeBsaArchive(archivePath, encoder));
                if (listener != nullptr)
                    listener->increaseProgress();
            }
            else
            {
                throw std::runtime_error("Archive '" + *archive + "' not found");
            }
        }

        if (useLooseFiles)
        {
            logInvalidIgnoredNames(ignoredNames);

            std::set<std::filesystem::path> seen;
            for (const auto& dataDir : dataDirs)
            {
                if (seen.insert(dataDir).second)
                {
                    Log(Debug::Info) << "Adding data directory " << dataDir;
                    // Last data dir has the highest priority
                    vfs->addArchive(std::make_unique<FileSystemArchive>(dataDir, ignoredNames, listener));
                }
                else
                    Log(Debug::Info) << "Ignoring duplicate data directory " << dataDir;
            }
        }

        vfs->buildIndex();
    }

}
