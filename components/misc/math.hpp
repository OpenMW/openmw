#ifndef OPENMW_COMPONENTS_MISC_MATH_H
#define OPENMW_COMPONENTS_MISC_MATH_H

#include <osg/Vec3f>

#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

#include <cmath>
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

    /// Normalizes \a value in place and returns its previous length, like osg's Vec*::normalize. A zero
    /// vector is left unchanged, where glm::normalize would give NaN.
    template <glm::length_t L, typename T, glm::qualifier Q>
    T normalizeInPlace(glm::vec<L, T, Q>& value)
    {
        const T norm = glm::length(value);
        if (norm > T(0))
            value *= T(1) / norm;
        return norm;
    }

    template <class T>
    constexpr T square(T value)
    {
        return value * value;
    }

    /// -1 for negative values, 1 otherwise (including 0), like osg::sign. glm::sign returns 0 for 0.
    template <class T>
    constexpr T sign(T value)
    {
        return value < T(0) ? T(-1) : T(1);
    }

    /// The shortest rotation taking direction \a from to direction \a to, like osg::Quat::makeRotate(from, to).
    /// Neither argument needs to be normalized. For opposite directions it turns by pi about an axis
    /// perpendicular to \a from, chosen as osg does. A zero vector has no direction and gives no rotation, where
    /// osg gives NaN.
    inline glm::quat makeRotation(const glm::vec3& from, const glm::vec3& to)
    {
        glm::dvec3 source(from);
        glm::dvec3 target(to);

        const double fromLength2 = length2(source);
        const double toLength2 = length2(target);
        if (fromLength2 == 0.0 || toLength2 == 0.0)
            return glm::identity<glm::quat>();

        double fromLength = 1.0;
        if (fromLength2 < 1.0 - 1e-7 || fromLength2 > 1.0 + 1e-7)
        {
            fromLength = std::sqrt(fromLength2);
            source /= fromLength;
        }

        if (toLength2 < 1.0 - 1e-7 || toLength2 > 1.0 + 1e-7)
        {
            const double toLength
                = toLength2 > fromLength2 - 1e-7 && toLength2 < fromLength2 + 1e-7 ? fromLength : std::sqrt(toLength2);
            target /= toLength;
        }

        const double dotProductPlus1 = 1.0 + glm::dot(source, target);
        if (dotProductPlus1 < 1e-7)
        {
            if (std::abs(source.x) < 0.6)
            {
                const double norm = std::sqrt(1.0 - source.x * source.x);
                return glm::quat(glm::dquat(0.0, 0.0, source.z / norm, -source.y / norm));
            }
            if (std::abs(source.y) < 0.6)
            {
                const double norm = std::sqrt(1.0 - source.y * source.y);
                return glm::quat(glm::dquat(0.0, -source.z / norm, 0.0, source.x / norm));
            }
            const double norm = std::sqrt(1.0 - source.z * source.z);
            return glm::quat(glm::dquat(0.0, source.y / norm, -source.x / norm, 0.0));
        }

        const double s = std::sqrt(0.5 * dotProductPlus1);
        const glm::dvec3 axis = glm::cross(source, target / (2.0 * s));
        return glm::quat(glm::dquat(s, axis.x, axis.y, axis.z));
    }

    inline glm::vec3 getVectorToLine(const glm::vec3& position, const glm::vec3& a, const glm::vec3& b)
    {
        glm::vec3 direction = b - a;
        normalizeInPlace(direction);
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
