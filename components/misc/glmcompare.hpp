#ifndef OPENMW_COMPONENTS_MISC_GLMCOMPARE_H
#define OPENMW_COMPONENTS_MISC_GLMCOMPARE_H

// Lexicographic ordering for glm vectors, so they can key ordered containers the way osg vectors did
// with their operator<. glm defines no ordering of its own. Specializing std::less for these types is
// allowed, since they are not standard library types.

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <functional>

namespace Misc
{
    template <glm::length_t L, typename T, glm::qualifier Q>
    constexpr bool lexicographicLess(const glm::vec<L, T, Q>& lhs, const glm::vec<L, T, Q>& rhs)
    {
        for (glm::length_t i = 0; i < L; ++i)
        {
            if (lhs[i] < rhs[i])
                return true;
            if (rhs[i] < lhs[i])
                return false;
        }
        return false;
    }
}

template <glm::length_t L, typename T, glm::qualifier Q>
struct std::less<glm::vec<L, T, Q>>
{
    constexpr bool operator()(const glm::vec<L, T, Q>& lhs, const glm::vec<L, T, Q>& rhs) const
    {
        return Misc::lexicographicLess(lhs, rhs);
    }
};

#endif
