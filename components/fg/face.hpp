#ifndef OPENMW_COMPONENTS_FG_FACE_H
#define OPENMW_COMPONENTS_FG_FACE_H

#include <components/vfs/pathutil.hpp>

#include <osg/Node>
#include <osg/ref_ptr>

#include <vector>

namespace Resource
{
    class ResourceSystem;
}

namespace Fg
{
    struct PartBlueprint
    {
        VFS::Path::Normalized mMesh;
    };

    struct FaceBlueprint
    {
        std::vector<float> mSymShape;
        std::vector<float> mAsymShape;
        std::vector<PartBlueprint> mParts;
    };

    struct Face
    {
        struct Part
        {
            osg::ref_ptr<osg::Node> mNode;
            bool mSkinned;
        };

        std::vector<Part> mParts;
    };

    Face buildFace(const FaceBlueprint& blueprint, Resource::ResourceSystem& resources);
}

#endif
