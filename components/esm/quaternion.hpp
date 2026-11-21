#ifndef OPENMW_COMPONENTS_ESM_QUATERNION_H
#define OPENMW_COMPONENTS_ESM_QUATERNION_H

#include <glm/gtc/quaternion.hpp>
#include <osg/Quat>

namespace ESM
{
    // format 0, savegames only
    struct Quaternion
    {
        // w, x, y, z
        float mValues[4];

        Quaternion() = default;

        Quaternion(const glm::quat& q)
            : mValues{ q.w, q.x, q.y, q.z }
        {
        }

        Quaternion(const osg::Quat& q)
            : mValues{
                static_cast<float>(q.w()),
                static_cast<float>(q.x()),
                static_cast<float>(q.y()),
                static_cast<float>(q.z()),
            }
        {
        }

        operator glm::quat() const { return glm::quat(mValues[0], mValues[1], mValues[2], mValues[3]); }

        operator osg::Quat() const { return osg::Quat(mValues[1], mValues[2], mValues[3], mValues[0]); }
    };
}

#endif
