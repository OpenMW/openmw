#include "navmesh.hpp"
#include "worldspacedata.hpp"

#include <components/debug/debugging.hpp>
#include <components/debug/debuglog.hpp>
#include <components/detournavigator/agentbounds.hpp>
#include <components/detournavigator/collisionshapetype.hpp>
#include <components/detournavigator/navmeshdb.hpp>
#include <components/detournavigator/recastglobalallocator.hpp>
#include <components/detournavigator/settings.hpp>
#include <components/esm3/readerscache.hpp>
#include <components/esm3/variant.hpp>
#include <components/esmloader/esmdata.hpp>
#include <components/esmloader/load.hpp>
#include <components/fallback/fallback.hpp>
#include <components/fallback/validate.hpp>
#include <components/files/collections.hpp>
#include <components/files/configurationmanager.hpp>
#include <components/files/conversion.hpp>
#include <components/files/multidircollection.hpp>
#include <components/misc/convert.hpp>
#include <components/platform/platform.hpp>
#include <components/resource/bgsmfilemanager.hpp>
#include <components/resource/bulletshapemanager.hpp>
#include <components/resource/imagemanager.hpp>
#include <components/resource/niffilemanager.hpp>
#include <components/resource/scenemanager.hpp>
#include <components/resource/sptfilemanager.hpp>
#include <components/sceneutil/workqueue.hpp>
#include <components/settings/values.hpp>
#include <components/sqlite3/error.hpp>
#include <components/toutf8/toutf8.hpp>
#include <components/version/version.hpp>
#include <components/vfs/manager.hpp>
#include <components/vfs/registerarchives.hpp>

#include <osg/Vec3f>

#include <boost/program_options.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <map>
#include <regex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifdef WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace NavMeshTool
{
    namespace
    {
        namespace bpo = boost::program_options;

        using StringsVector = std::vector<std::string>;

        constexpr std::string_view applicationName = "NavMeshTool";

        bpo::options_description makeOptionsDescription()
        {
            bpo::options_description result;
            auto addOption = result.add_options();
            addOption("help", "print help message");

            addOption("version", "print version information and quit");

            addOption("data",
                bpo::value<Files::MaybeQuotedPathContainer>()
                    ->default_value(Files::MaybeQuotedPathContainer(), "data")
                    ->multitoken()
                    ->composing(),
                "set data directories (later directories have higher priority)");

            addOption("data-local",
                bpo::value<Files::MaybeQuotedPathContainer::value_type>()->default_value(
                    Files::MaybeQuotedPathContainer::value_type(), ""),
                "set local data directory (highest priority)");

            addOption("fallback-archive",
                bpo::value<StringsVector>()
                    ->default_value(StringsVector(), "fallback-archive")
                    ->multitoken()
                    ->composing(),
                "set fallback BSA archives (later archives have higher priority)");

            addOption("content",
                bpo::value<StringsVector>()->default_value(StringsVector(), "")->multitoken()->composing(),
                "content file(s): esm/esp, or omwgame/omwaddon/omwscripts");

            addOption("encoding", bpo::value<std::string>()->default_value("win1252"),
                "Character encoding used in OpenMW game messages:\n"
                "\n\twin1250 - Central and Eastern European such as Polish, Czech, Slovak, Hungarian, Slovene, "
                "Bosnian, Croatian, Serbian (Latin script), Romanian and Albanian languages\n"
                "\n\twin1251 - Cyrillic alphabet such as Russian, Bulgarian, Serbian Cyrillic and other languages\n"
                "\n\twin1252 - Western European (Latin) alphabet, used by default");

            addOption("fallback",
                bpo::value<Fallback::FallbackMap>()
                    ->default_value(Fallback::FallbackMap(), "")
                    ->multitoken()
                    ->composing(),
                "fallback values");

            addOption("threads",
                bpo::value<std::size_t>()->default_value(
                    std::max<std::size_t>(std::thread::hardware_concurrency() - 1, 1)),
                "number of threads for parallel processing");

            addOption("process-interior-cells", bpo::value<bool>()->implicit_value(true)->default_value(false),
                "build navmesh for interior cells");

            addOption("remove-unused-tiles", bpo::value<bool>()->implicit_value(true)->default_value(false),
                "remove tiles from cache that will not be used with current content profile");

            addOption("write-binary-log", bpo::value<bool>()->implicit_value(true)->default_value(false),
                "write progress in binary messages to be consumed by the launcher");

            addOption("collect-stats", bpo::value<bool>()->implicit_value(true)->default_value(false),
                "collect statistics for generated navmesh tiles including existing ones stored in database");

            addOption("worldspace-filter", bpo::value<std::string>()->default_value(".*"),
                "Regular expression to filter in specified worldspaces in modified ECMAScript grammar (see "
                "https://en.cppreference.com/w/cpp/regex/ecmascript.html)");

            Files::ConfigurationManager::addCommonOptions(result);

            return result;
        }

        DetourNavigator::NavMeshDb openNavMeshDb(const std::string& path, std::uint64_t maxFileSize)
        {
            try
            {
                return DetourNavigator::NavMeshDb(path, maxFileSize);
            }
            catch (const Sqlite3::Error& e)
            {
                if (const std::string advice = DetourNavigator::getNavMeshDbErrorAdvice(e, path); !advice.empty())
                    Log(Debug::Error) << advice;
                throw;
            }
        }

        int runNavMeshTool(int argc, char* argv[])
        {
            Platform::init();

            bpo::options_description desc = makeOptionsDescription();

            bpo::parsed_options options = bpo::command_line_parser(argc, argv).options(desc).allow_unregistered().run();
            bpo::variables_map variables;

            bpo::store(options, variables);
            bpo::notify(variables);

            if (variables.find("help") != variables.end())
            {
                Debug::getRawStdout() << desc << std::endl;
                return 0;
            }

            Files::ConfigurationManager config;
            config.processPaths(variables, std::filesystem::current_path());
            config.readConfiguration(variables, desc);

            Debug::setupLogging(config.getLogPath(), applicationName);

            const std::string encoding(variables["encoding"].as<std::string>());
            Log(Debug::Info) << ToUTF8::encodingUsingMessage(encoding);
            ToUTF8::Utf8Encoder encoder(ToUTF8::calculateEncoding(encoding));

            Files::PathContainer dataDirs(asPathContainer(variables["data"].as<Files::MaybeQuotedPathContainer>()));

            auto local = variables["data-local"].as<Files::MaybeQuotedPathContainer::value_type>();
            if (!local.empty())
                dataDirs.push_back(std::move(local));

            config.filterOutNonExistingPaths(dataDirs);

            const auto& resDir = variables["resources"].as<Files::MaybeQuotedPath>();
            Log(Debug::Info) << Version::getOpenmwVersionDescription();
            dataDirs.insert(dataDirs.begin(), resDir / "vfs");
            const Files::Collections fileCollections(dataDirs);
            const auto& archives = variables["fallback-archive"].as<StringsVector>();
            StringsVector contentFiles{ "builtin.omwscripts" };
            const auto& configContentFiles = variables["content"].as<StringsVector>();
            contentFiles.insert(contentFiles.end(), configContentFiles.begin(), configContentFiles.end());
            const std::size_t threadsNumber = variables["threads"].as<std::size_t>();

            if (threadsNumber < 1)
            {
                std::cerr << "Invalid threads number: " << threadsNumber << ", expected >= 1";
                return -1;
            }

            const bool processInteriorCells = variables["process-interior-cells"].as<bool>();
            const bool removeUnusedTiles = variables["remove-unused-tiles"].as<bool>();
            const bool writeBinaryLog = variables["write-binary-log"].as<bool>();
            const bool collectStats = variables["collect-stats"].as<bool>();

            const std::regex worldspaceFilter(variables["worldspace-filter"].as<std::string>());

#ifdef WIN32
            if (writeBinaryLog)
                _setmode(_fileno(stderr), _O_BINARY);
#endif

            Fallback::Map::init(variables["fallback"].as<Fallback::FallbackMap>().mMap);

            VFS::Manager vfs;

            Settings::Manager::load(config);

            VFS::registerArchives(&vfs, fileCollections, archives, true, Settings::general().mIgnoredDataNames,
                &encoder.getStatelessEncoder());

            const DetourNavigator::AgentBounds agentBounds{
                Settings::game().mActorCollisionShapeType,
                Misc::Convert::toOsg(Settings::game().mDefaultActorPathfindHalfExtents.get()),
            };
            const std::uint64_t maxDbFileSize = Settings::navigator().mMaxNavmeshdbFileSize;
            const auto dbPath = Files::pathToUnicodeString(config.getUserDataPath() / "navmesh.db");

            Log(Debug::Info) << "Using navmeshdb at " << dbPath;

            DetourNavigator::NavMeshDb db = openNavMeshDb(dbPath, maxDbFileSize);

            ESM::ReadersCache readers;
            EsmLoader::Query query;
            query.mLoadActivators = true;
            query.mLoadCells = true;
            query.mLoadContainers = true;
            query.mLoadDoors = true;
            query.mLoadGameSettings = true;
            query.mLoadLands = true;
            query.mLoadStatics = true;
            const EsmLoader::EsmData esmData
                = EsmLoader::loadEsmData(query, contentFiles, fileCollections, readers, &encoder);

            constexpr double expiryDelay = 0;

            Resource::ImageManager imageManager(&vfs, expiryDelay);
            Resource::NifFileManager nifFileManager(&vfs, &encoder.getStatelessEncoder());
            Resource::BgsmFileManager bgsmFileManager(&vfs, expiryDelay);
            Resource::SptFileManager sptFileManager(&vfs, expiryDelay);
            Resource::SceneManager sceneManager(
                &vfs, &imageManager, &nifFileManager, &bgsmFileManager, &sptFileManager, expiryDelay);
            Resource::BulletShapeManager bulletShapeManager(&vfs, &sceneManager, &nifFileManager, expiryDelay);
            DetourNavigator::RecastGlobalAllocator::init();
            DetourNavigator::Settings navigatorSettings
                = DetourNavigator::makeSettingsFromSettingsManager(Debug::getRecastMaxLogLevel());
            navigatorSettings.mRecast.mSwimHeightScale
                = EsmLoader::getGameSetting(esmData.mGameSettings, "fSwimHeightScale").getFloat();

            const std::unordered_map<ESM::RefId, std::vector<std::size_t>> worldspaceCells
                = collectWorldspaceCells(esmData, processInteriorCells, worldspaceFilter);

            Status status = Status::Ok;
            std::size_t provided = 0;
            std::size_t inserted = 0;
            std::size_t updated = 0;
            std::size_t deleted = 0;
            std::size_t count = 0;
            GenerateTilesStats stats;

            {
                SceneUtil::WorkQueue workQueue(threadsNumber);

                Log(Debug::Info) << "Using " << threadsNumber << " parallel workers...";

                const GenerateAllNavMeshTilesOptions generateAllNavMeshTilesOptions{
                    .mRemoveUnusedTiles = removeUnusedTiles,
                    .mWriteBinaryLog = writeBinaryLog,
                    .mCollectStats = collectStats,
                };

                NavMeshTilesGenerator generator(
                    agentBounds, navigatorSettings, generateAllNavMeshTilesOptions, db, workQueue);

                for (const auto& [worldspace, cells] : worldspaceCells)
                {
                    WorldspaceData worldspaceData = gatherWorldspaceData(navigatorSettings, readers, vfs,
                        bulletShapeManager, esmData, writeBinaryLog, worldspace, cells);

                    const Status worldspaceStatus = generator.addWorldspace(std::move(worldspaceData));

                    ++count;

                    Log(Debug::Info) << "Processed worldspace (" << count << "/" << worldspaceCells.size() << ") "
                                     << worldspace;

                    if (worldspaceStatus != Status::Ok)
                        break;
                }

                const GenerateTilesResult result = generator.finish();

                status = result.mStatus;
                provided = result.mProvided;
                inserted = result.mInserted;
                updated = result.mUpdated;
                deleted = result.mDeleted;
                stats = result.mStats;
            }

            Log(Debug::Info) << "Generated navmesh for " << provided << " tiles: " << inserted << " inserted, "
                             << updated << " updated, " << deleted << " deleted";

            if (collectStats)
            {
                Log(Debug::Info) << "Stats:";
                Log(Debug::Info) << "max polygons per tile = " << stats.mMaxPolyCountPerTile;
            }

            if (status == Status::Ok && inserted + updated + deleted > 0)
            {
                Log(Debug::Info) << "Vacuuming the database...";
                db.vacuum();
            }

            switch (status)
            {
                case Status::Ok:
                    Log(Debug::Info) << "Done";
                    break;
                case Status::Cancelled:
                    Log(Debug::Warning) << "Cancelled";
                    break;
                case Status::NotEnoughSpace:
                    Log(Debug::Warning)
                        << "Navmesh generation is cancelled due to running out of disk space or limits "
                        << "for navmesh db. Check disk space at the db location \"" << dbPath
                        << "\". If there is enough space, adjust \"max navmeshdb file size\" setting (see "
                        << "https://openmw.readthedocs.io/en/latest/reference/modding/settings/"
                           "navigator.html?highlight=navmesh#max-navmeshdb-file-size).";
                    break;
            }

            return 0;
        }
    }
}

#ifdef ANDROID
extern "C" int SDL_main(int argc, char* argv[])
#else
int main(int argc, char* argv[])
#endif
{
    return Debug::wrapApplication(NavMeshTool::runNavMeshTool, argc, argv, NavMeshTool::applicationName);
}
