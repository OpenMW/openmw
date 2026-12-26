#ifndef MISC_RESOURCEHELPERS_H
#define MISC_RESOURCEHELPERS_H

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <components/vfs/pathutil.hpp>

namespace VFS
{
    class Manager;
}

namespace ESM
{
    class RefId;
    enum class GameFormat;
}

namespace Misc
{
    // Workarounds for messy resource handling in vanilla games
    // The below functions are provided on a opt-in basis, instead of built into the VFS,
    // so we have the opportunity to use proper resource handling for content created in OpenMW-CS.
    namespace ResourceHelpers
    {
        bool changeExtensionToDds(std::string& path);

        // Corrects the resource path by checking top-level directories and alternate extensions. A record's
        // resource path can point at a subfolder or a different extension than what actually exists in VFS.
        VFS::Path::Normalized correctResourcePath(std::span<const VFS::Path::NormalizedView> topLevelDirectories,
            VFS::Path::NormalizedView resPath, const VFS::Manager& vfs,
            std::span<const VFS::Path::ExtensionView> exts = {});

        VFS::Path::Normalized correctTexturePath(VFS::Path::NormalizedView resPath, const VFS::Manager& vfs);
        VFS::Path::Normalized correctIconPath(VFS::Path::NormalizedView resPath, const VFS::Manager& vfs);
        VFS::Path::Normalized correctBigIconPath(VFS::Path::NormalizedView resPath, const VFS::Manager& vfs);
        VFS::Path::Normalized correctBookartPath(VFS::Path::NormalizedView resPath, const VFS::Manager& vfs);
        VFS::Path::Normalized correctBookartPath(
            VFS::Path::NormalizedView resPath, int width, int height, const VFS::Manager& vfs);
        /// Use "xfoo.nif" instead of "foo.nif" if "xfoo.kf" is available
        /// Note that if "xfoo.nif" is actually unavailable, we can't fall back to "foo.nif". :(
        VFS::Path::Normalized correctActorModelPath(VFS::Path::NormalizedView resPath, const VFS::Manager* vfs);
        VFS::Path::Normalized correctMaterialPath(VFS::Path::NormalizedView resPath, const VFS::Manager& vfs);

        // Prepends "meshes/", or "trees/" for SpeedTree models.
        VFS::Path::Normalized correctMeshPath(VFS::Path::NormalizedView resPath);

        // Prepends "sound/".
        VFS::Path::Normalized correctSoundPath(VFS::Path::NormalizedView resPath);

        // Prepends "music/".
        VFS::Path::Normalized correctMusicPath(VFS::Path::NormalizedView resPath);

        // Removes "meshes\\".
        std::string_view meshPathForESM3(std::string_view resPath);
        // Removes "sound\\".
        std::string_view soundPathForESM3(std::string_view resPath);

        VFS::Path::Normalized correctSoundPath(VFS::Path::NormalizedView resPath, const VFS::Manager& vfs);

        /// marker objects that have a hardcoded function in the game logic, should be hidden from the player
        bool isHiddenMarker(const ESM::RefId& id);

        VFS::Path::Normalized getLODMeshName(ESM::GameFormat gameFormat, VFS::Path::NormalizedView resPath,
            const VFS::Manager& vfs, unsigned char lod = 0);

        std::optional<VFS::Path::Normalized> getAutoNormalMapName(
            VFS::Path::NormalizedView resPath, const VFS::Manager& vfs, std::string_view pattern);

        std::optional<VFS::Path::Normalized> getAutoNormalMapNameForTES4(
            VFS::Path::NormalizedView resPath, const VFS::Manager& vfs);
    }
}

#endif
