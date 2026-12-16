#ifndef OPENMW_COMPONENTS_MISC_GLMIO_H
#define OPENMW_COMPONENTS_MISC_GLMIO_H

// Stream output for glm types in the same format as <osg/io_utils>.
// Don't combine with <glm/gtx/io.hpp>, which declares conflicting operators.

#include <glm/detail/qualifier.hpp>
#include <glm/gtc/quaternion.hpp>

#include <ostream>

namespace glm
{
    template <length_t L, typename T, qualifier Q>
    std::ostream& operator<<(std::ostream& stream, const vec<L, T, Q>& value)
    {
        for (length_t i = 0; i < L; ++i)
        {
            if (i != 0)
                stream << ' ';
            stream << value[i];
        }
        return stream;
    }

    template <typename T, qualifier Q>
    std::ostream& operator<<(std::ostream& stream, const qua<T, Q>& value)
    {
        return stream << value.x << ' ' << value.y << ' ' << value.z << ' ' << value.w;
    }

    template <length_t C, length_t R, typename T, qualifier Q>
    std::ostream& operator<<(std::ostream& stream, const mat<C, R, T, Q>& value)
    {
        stream << '{' << std::endl;
        for (length_t i = 0; i < C; ++i)
        {
            stream << '\t';
            for (length_t j = 0; j < R; ++j)
                stream << value[i][j] << ' ';
            stream << std::endl;
        }
        stream << '}' << std::endl;
        return stream;
    }
}

#endif
