#include "face.hpp"

#include "morph.hpp"

#include <osg/MatrixTransform>
#include <osg/NodeVisitor>

#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>
#include <components/sceneutil/skeleton.hpp>

namespace Fg
{
    namespace
    {
        class ResetTransformsVisitor : public osg::NodeVisitor
        {
        public:
            ResetTransformsVisitor()
                : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN)
            {
            }

            void apply(osg::MatrixTransform& node) override
            {
                node.setMatrix(osg::Matrix::identity());
                traverse(node);
            }
        };
    }

    Face buildFace(const FaceBlueprint& blueprint, Resource::ResourceSystem& resources)
    {
        Face face;
        face.mParts.reserve(blueprint.mParts.size());
        for (const PartBlueprint& part : blueprint.mParts)
        {
            osg::ref_ptr<osg::Node> node = resources.getSceneManager()->getInstance(part.mMesh);
            morphModel(*node, part.mMesh, blueprint.mSymShape, blueprint.mAsymShape, resources);

            const bool skinned = dynamic_cast<SceneUtil::Skeleton*>(node.get()) != nullptr;
            if (!skinned)
            {
                ResetTransformsVisitor resetVisitor;
                node->accept(resetVisitor);
            }
            face.mParts.push_back({ std::move(node), skinned });
        }
        return face;
    }
}
