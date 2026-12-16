#include <components/misc/convert.hpp>

#include <osg/Matrixf>
#include <osg/Quat>
#include <osg/Vec2f>
#include <osg/Vec2i>
#include <osg/Vec3d>
#include <osg/Vec3f>

#include <glm/gtc/matrix_transform.hpp>

#include <gtest/gtest.h>

#include <array>

namespace Misc::Convert
{
    namespace
    {
        constexpr float kEps = 1e-6f;

        TEST(MiscConvertGlm, Vec2RoundTrip)
        {
            const osg::Vec2f o(1.5f, -2.25f);
            const glm::vec2 g = toGlm(o);
            EXPECT_EQ(g.x, o.x());
            EXPECT_EQ(g.y, o.y());
            EXPECT_EQ(toOsg(g), o);
        }

        TEST(MiscConvertGlm, Vec3RoundTrip)
        {
            const osg::Vec3f o(1.0f, 2.0f, 3.0f);
            const glm::vec3 g = toGlm(o);
            EXPECT_EQ(g.x, 1.0f);
            EXPECT_EQ(g.y, 2.0f);
            EXPECT_EQ(g.z, 3.0f);
            EXPECT_EQ(toOsg(g), o);
        }

        TEST(MiscConvertGlm, QuatRoundTrip)
        {
            const osg::Quat o(0.1, 0.2, 0.3, 0.9);
            const glm::quat g = toGlm(o);
            EXPECT_NEAR(g.x, o.x(), kEps);
            EXPECT_NEAR(g.y, o.y(), kEps);
            EXPECT_NEAR(g.z, o.z(), kEps);
            EXPECT_NEAR(g.w, o.w(), kEps);
            const osg::Quat back = toOsg(g);
            EXPECT_NEAR(back.x(), o.x(), kEps);
            EXPECT_NEAR(back.y(), o.y(), kEps);
            EXPECT_NEAR(back.z(), o.z(), kEps);
            EXPECT_NEAR(back.w(), o.w(), kEps);
        }

        // Same transformation, opposite multiplication order.
        // OSG: v_new = v_old * M       (row-vector convention, row-major storage)
        // glm: v_new = M * v_old       (column-vector convention, column-major storage)
        // The 16-float memory image is identical between the two.
        TEST(MiscConvertGlm, MatrixTranslationPreservesTransform)
        {
            const osg::Matrixf o = osg::Matrixf::translate(4.0f, 5.0f, 6.0f);
            const glm::mat4 g = toGlm(o);

            const osg::Vec3f vo(1.0f, 2.0f, 3.0f);
            const osg::Vec3f mo = vo * o;

            const glm::vec4 vg(1.0f, 2.0f, 3.0f, 1.0f);
            const glm::vec4 mg = g * vg;

            EXPECT_NEAR(mo.x(), mg.x, kEps);
            EXPECT_NEAR(mo.y(), mg.y, kEps);
            EXPECT_NEAR(mo.z(), mg.z, kEps);
        }

        TEST(MiscConvertGlm, MatrixRotationPreservesTransform)
        {
            const osg::Matrixf o = osg::Matrixf::rotate(osg::Quat(0.2, osg::Vec3f(0, 0, 1)));
            const glm::mat4 g = toGlm(o);

            const osg::Vec3f vo(1.0f, 0.0f, 0.0f);
            const osg::Vec3f mo = vo * o;

            const glm::vec4 mg = g * glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);

            EXPECT_NEAR(mo.x(), mg.x, kEps);
            EXPECT_NEAR(mo.y(), mg.y, kEps);
            EXPECT_NEAR(mo.z(), mg.z, kEps);
        }

        TEST(MiscConvertGlm, MatrixRoundTrip)
        {
            const osg::Matrixf o
                = osg::Matrixf::translate(1.0f, 2.0f, 3.0f) * osg::Matrixf::rotate(osg::Quat(0.4, osg::Vec3f(0, 1, 0)));
            const osg::Matrixf back = toOsg(toGlm(o));
            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j)
                    EXPECT_NEAR(back(i, j), o(i, j), kEps) << "at (" << i << ", " << j << ")";
        }

        TEST(MiscConvertGlm, DefaultsMatchOsg)
        {
            EXPECT_EQ(glm::vec3(), toGlm(osg::Vec3f()));
            EXPECT_EQ(glm::quat(), toGlm(osg::Quat()));
            EXPECT_EQ(glm::mat4(), toGlm(osg::Matrixf()));
        }
        TEST(MiscConvertGlm, Vec3dRoundTripIsExact)
        {
            const osg::Vec3d o(1.0 / 3.0, -2.0e10, 0.1);
            const glm::dvec3 g = toGlm(o);
            EXPECT_EQ(g.x, o.x());
            EXPECT_EQ(g.y, o.y());
            EXPECT_EQ(g.z, o.z());
            EXPECT_EQ(toOsg(g), o);
        }

        TEST(MiscConvertGlm, Vec2iRoundTrip)
        {
            const osg::Vec2i o(-7, 42);
            const glm::ivec2 g = toGlm(o);
            EXPECT_EQ(g, glm::ivec2(-7, 42));
            EXPECT_EQ(toOsg(g), o);
        }

        TEST(MiscConvertGlm, MakeGlmVec3MatchesMakeOsgVec3f)
        {
            const float values[] = { 1.5f, -2.5f, 3.25f };
            EXPECT_EQ(makeGlmVec3(values), toGlm(makeOsgVec3f(values)));

            ESM::Pathgrid::Point point;
            point.mX = -100;
            point.mY = 200;
            point.mZ = 300;
            EXPECT_EQ(makeGlmVec3(point), toGlm(makeOsgVec3f(point)));
            EXPECT_EQ(makeGlmVec3(point), glm::vec3(-100, 200, 300));

            const btVector3 bullet(1.25, -0.5, 8);
            EXPECT_EQ(makeGlmVec3(bullet), toGlm(makeOsgVec3f(bullet)));
        }

        TEST(MiscConvertGlm, BulletVectorRoundTrip)
        {
            const glm::vec3 g(1.5f, -2.25f, 1e6f);
            const btVector3 b = toBullet(g);
            EXPECT_EQ(b, toBullet(toOsg(g)));
            EXPECT_EQ(glm::vec3(toGlm(b)), g);
            EXPECT_EQ(toGlm(b), toGlm(toOsg(b)));
            EXPECT_EQ(toGlmXY(b), toGlm(toOsgXY(b)));
        }

        TEST(MiscConvertGlm, BulletQuaternionRoundTrip)
        {
            const glm::quat g = glm::angleAxis(0.7f, glm::normalize(glm::vec3(1, -2, 0.5f)));
            const btQuaternion b = toBullet(g);
            EXPECT_EQ(b, toBullet(toOsg(g)));
            const glm::quat back = toGlm(b);
            EXPECT_NEAR(back.x, g.x, kEps);
            EXPECT_NEAR(back.y, g.y, kEps);
            EXPECT_NEAR(back.z, g.z, kEps);
            EXPECT_NEAR(back.w, g.w, kEps);
        }

        struct MiscConvertMakeGlmQuatTest : testing::TestWithParam<std::array<float, 3>>
        {
        };

        // makeGlmQuat composes natively in glm; it must stay the same rotation as makeOsgQuat, which the
        // rest of the engine still uses.
        TEST_P(MiscConvertMakeGlmQuatTest, shouldMatchOsg)
        {
            const float rotation[3] = { GetParam()[0], GetParam()[1], GetParam()[2] };
            const glm::quat g = makeGlmQuat(rotation);
            const osg::Quat o = makeOsgQuat(rotation);
            EXPECT_NEAR(g.x, o.x(), kEps);
            EXPECT_NEAR(g.y, o.y(), kEps);
            EXPECT_NEAR(g.z, o.z(), kEps);
            EXPECT_NEAR(g.w, o.w(), kEps);

            for (const osg::Vec3f& v : { osg::Vec3f(1, 0, 0), osg::Vec3f(0, 1, 0), osg::Vec3f(0, 0, 1) })
            {
                const osg::Vec3f expected = o * v;
                const glm::vec3 actual = g * toGlm(v);
                EXPECT_NEAR(actual.x, expected.x(), kEps);
                EXPECT_NEAR(actual.y, expected.y(), kEps);
                EXPECT_NEAR(actual.z, expected.z(), kEps);
            }
        }

        INSTANTIATE_TEST_SUITE_P(Rotations, MiscConvertMakeGlmQuatTest,
            testing::Values(std::array<float, 3>{ 0, 0, 0 }, std::array<float, 3>{ 0.5f, 0, 0 },
                std::array<float, 3>{ 0, 0.5f, 0 }, std::array<float, 3>{ 0, 0, 0.5f },
                std::array<float, 3>{ 0.3f, -1.2f, 2.9f }, std::array<float, 3>{ -3.1f, 1.5f, -0.7f },
                std::array<float, 3>{ 1.5707964f, 0.25f, -1.5707964f }));

        TEST(MiscConvertGlm, MakeGlmQuatFromPosition)
        {
            ESM::Position position{};
            position.rot[0] = 0.1f;
            position.rot[1] = -0.2f;
            position.rot[2] = 0.3f;
            EXPECT_EQ(makeGlmQuat(position), makeGlmQuat(position.rot));
        }
    }
}
