#include "face.hpp"

#include "morph.hpp"

#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>

namespace Fg
{
    Face buildFace(const FaceBlueprint& blueprint, Resource::ResourceSystem& resources)
    {
        Face face;
        for (const PartBlueprint& part : blueprint.mParts)
        {
            osg::ref_ptr<osg::Node> node = resources.getSceneManager()->getInstance(part.mMesh);

            morphModel(*node, part.mMesh, blueprint.mSymShape, blueprint.mAsymShape, resources);

            face.mParts.push_back({ std::move(node) });
        }
        return face;
    }
}
