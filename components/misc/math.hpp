#ifndef OPENMW_COMPONENTS_MISC_MATH_H
#define OPENMW_COMPONENTS_MISC_MATH_H

#include <osg/Vec3f>

#include <glm/geometric.hpp>
#include <glm/vec3.hpp>

#include <type_traits>

namespace Misc
{
    /// Squared length, the glm counterpart of osg's length2(). glm's own lives in the experimental gtx/norm.
    template <glm::length_t L, typename T, glm::qualifier Q>
    T length2(const glm::vec<L, T, Q>& value)
    {
        if constexpr (std::is_floating_point_v<T>)
            return glm::dot(value, value);
        else
        {
            // glm::dot rejects integer vectors.
            T result = 0;
            for (glm::length_t i = 0; i < L; ++i)
                result += value[i] * value[i];
            return result;
        }
    }

    /// Squared distance between two points.
    template <glm::length_t L, typename T, glm::qualifier Q>
    T distance2(const glm::vec<L, T, Q>& a, const glm::vec<L, T, Q>& b)
    {
        return length2(b - a);
    }

    inline glm::vec3 getVectorToLine(const glm::vec3& position, const glm::vec3& a, const glm::vec3& b)
    {
        glm::vec3 direction = b - a;
        // osg::Vec3f::normalize leaves a zero vector unchanged, where glm::normalize gives NaN.
        const float length = glm::length(direction);
        if (length > 0)
            direction /= length;
        return glm::cross(position - a, direction);
    }

    inline osg::Vec3f getVectorToLine(const osg::Vec3f& position, const osg::Vec3f& a, const osg::Vec3f& b)
    {
        const glm::vec3 result = getVectorToLine(glm::vec3(position.x(), position.y(), position.z()),
            glm::vec3(a.x(), a.y(), a.z()), glm::vec3(b.x(), b.y(), b.z()));
        return osg::Vec3f(result.x, result.y, result.z);
    }
}

#endif
