#ifndef OPENMW_COMPONENTS_SCENEUTIL_BILLBOARDGEOMETRY_H
#define OPENMW_COMPONENTS_SCENEUTIL_BILLBOARDGEOMETRY_H

#include <vector>

#include <osg/Geometry>

namespace osg
{
    class Program;
}

namespace SceneUtil
{
    /// @brief A unit card with its base at the origin, which objects.vert turns about its up axis to face the camera.
    /// @note The shader visitor detects it to pick the billboard shader, and object paging draws every copy of it in a
    /// chunk with createInstances().
    class BillboardGeometry : public osg::Geometry
    {
    public:
        struct Instance
        {
            osg::Vec3f mOrigin;
            float mWidth;
            // Base to top
            osg::Vec3f mUp;
        };

        BillboardGeometry();
        BillboardGeometry(const BillboardGeometry& copy, const osg::CopyOp& copyop = osg::CopyOp::SHALLOW_COPY);

        META_Object(SceneUtil, BillboardGeometry)

        /// Binds the vertex attributes that objects.vert reads for billboards
        static void addAttribLocations(osg::Program& program);

        /// One instanced draw with a copy of the card for each instance, relative to the returned node
        osg::ref_ptr<osg::Node> createInstances(const std::vector<Instance>& instances) const;

    private:
        static constexpr unsigned int sOriginAttribute = 6;
        static constexpr unsigned int sUpAttribute = 7;
    };
}

#endif
