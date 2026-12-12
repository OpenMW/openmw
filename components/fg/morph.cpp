#include "morph.hpp"

#include "egm.hpp"
#include "shape.hpp"

#include <components/resource/fgfilemanager.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/sceneutil/riggeometry.hpp>
#include <components/vfs/manager.hpp>

#include <osg/Geometry>
#include <osg/NodeVisitor>

#include <format>
#include <functional>

namespace Fg
{
    namespace
    {
        class ShapeVisitor : public osg::NodeVisitor
        {
        public:
            explicit ShapeVisitor(std::function<bool(osg::Geometry&)> change)
                : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN)
                , mChange(std::move(change))
            {
            }

            void apply(osg::Drawable& drawable) override
            {
                if (auto* rig = dynamic_cast<SceneUtil::RigGeometry*>(&drawable))
                {
                    if (osg::ref_ptr<osg::Geometry> morphed = morph(*rig->getSourceGeometry()))
                        rig->setSourceGeometry(morphed);
                }
                else if (osg::Geometry* geometry = drawable.asGeometry())
                {
                    if (osg::ref_ptr<osg::Geometry> morphed = morph(*geometry))
                        mReplacements.push_back(
                            { getNodePath()[getNodePath().size() - 2]->asGroup(), geometry, std::move(morphed) });
                }
            }

            void replaceGeometries()
            {
                for (const Replacement& replacement : mReplacements)
                    replacement.mParent->replaceChild(replacement.mOld, replacement.mNew);
            }

        private:
            struct Replacement
            {
                osg::Group* mParent;
                osg::Drawable* mOld;
                osg::ref_ptr<osg::Geometry> mNew;
            };

            osg::ref_ptr<osg::Geometry> morph(const osg::Geometry& geometry) const
            {
                if (dynamic_cast<const osg::Vec3Array*>(geometry.getVertexArray()) == nullptr)
                    return nullptr;

                osg::ref_ptr<osg::Geometry> morphed = new osg::Geometry(geometry, osg::CopyOp::DEEP_COPY_ARRAYS);
                if (!mChange(*morphed))
                    return nullptr;

                morphed->dirtyBound();
                return morphed;
            }

            std::function<bool(osg::Geometry&)> mChange;
            std::vector<Replacement> mReplacements;
        };

        bool morphByEgm(osg::Geometry& geometry, VFS::Path::NormalizedView mesh, const std::vector<float>& symShape,
            const std::vector<float>& asymShape, Resource::ResourceSystem& resources)
        {
            Resource::FgFileManager& fgFiles = *resources.getFgFileManager();
            const std::string_view path = mesh.value();

            std::shared_ptr<const Egm> egm = fgFiles.getEgm(
                VFS::Path::Normalized(std::format("{}{}.egm", path.substr(0, path.rfind('.')), geometry.getName())));

            if (egm == nullptr)
                egm = fgFiles.getEgm(mesh);
            if (egm == nullptr)
                return false;

            auto& vertices = static_cast<osg::Vec3Array&>(*geometry.getVertexArray());
            if (vertices.size() != egm->mNumVertices) // either the vertices match
            {
                VFS::Path::Normalized tri(mesh);
                tri.changeExtension(VFS::Path::ExtensionView("tri")); // or we have extra stat morphs (expressions)

                if (!resources.getVFS()->exists(tri))
                    return false; // or it's a bad morph file
            }
            return morphVertices(vertices, *egm, symShape, asymShape);
        }
    }

    void morphModel(osg::Node& model, VFS::Path::NormalizedView mesh, const std::vector<float>& symShape,
        const std::vector<float>& asymShape, Resource::ResourceSystem& resources)
    {
        ShapeVisitor visitor(
            [&](osg::Geometry& geometry) { return morphByEgm(geometry, mesh, symShape, asymShape, resources); });

        model.accept(visitor);
        visitor.replaceGeometries();
    }
}
