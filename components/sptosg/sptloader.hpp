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

        // Set the mask to use for billboards, so they can be kept out of the shadow pass. The default is the default
        // node mask.
        static void setBillboardNodeMask(unsigned int mask);

    private:
        static unsigned int sBillboardNodeMask;
    };
}

#endif
