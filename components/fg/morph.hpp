#ifndef OPENMW_COMPONENTS_FG_MORPH_H
#define OPENMW_COMPONENTS_FG_MORPH_H

#include <components/vfs/pathutil.hpp>

#include <vector>

namespace osg
{
    class Node;
}

namespace Resource
{
    class ResourceSystem;
}

namespace Fg
{
    void morphModel(osg::Node& model, VFS::Path::NormalizedView mesh, const std::vector<float>& symShape,
        const std::vector<float>& asymShape, Resource::ResourceSystem& resources);
}

#endif
