#include "billboardgeometry.hpp"

#include <algorithm>
#include <limits>

#include <osg/Group>
#include <osg/Program>
#include <osg/VertexAttribDivisor>
#include <osgUtil/CullVisitor>

#include "nodecallback.hpp"

namespace SceneUtil
{
    namespace
    {
        // The instanced draw's bound covers the whole chunk, so small feature culling never drops it. Do the same test
        // with the biggest card instead, scaled by the camera's LOD scale so a camera can ask for coarser detail.
        class SmallBillboardsCullCallback
            : public NodeCallback<SmallBillboardsCullCallback, osg::Node*, osgUtil::CullVisitor*>
        {
        public:
            SmallBillboardsCullCallback(const osg::BoundingBox& box, float radius)
                : mBox(box)
                , mRadius(radius)
            {
            }

            void operator()(osg::Node* node, osgUtil::CullVisitor* cv)
            {
                const osg::CullingSet& cullingSet = cv->getCurrentCullingSet();
                if (cullingSet.getCullingMask() & osg::CullingSet::SMALL_FEATURE_CULLING)
                {
                    // Distance along the view of the nearest corner, scaled to pixels
                    float nearest = std::numeric_limits<float>::max();
                    for (unsigned int i = 0; i < 8; ++i)
                        nearest = std::min(nearest, mBox.corner(i) * cullingSet.getPixelSizeVector());
                    if (nearest > 0.f
                        && mRadius < nearest * cv->getLODScale() * cullingSet.getSmallFeatureCullingPixelSize())
                        return;
                }
                traverse(node, cv);
            }

        private:
            osg::BoundingBox mBox;
            float mRadius;
        };
    }

    BillboardGeometry::BillboardGeometry()
    {
        osg::ref_ptr<osg::Vec3Array> vertices = new osg::Vec3Array;
        vertices->push_back(osg::Vec3f(-0.5f, 0.f, 0.f));
        vertices->push_back(osg::Vec3f(0.5f, 0.f, 0.f));
        vertices->push_back(osg::Vec3f(-0.5f, 0.f, 1.f));
        vertices->push_back(osg::Vec3f(0.5f, 0.f, 1.f));
        // Images are top-left origin, so the top edge samples t = 0
        osg::ref_ptr<osg::Vec2Array> texCoords = new osg::Vec2Array;
        texCoords->push_back(osg::Vec2f(0.f, 1.f));
        texCoords->push_back(osg::Vec2f(1.f, 1.f));
        texCoords->push_back(osg::Vec2f(0.f, 0.f));
        texCoords->push_back(osg::Vec2f(1.f, 0.f));
        const osg::Vec3f normal(0.f, -1.f, 0.f);
        const osg::Vec4f color(1.f, 1.f, 1.f, 1.f);
        const osg::Vec4f origin(0.f, 0.f, 0.f, 1.f);
        const osg::Vec3f up(0.f, 0.f, 1.f);

        setVertexArray(vertices);
        setTexCoordArray(0, texCoords);
        setNormalArray(new osg::Vec3Array(osg::Array::BIND_OVERALL, 1, &normal));
        setColorArray(new osg::Vec4Array(osg::Array::BIND_OVERALL, 1, &color));
        // Base, width and up axis, the same for the whole card. Instancing gives each copy its own
        setVertexAttribArray(sOriginAttribute, new osg::Vec4Array(osg::Array::BIND_OVERALL, 1, &origin));
        setVertexAttribArray(sUpAttribute, new osg::Vec3Array(osg::Array::BIND_OVERALL, 1, &up));
        addPrimitiveSet(new osg::DrawArrays(GL_TRIANGLE_STRIP, 0, 4));
        // Whichever way it turns
        setInitialBound(osg::BoundingBox(-0.5f, -0.5f, 0.f, 0.5f, 0.5f, 1.f));
    }

    BillboardGeometry::BillboardGeometry(const BillboardGeometry& copy, const osg::CopyOp& copyop)
        : osg::Geometry(copy, copyop)
    {
    }

    void BillboardGeometry::addAttribLocations(osg::Program& program)
    {
        program.addBindAttribLocation("aBillboardOrigin", sOriginAttribute);
        program.addBindAttribLocation("aBillboardUp", sUpAttribute);
    }

    osg::ref_ptr<osg::Node> BillboardGeometry::createInstances(const std::vector<Instance>& instances) const
    {
        // The arrays are copied because switching this copy to VBOs would give the shared arrays a buffer object too,
        // and the primitives because they get the instance count. It's a plain geometry, it already has its shader.
        osg::ref_ptr<osg::Geometry> geometry
            = new osg::Geometry(*this, osg::CopyOp::DEEP_COPY_ARRAYS | osg::CopyOp::DEEP_COPY_PRIMITIVES);
        osg::ref_ptr<osg::Vec4Array> origins = new osg::Vec4Array;
        osg::ref_ptr<osg::Vec3Array> ups = new osg::Vec3Array;
        origins->reserve(instances.size());
        ups->reserve(instances.size());
        osg::BoundingBox box;
        float radius = 0.f;
        for (const Instance& instance : instances)
        {
            radius = std::max(radius, std::max(instance.mWidth, instance.mUp.length()) / 2);
            origins->push_back(osg::Vec4f(instance.mOrigin, instance.mWidth));
            ups->push_back(instance.mUp);
            const float halfWidth = instance.mWidth / 2;
            const osg::Vec3f extent(halfWidth, halfWidth, halfWidth);
            box.expandBy(instance.mOrigin - extent);
            box.expandBy(instance.mOrigin + instance.mUp + extent);
        }
        geometry->setVertexAttribArray(sOriginAttribute, origins, osg::Array::BIND_PER_VERTEX);
        geometry->setVertexAttribArray(sUpAttribute, ups, osg::Array::BIND_PER_VERTEX);
        for (unsigned int i = 0; i < geometry->getNumPrimitiveSets(); ++i)
            geometry->getPrimitiveSet(i)->setNumInstances(static_cast<int>(instances.size()));
        geometry->setInitialBound(box);
        // Display lists do not support instancing
        geometry->setUseDisplayList(false);
        geometry->setUseVertexBufferObjects(true);

        osg::ref_ptr<osg::Group> group = new osg::Group;
        osg::StateSet* stateset = group->getOrCreateStateSet();
        stateset->setAttribute(new osg::VertexAttribDivisor(sOriginAttribute, 1));
        stateset->setAttribute(new osg::VertexAttribDivisor(sUpAttribute, 1));
        group->addChild(geometry);
        group->addCullCallback(new SmallBillboardsCullCallback(box, radius));
        return group;
    }
}
