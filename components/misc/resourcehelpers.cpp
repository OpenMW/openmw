#include "resourcehelpers.hpp"

#include <initializer_list>
#include <sstream>
#include <string_view>

#include <components/esm/gameformat.hpp>
#include <components/esm/refid.hpp>

#include <components/misc/pathhelpers.hpp>
#include <components/misc/strings/algorithm.hpp>
#include <components/misc/strings/lower.hpp>

#include <components/vfs/manager.hpp>
#include <components/vfs/pathutil.hpp>

namespace
{
    constexpr VFS::Path::NormalizedView textures("textures");
    constexpr VFS::Path::NormalizedView bookart("bookart");
    constexpr VFS::Path::NormalizedView icons("icons");
    constexpr VFS::Path::NormalizedView materials("materials");
    constexpr VFS::Path::ExtensionView dds("dds");
    constexpr VFS::Path::ExtensionView kf("kf");
    constexpr VFS::Path::ExtensionView nif("nif");
    constexpr VFS::Path::ExtensionView mp3("mp3");

    bool changeExtension(std::string& path, std::string_view ext)
    {
        std::string::size_type pos = path.rfind('.');
        if (pos != std::string::npos && path.compare(pos, path.length() - pos, ext) != 0)
        {
            path.replace(pos, path.length(), ext);
            return true;
        }
        return false;
    }

    std::size_t findDirectory(VFS::Path::NormalizedView path, VFS::Path::NormalizedView directory)
    {
        const std::string_view pathValue = path.value();
        const std::string_view directoryValue = directory.value();
        const std::size_t directorySize = directoryValue.size();

        for (std::size_t offset = 0, pathSize = pathValue.size(); offset < pathSize;)
        {
            const std::size_t position = pathValue.find(directoryValue, offset);

            if (position == std::string_view::npos)
                return std::string_view::npos;

            if (position + directorySize >= pathSize)
                return std::string_view::npos;

            if ((position == 0 || pathValue[position - 1] == VFS::Path::separator)
                && pathValue[position + directorySize] == VFS::Path::separator)
                return position;

            offset = position + directorySize;
        }

        return std::string_view::npos;
    }

    std::string_view stripBaseDirectory(std::string_view dir, std::string_view resPath)
    {
        if (resPath.length() < dir.size() + 1 || !Misc::StringUtils::ciStartsWith(resPath, dir)
            || VFS::Path::normalize(resPath[dir.size()]) != VFS::Path::separator)
        {
            throw std::runtime_error("Path should start with '" + std::string(dir) + "\\'");
        }
        return resPath.substr(dir.size() + 1);
    }
}

bool Misc::ResourceHelpers::changeExtensionToDds(std::string& path)
{
    return changeExtension(path, ".dds");
}

VFS::Path::Normalized Misc::ResourceHelpers::correctResourcePath(
    std::span<const VFS::Path::NormalizedView> topLevelDirectories, VFS::Path::NormalizedView resPath,
    const VFS::Manager& vfs, std::span<const VFS::Path::ExtensionView> exts)
{
    VFS::Path::Normalized correctedPath = topLevelDirectories.front() / resPath;
    VFS::Path::Normalized fallback = topLevelDirectories.front() / resPath.filename();

    // Correct the path relative to the top-level directories:
    // 1. Resource path is truncated to the first top-level directory the path contains.
    //   e.g. "data/sound/fx/wpn/foo.wav" becomes "sound/fx/wpn/foo.wav" when it cuts off "data/"
    // 2. If a top-level directory isn't found, prefix the first one in the list.
    //   e.g. "fx/wpn/foo.wav" becomes "sound/fx/wpn/foo.wav"
    // 3. Use the filename in the first top-level directory as a fallback.
    //   e.g. "data/sound/fx/wpn/foo.wav" becomes "sound/foo.wav"
    for (const VFS::Path::NormalizedView potentialTopLevelDirectory : topLevelDirectories)
    {
        if (const std::size_t topLevelPos = findDirectory(resPath, potentialTopLevelDirectory);
            topLevelPos != std::string::npos)
        {
            correctedPath = VFS::Path::Normalized(resPath.value().substr(topLevelPos));
            break;
        }
    }

    // Check for the resource under preferred extensions at the corrected and fallback paths:
    //   e.g. "sound/fx/wpn/foo.mp3" is found before "sound/fx/wpn/foo.wav"
    //        "textures/act/foo.dds" is found before "textures/act/foo.tga"
    // The original extension is checked after the preferred extensions at each path.
    for (const VFS::Path::Normalized* path : { &correctedPath, &fallback })
    {
        VFS::Path::Normalized candidate = *path;
        for (const VFS::Path::ExtensionView ext : exts)
        {
            if (!ext.empty() && candidate.changeExtension(ext) && vfs.exists(candidate))
                return candidate;
        }
        if (vfs.exists(*path))
            return *path;
    }

    if (!exts.empty() && !exts.front().empty())
        correctedPath.changeExtension(exts.front());
    return correctedPath;
}

// Note: Bethesda at some point converted all their BSA textures from tga to dds for increased load speed,
// but all texture file name references were kept as .tga. So we pass ext=".dds" to all helpers
// looking for textures.

VFS::Path::Normalized Misc::ResourceHelpers::correctTexturePath(
    VFS::Path::NormalizedView resPath, const VFS::Manager& vfs)
{
    return correctResourcePath({ { textures, bookart } }, resPath, vfs, { { dds } });
}

VFS::Path::Normalized Misc::ResourceHelpers::correctIconPath(VFS::Path::NormalizedView resPath, const VFS::Manager& vfs)
{
    return correctResourcePath({ { icons } }, resPath, vfs, { { dds } });
}

VFS::Path::Normalized Misc::ResourceHelpers::correctBigIconPath(
    VFS::Path::NormalizedView resPath, const VFS::Manager& vfs)
{
    std::string name("b_");
    name += resPath.filename().value();
    return correctIconPath(VFS::Path::join(resPath.parent(), name), vfs);
}

VFS::Path::Normalized Misc::ResourceHelpers::correctBookartPath(
    VFS::Path::NormalizedView resPath, const VFS::Manager& vfs)
{
    return correctResourcePath({ { bookart, textures } }, resPath, vfs, { { dds } });
}

VFS::Path::Normalized Misc::ResourceHelpers::correctBookartPath(
    VFS::Path::NormalizedView resPath, int width, int height, const VFS::Manager& vfs)
{
    VFS::Path::Normalized image = correctBookartPath(resPath, vfs);

    // Apparently a bug with some morrowind versions, they reference the image without the size suffix.
    // So if the image isn't found, try appending the size.
    if (!vfs.exists(image))
    {
        std::stringstream str;
        str << image.view().substr(0, image.view().rfind('.')) << "_" << width << "_" << height
            << image.view().substr(image.view().rfind('.'));
        image = Misc::ResourceHelpers::correctBookartPath(VFS::Path::Normalized(std::move(str).str()), vfs);
    }

    return image;
}

VFS::Path::Normalized Misc::ResourceHelpers::correctActorModelPath(
    VFS::Path::NormalizedView resPath, const VFS::Manager* vfs)
{
    std::string mdlname(resPath.value());
    std::string::size_type p = mdlname.find_last_of('/');
    if (p != std::string::npos)
        mdlname.insert(mdlname.begin() + static_cast<std::string::difference_type>(p) + 1, 'x');
    else
        mdlname.insert(mdlname.begin(), 'x');

    VFS::Path::Normalized kfname(mdlname);
    if (kfname.extension() == nif)
        kfname.changeExtension(kf);

    if (!vfs->exists(kfname))
        return VFS::Path::Normalized(resPath);

    return VFS::Path::Normalized(std::move(mdlname));
}

VFS::Path::Normalized Misc::ResourceHelpers::correctMaterialPath(
    VFS::Path::NormalizedView resPath, const VFS::Manager& vfs)
{
    return correctResourcePath({ { materials } }, resPath, vfs);
}

VFS::Path::Normalized Misc::ResourceHelpers::correctMeshPath(VFS::Path::NormalizedView resPath)
{
    static constexpr VFS::Path::NormalizedView meshes("meshes");
    // Oblivion, Fallout 3 and New Vegas keep SpeedTree models in a trees directory next to meshes
    static constexpr VFS::Path::NormalizedView trees("trees");
    static constexpr VFS::Path::ExtensionView spt("spt");
    return (resPath.extension() == spt ? trees : meshes) / resPath;
}

VFS::Path::Normalized Misc::ResourceHelpers::correctSoundPath(VFS::Path::NormalizedView resPath)
{
    static constexpr VFS::Path::NormalizedView prefix("sound");
    return prefix / resPath;
}

VFS::Path::Normalized Misc::ResourceHelpers::correctMusicPath(VFS::Path::NormalizedView resPath)
{
    static constexpr VFS::Path::NormalizedView prefix("music");
    return prefix / resPath;
}

std::string_view Misc::ResourceHelpers::meshPathForESM3(std::string_view resPath)
{
    return stripBaseDirectory("meshes", resPath);
}

std::string_view Misc::ResourceHelpers::soundPathForESM3(std::string_view resPath)
{
    return stripBaseDirectory("sound", resPath);
}

VFS::Path::Normalized Misc::ResourceHelpers::correctSoundPath(
    VFS::Path::NormalizedView resPath, const VFS::Manager& vfs)
{
    // Note: likely should be replaced with
    //     return correctResourcePath({ { "sound" } }, resPath, vfs, mp3);
    // but there is a slight difference in behaviour:
    // - `correctResourcePath(..., mp3)` first checks `.mp3`, then tries the original extension
    // - the implementation below first tries the original extension, then falls back to `.mp3`.

    // Workaround: Bethesda at some point converted some of the files to mp3, but the references were kept as .wav.
    if (!vfs.exists(resPath))
    {
        VFS::Path::Normalized sound(resPath);
        sound.changeExtension(mp3);
        return sound;
    }
    return VFS::Path::Normalized(resPath);
}

bool Misc::ResourceHelpers::isHiddenMarker(const ESM::RefId& id)
{
    return id == "prisonmarker" || id == "divinemarker" || id == "templemarker" || id == "northmarker";
}

namespace
{
    VFS::Path::Normalized getPathWithPattern(VFS::Path::NormalizedView resPath, std::string_view pattern)
    {
        const std::string_view::size_type position = Misc::findExtension(resPath.value());
        if (position == std::string::npos)
            return VFS::Path::Normalized(resPath);
        std::string withPattern(resPath.value());
        withPattern.insert(position, pattern);
        return VFS::Path::Normalized(std::move(withPattern));
    }

    VFS::Path::Normalized getBestLODMeshName(
        VFS::Path::NormalizedView resPath, const VFS::Manager& vfs, std::string_view pattern)
    {
        if (VFS::Path::Normalized result = getPathWithPattern(resPath, pattern); vfs.exists(result))
            return result;
        return VFS::Path::Normalized(resPath);
    }

    std::string_view getDistantMeshPattern(ESM::GameFormat gameFormat)
    {
        static constexpr std::string_view dist = "_dist";
        static constexpr std::string_view far = "_far";
        static constexpr std::string_view lod = "_lod";

        switch (gameFormat)
        {
            case ESM::GameFormat::TES3:
                return dist;
            case ESM::GameFormat::TES4:
                return far;
            case ESM::GameFormat::FO3:
            case ESM::GameFormat::FNV:
            case ESM::GameFormat::TES5:
            case ESM::GameFormat::FO4:
                return lod;
            default:
                return std::string_view();
        }
    }
}

VFS::Path::Normalized Misc::ResourceHelpers::getLODMeshName(
    ESM::GameFormat gameFormat, VFS::Path::NormalizedView resPath, const VFS::Manager& vfs, unsigned char lod)
{
    const std::string_view distantMeshPattern = getDistantMeshPattern(gameFormat);
    for (int l = lod; l >= 0; --l)
    {
        std::stringstream pattern;
        pattern << distantMeshPattern << "_" << l;
        const VFS::Path::Normalized meshName = getBestLODMeshName(resPath, vfs, pattern.view());
        if (meshName != resPath)
            return meshName;
    }
    return getBestLODMeshName(resPath, vfs, distantMeshPattern);
}

std::optional<VFS::Path::Normalized> Misc::ResourceHelpers::getAutoNormalMapName(
    VFS::Path::NormalizedView resPath, const VFS::Manager& vfs, std::string_view pattern)
{
    if (VFS::Path::Normalized result = getPathWithPattern(resPath, pattern); result != resPath && vfs.exists(result))
        return result;
    return std::nullopt;
}

std::optional<VFS::Path::Normalized> Misc::ResourceHelpers::getAutoNormalMapNameForTES4(
    VFS::Path::NormalizedView resPath, const VFS::Manager& vfs)
{
    static constexpr std::string_view patternTES4 = "_n";
    const std::string_view stem = resPath.stem();
    const std::size_t underscorePos = stem.rfind('_');
    if (underscorePos == std::string_view::npos)
        return getAutoNormalMapName(resPath, vfs, patternTES4);

    // E.g. texture_green.dds -> texture_n.dds
    VFS::Path::Normalized base(resPath.parent());
    base /= stem.substr(0, underscorePos);
    base.append(resPath.extension());
    if (std::optional<VFS::Path::Normalized> result = getAutoNormalMapName(base, vfs, patternTES4); result != resPath)
        return result;
    return std::nullopt;
}
