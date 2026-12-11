#include <components/misc/convert.hpp>
#include <components/misc/glmio.hpp>

#include <osg/io_utils>

#include <gtest/gtest.h>

#include <sstream>
#include <string>

namespace
{
    template <class T>
    std::string toString(const T& value)
    {
        std::ostringstream stream;
        stream << value;
        return stream.str();
    }

    TEST(MiscGlmIo, vectorsShouldPrintLikeOsg)
    {
        EXPECT_EQ(toString(glm::vec2(1.5f, -2)), toString(osg::Vec2f(1.5f, -2)));
        EXPECT_EQ(toString(glm::vec3(1, 2.25f, -3)), toString(osg::Vec3f(1, 2.25f, -3)));
        EXPECT_EQ(toString(glm::vec4(1, 2, 3, 4.5f)), toString(osg::Vec4f(1, 2, 3, 4.5f)));
        EXPECT_EQ(toString(glm::dvec3(0.1, 0.2, 0.3)), toString(osg::Vec3d(0.1, 0.2, 0.3)));
        EXPECT_EQ(toString(glm::ivec2(-7, 42)), toString(osg::Vec2i(-7, 42)));
        EXPECT_EQ(toString(glm::vec3(1, 2.25f, -3)), "1 2.25 -3");
    }

    TEST(MiscGlmIo, quaternionShouldPrintXyzwLikeOsg)
    {
        const osg::Quat quat(0.5, -0.5, 0.25, 0.75);
        EXPECT_EQ(toString(Misc::Convert::toGlm(quat)), toString(quat));
        EXPECT_EQ(toString(glm::quat(4, 1, 2, 3)), "1 2 3 4");
    }

    TEST(MiscGlmIo, matrixShouldPrintLikeOsgForTheSameTransform)
    {
        const osg::Matrixf matrix
            = osg::Matrixf::rotate(osg::Quat(0.5, osg::Vec3f(0, 0, 1))) * osg::Matrixf::translate(osg::Vec3f(4, 5, 6));
        EXPECT_EQ(toString(Misc::Convert::toGlm(matrix)), toString(matrix));
    }

    TEST(MiscGlmIo, shouldWorkInGoogleTestMessages)
    {
        const std::string message = (testing::Message() << glm::vec3(1, 2, 3)).GetString();
        EXPECT_EQ(message, "1 2 3");
    }
}
