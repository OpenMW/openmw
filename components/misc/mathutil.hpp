#ifndef MISC_MATHUTIL_H
#define MISC_MATHUTIL_H

#include <components/misc/convert.hpp>

#include <osg/Matrixf>
#include <osg/Quat>
#include <osg/Vec2f>
#include <osg/Vec3f>

#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cmath>
#include <type_traits>

namespace Misc
{
    /// Normalizes given angle to the range [-PI, PI]. E.g. PI*3/2 -> -PI/2.
    inline double normalizeAngle(double angle)
    {
        double fullTurns = angle / glm::two_pi<double>() + 0.5;
        return (fullTurns - std::floor(fullTurns) - 0.5) * glm::two_pi<double>();
    }

    /// Rotates given 2d vector counterclockwise. Angle is in radians.
    inline glm::vec2 rotateVec2f(const glm::vec2& vec, float angle)
    {
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        return glm::vec2(c * vec.x - s * vec.y, s * vec.x + c * vec.y);
    }

    inline osg::Vec2f rotateVec2f(const osg::Vec2f& vec, float angle)
    {
        return Misc::Convert::toOsg(rotateVec2f(Misc::Convert::toGlm(vec), angle));
    }

    namespace Detail
    {
        // Keep these in double: near pitch = +/- pi/2, float gives errors of about 1e-3 rad.

        inline glm::dvec3 eulerAnglesXZ(const glm::dvec3& forward)
        {
            return glm::dvec3(-std::asin(forward.z), 0, std::atan2(forward.x, forward.y));
        }

        inline glm::dvec3 eulerAnglesZYX(const glm::dvec3& forward, const glm::dvec3& up)
        {
            const double y = -std::asin(up.x);
            const double x = std::atan2(up.y, up.z);
            // osg::Quat::operator* composes in the reverse order of glm's. The osg original was
            // Quat(x, X) * Quat(y, Y), so the operands are swapped here.
            const glm::dquat q = glm::angleAxis(y, glm::dvec3(0, 1, 0)) * glm::angleAxis(x, glm::dvec3(1, 0, 0));
            const glm::dvec3 forwardZ = q * forward;
            return glm::dvec3(x, y, std::atan2(forwardZ.x, forwardZ.y));
        }

        inline glm::dvec3 forward(const glm::dquat& q)
        {
            return glm::normalize(q * glm::dvec3(0, 1, 0));
        }

        inline glm::dvec3 up(const glm::dquat& q)
        {
            return glm::normalize(q * glm::dvec3(0, 0, 1));
        }

        // osg stores row-major with row-vector semantics: row 1 is the image of the local +Y axis. In
        // glm::make_mat4(osg.ptr()) column-major storage that same row is column 1, and row 2 is column 2.
        inline glm::dvec3 forward(const glm::mat4& m)
        {
            return glm::normalize(glm::dvec3(m[1]));
        }

        inline glm::dvec3 up(const glm::mat4& m)
        {
            return glm::normalize(glm::dvec3(m[2]));
        }

        inline glm::dquat toDouble(const osg::Quat& q)
        {
            return glm::dquat(q.w(), q.x(), q.y(), q.z());
        }
    }

    inline glm::vec3 toEulerAnglesXZ(const glm::vec3& forward)
    {
        return glm::vec3(Detail::eulerAnglesXZ(glm::dvec3(forward)));
    }

    inline glm::vec3 toEulerAnglesXZ(const glm::quat& quat)
    {
        return glm::vec3(Detail::eulerAnglesXZ(Detail::forward(glm::dquat(quat))));
    }

    inline glm::vec3 toEulerAnglesXZ(const glm::mat4& m)
    {
        return glm::vec3(Detail::eulerAnglesXZ(Detail::forward(m)));
    }

    inline osg::Vec3f toEulerAnglesXZ(const osg::Vec3f& forward)
    {
        return Misc::Convert::toOsg(toEulerAnglesXZ(Misc::Convert::toGlm(forward)));
    }

    inline osg::Vec3f toEulerAnglesXZ(const osg::Quat& quat)
    {
        return Misc::Convert::toOsg(glm::vec3(Detail::eulerAnglesXZ(Detail::forward(Detail::toDouble(quat)))));
    }

    inline osg::Vec3f toEulerAnglesXZ(const osg::Matrixf& m)
    {
        return Misc::Convert::toOsg(toEulerAnglesXZ(Misc::Convert::toGlm(m)));
    }

    inline glm::vec3 toEulerAnglesZYX(const glm::vec3& forward, const glm::vec3& up)
    {
        return glm::vec3(Detail::eulerAnglesZYX(glm::dvec3(forward), glm::dvec3(up)));
    }

    inline glm::vec3 toEulerAnglesZYX(const glm::quat& quat)
    {
        const glm::dquat q(quat);
        return glm::vec3(Detail::eulerAnglesZYX(Detail::forward(q), Detail::up(q)));
    }

    inline glm::vec3 toEulerAnglesZYX(const glm::mat4& m)
    {
        return glm::vec3(Detail::eulerAnglesZYX(Detail::forward(m), Detail::up(m)));
    }

    inline osg::Vec3f toEulerAnglesZYX(const osg::Vec3f& forward, const osg::Vec3f& up)
    {
        return Misc::Convert::toOsg(toEulerAnglesZYX(Misc::Convert::toGlm(forward), Misc::Convert::toGlm(up)));
    }

    inline osg::Vec3f toEulerAnglesZYX(const osg::Quat& quat)
    {
        const glm::dquat q = Detail::toDouble(quat);
        return Misc::Convert::toOsg(glm::vec3(Detail::eulerAnglesZYX(Detail::forward(q), Detail::up(q))));
    }

    inline osg::Vec3f toEulerAnglesZYX(const osg::Matrixf& m)
    {
        return Misc::Convert::toOsg(toEulerAnglesZYX(Misc::Convert::toGlm(m)));
    }

    template <class T>
    bool isPowerOfTwo(T x)
    {
        static_assert(std::is_integral_v<T>);
        return ((x > 0) && ((x & (x - 1)) == 0));
    }

    inline int nextPowerOfTwo(int v)
    {
        if (isPowerOfTwo(v))
            return v;
        int depth = 0;
        while (v)
        {
            v >>= 1;
            depth++;
        }
        return 1 << depth;
    }
}

#endif
