#ifndef OPENMW_COMPONENTS_SPTOSG_LOADER
#define OPENMW_COMPONENTS_SPTOSG_LOADER

#include <components/spt/file.hpp>
#include <components/vfs/pathutil.hpp>

#include <osg/ref_ptr>

namespace osg
{
    class Node;
}

namespace Resource
{
    class ImageManager;
}

namespace SptOsg
{
    class Loader
    {
    public:
        static osg::ref_ptr<osg::Node> load(
            const Spt::SPTFile& file, VFS::Path::NormalizedView path, Resource::ImageManager* imageManager);
    };
}

#endif
