#include <components/misc/glmio.hpp>
#include <components/misc/math.hpp>
#include <components/misc/mathutil.hpp>

#include <osg/io_utils>

#include <glm/gtc/quaternion.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <iomanip>
#include <limits>
#include <utility>

MATCHER_P2(GlmVec3Eq, other, precision, "")
{
    return std::abs(arg.x - other.x) < precision && std::abs(arg.y - other.y) < precision
        && std::abs(arg.z - other.z) < precision;
}

namespace testing
{
    template <>
    inline testing::Message& Message::operator<<(const osg::Vec3f& value)
    {
        return (*this) << std::setprecision(std::numeric_limits<float>::max_exponent10) << "osg::Vec3f(" << value.x()
                       << ", " << value.y() << ", " << value.z() << ')';
    }

    template <>
    inline testing::Message& Message::operator<<(const osg::Quat& value)
    {
        return (*this) << std::setprecision(std::numeric_limits<float>::max_exponent10) << "osg::Quat(" << value.x()
                       << ", " << value.y() << ", " << value.z() << ", " << value.w() << ')';
    }
}

namespace Misc
{
    namespace
    {
        using namespace testing;

        using EulerCase = std::pair<osg::Quat, osg::Vec3f>;

        // The quaternion as a glm::quat. glm::quat is float, so this rounds the osg::Quat's doubles.
        glm::quat toFloatQuat(const osg::Quat& q)
        {
            return Misc::Convert::toGlm(q);
        }

        // The quaternion as a glm::dquat, exactly.
        glm::dquat toDoubleQuat(const osg::Quat& q)
        {
            return glm::dquat(q.w(), q.x(), q.y(), q.z());
        }

        glm::dvec3 rotate(const osg::Quat& q, const glm::dvec3& v)
        {
            return toDoubleQuat(q) * v;
        }

        // Direction the angles returned by toEulerAnglesXZ point the local +Y axis at.
        glm::dvec3 forwardFromXZ(const glm::vec3& angles)
        {
            const double x = angles.x;
            const double z = angles.z;
            return glm::dvec3(std::sin(z) * std::cos(x), std::cos(z) * std::cos(x), -std::sin(x));
        }

        // Inverse of the decomposition in toEulerAnglesZYX: it rotates by X then Y to bring up to +Z
        // and forward into the XY plane at heading z.
        std::pair<glm::dvec3, glm::dvec3> forwardAndUpFromZYX(const glm::vec3& angles)
        {
            const glm::dquat xy = glm::angleAxis(static_cast<double>(angles.y), glm::dvec3(0, 1, 0))
                * glm::angleAxis(static_cast<double>(angles.x), glm::dvec3(1, 0, 0));
            const glm::dquat inverse = glm::inverse(xy);
            const double z = angles.z;
            return { inverse * glm::dvec3(std::sin(z), std::cos(z), 0), inverse * glm::dvec3(0, 0, 1) };
        }

        void expectNear(const glm::dvec3& actual, const glm::dvec3& expected, double precision)
        {
            EXPECT_NEAR(actual.x, expected.x, precision);
            EXPECT_NEAR(actual.y, expected.y, precision);
            EXPECT_NEAR(actual.z, expected.z, precision);
        }

        const EulerCase eulerAnglesXZQuat[] = {
            {
                osg::Quat(1, 0, 0, 0),
                osg::Vec3f(0, 0, osg::PIf),
            },
            {
                osg::Quat(0, 1, 0, 0),
                osg::Vec3f(0, 0, 0),
            },
            {
                osg::Quat(0, 0, 1, 0),
                osg::Vec3f(0, 0, osg::PIf),
            },
            {
                osg::Quat(0, 0, 0, 1),
                osg::Vec3f(0, 0, 0),
            },
            {
                osg::Quat(-0.5, -0.5, -0.5, -0.5),
                osg::Vec3f(-osg::PI_2f, 0, 0),
            },
            {
                osg::Quat(0.5, -0.5, -0.5, -0.5),
                osg::Vec3f(0, 0, -osg::PI_2f),
            },
            {
                osg::Quat(0.5, 0.5, -0.5, -0.5),
                osg::Vec3f(osg::PI_2f, 0, 0),
            },
            {
                osg::Quat(0.5, 0.5, 0.5, -0.5),
                osg::Vec3f(0, 0, osg::PI_2f),
            },
            {
                osg::Quat(0.5, 0.5, 0.5, 0.5),
                osg::Vec3f(-osg::PI_2f, 0, 0),
            },
            {
                // normalized osg::Quat(0.1, 0.2, 0.3, 0.4)
                osg::Quat(0.18257418583505536, 0.36514837167011072, 0.54772255750516607, 0.73029674334022143),
                osg::Vec3f(-0.72972762584686279296875f, 0, -1.10714876651763916015625f),
            },
            {
                osg::Quat(-0.18257418583505536, 0.36514837167011072, 0.54772255750516607, 0.73029674334022143),
                osg::Vec3f(-0.13373161852359771728515625f, 0, -1.2277724742889404296875f),
            },
            {
                osg::Quat(0.18257418583505536, -0.36514837167011072, 0.54772255750516607, 0.73029674334022143),
                osg::Vec3f(0.13373161852359771728515625f, 0, -1.2277724742889404296875f),
            },
            {
                osg::Quat(0.18257418583505536, 0.36514837167011072, -0.54772255750516607, 0.73029674334022143),
                osg::Vec3f(0.13373161852359771728515625f, 0, 1.2277724742889404296875f),
            },
            {
                osg::Quat(0.18257418583505536, 0.36514837167011072, 0.54772255750516607, -0.73029674334022143),
                osg::Vec3f(-0.13373161852359771728515625, 0, 1.2277724742889404296875f),
            },
        };

        // Close to pitch = -pi/2, where yaw is derived from near-zero components of the forward vector.
        // Expected values are the float64 evaluation of the input as given. Before the glm migration
        // this case pinned float rounding noise (yaw 2.5199802), which a float implementation reproduced
        // only without FMA contraction.
        const EulerCase eulerAnglesXZQuatNearGimbal[] = {
            {
                osg::Quat(0.246736, -0.662657, -0.662667, 0.246739),
                osg::Vec3f(-1.5707809925079345703125f, 0, 2.5189907550811767578125f),
            },
        };

        struct MiscToEulerAnglesXZQuatTest : TestWithParam<EulerCase>
        {
        };

        TEST_P(MiscToEulerAnglesXZQuatTest, shouldReturnValueCloseTo)
        {
            const glm::vec3 result = toEulerAnglesXZ(toDoubleQuat(GetParam().first));
            EXPECT_THAT(result, GlmVec3Eq(Misc::Convert::toGlm(GetParam().second), 1e-6))
                << "toEulerAnglesXZ(" << GetParam().first << ") = " << result;
        }

        // The float overload evaluates the same double-precision decomposition of the rounded input.
        TEST_P(MiscToEulerAnglesXZQuatTest, floatQuatShouldMatchDoubleQuat)
        {
            const glm::quat quat = toFloatQuat(GetParam().first);
            EXPECT_THAT(toEulerAnglesXZ(quat), GlmVec3Eq(toEulerAnglesXZ(glm::dquat(quat)), 1e-6f));
        }

        // The decomposition must describe the input rotation, also where the angles themselves are
        // ill-conditioned.
        TEST_P(MiscToEulerAnglesXZQuatTest, shouldReproduceForwardDirection)
        {
            const osg::Quat& quat = GetParam().first;
            const glm::dvec3 forward = glm::normalize(rotate(quat, glm::dvec3(0, 1, 0)));
            expectNear(forwardFromXZ(toEulerAnglesXZ(toDoubleQuat(quat))), forward, 1e-6);
            expectNear(forwardFromXZ(toEulerAnglesXZ(toFloatQuat(quat))), forward, 1e-5);
        }

        INSTANTIATE_TEST_SUITE_P(FromQuat, MiscToEulerAnglesXZQuatTest, ValuesIn(eulerAnglesXZQuat));
        INSTANTIATE_TEST_SUITE_P(
            FromQuatNearGimbal, MiscToEulerAnglesXZQuatTest, ValuesIn(eulerAnglesXZQuatNearGimbal));

        struct MiscToEulerAnglesXZMatrixTest : TestWithParam<EulerCase>
        {
        };

        // Matrices are float, and far from gimbal lock float precision is enough to agree with the
        // quaternion overload.
        TEST_P(MiscToEulerAnglesXZMatrixTest, shouldMatchQuatOverload)
        {
            const glm::quat quat = toFloatQuat(GetParam().first);
            const glm::vec3 expected = toEulerAnglesXZ(quat);
            EXPECT_THAT(toEulerAnglesXZ(glm::mat4_cast(quat)), GlmVec3Eq(expected, 1e-5f));
            // An osg::Matrixf carried over with Misc::Convert::toGlm describes the same rotation.
            EXPECT_THAT(toEulerAnglesXZ(Misc::Convert::toGlm(osg::Matrixf(Misc::Convert::toOsg(quat)))),
                GlmVec3Eq(expected, 1e-5f));
        }

        INSTANTIATE_TEST_SUITE_P(FromQuat, MiscToEulerAnglesXZMatrixTest, ValuesIn(eulerAnglesXZQuat));

        TEST(MiscToEulerAnglesXZForwardTest, shouldMatchQuatOverload)
        {
            const glm::quat quat = glm::angleAxis(0.4f, glm::normalize(glm::vec3(1, 2, 3)));
            const glm::vec3 forward = quat * glm::vec3(0, 1, 0);
            EXPECT_THAT(toEulerAnglesXZ(forward), GlmVec3Eq(toEulerAnglesXZ(quat), 1e-6f));
        }

        const EulerCase eulerAnglesZYXQuat[] = {
            {
                osg::Quat(1, 0, 0, 0),
                osg::Vec3f(osg::PIf, 0, 0),
            },
            {
                osg::Quat(0, 1, 0, 0),
                osg::Vec3f(osg::PIf, 0, osg::PIf),
            },
            {
                osg::Quat(0, 0, 1, 0),
                osg::Vec3f(0, 0, osg::PIf),
            },
            {
                osg::Quat(0, 0, 0, 1),
                osg::Vec3f(0, 0, 0),
            },
            {
                osg::Quat(-0.5, -0.5, -0.5, -0.5),
                osg::Vec3f(0, -osg::PI_2f, -osg::PI_2f),
            },
            {
                osg::Quat(0.5, -0.5, -0.5, -0.5),
                osg::Vec3f(osg::PI_2f, 0, -osg::PI_2f),
            },
            {
                osg::Quat(0.5, 0.5, -0.5, -0.5),
                osg::Vec3f(0, osg::PI_2f, -osg::PI_2f),
            },
            {
                osg::Quat(0.5, 0.5, 0.5, -0.5),
                osg::Vec3f(osg::PI_2f, 0, osg::PI_2f),
            },
            {
                osg::Quat(0.5, 0.5, 0.5, 0.5),
                osg::Vec3f(0, -osg::PI_2f, -osg::PI_2f),
            },
            {
                // normalized osg::Quat(0.1, 0.2, 0.3, 0.4)
                osg::Quat(0.18257418583505536, 0.36514837167011072, 0.54772255750516607, 0.73029674334022143),
                osg::Vec3f(0.1973955929279327392578125f, -0.8232119083404541015625f, -1.37340080738067626953125f),
            },
            {
                osg::Quat(-0.18257418583505536, 0.36514837167011072, 0.54772255750516607, 0.73029674334022143),
                osg::Vec3f(0.78539812564849853515625f, -0.339836895465850830078125f, -1.428899288177490234375f),
            },
            {
                osg::Quat(0.18257418583505536, -0.36514837167011072, 0.54772255750516607, 0.73029674334022143),
                osg::Vec3f(-0.78539812564849853515625f, 0.339836895465850830078125f, -1.428899288177490234375f),
            },
            {
                osg::Quat(0.18257418583505536, 0.36514837167011072, -0.54772255750516607, 0.73029674334022143),
                osg::Vec3f(-0.78539812564849853515625f, -0.339836895465850830078125f, 1.428899288177490234375f),
            },
            {
                osg::Quat(0.18257418583505536, 0.36514837167011072, 0.54772255750516607, -0.73029674334022143),
                osg::Vec3f(0.78539812564849853515625f, 0.339836895465850830078125f, 1.428899288177490234375f),
            },
        };

        // Close to y = -pi/2, where x and z are derived from near-zero components of the up vector and
        // only their sum is well determined. Expected values are the float64 evaluation of the input as
        // given. Before the glm migration this case pinned float rounding noise (0.0658620, -pi/2,
        // 0.6470166), which a float implementation reproduced only without FMA contraction.
        const EulerCase eulerAnglesZYXQuatNearGimbal[] = {
            {
                osg::Quat(0.246736, -0.662657, 0.246739, -0.662667),
                osg::Vec3f(0.067926056683063507080078125f, -1.57078218460083007812500f, 0.644952654838562011718750f),
            },
        };

        struct MiscToEulerAnglesZYXQuatTest : TestWithParam<EulerCase>
        {
        };

        TEST_P(MiscToEulerAnglesZYXQuatTest, shouldReturnValueCloseTo)
        {
            const glm::vec3 result = toEulerAnglesZYX(toDoubleQuat(GetParam().first));
            EXPECT_THAT(result, GlmVec3Eq(Misc::Convert::toGlm(GetParam().second), 1e-6f))
                << "toEulerAnglesZYX(" << GetParam().first << ") = " << result;
        }

        // The float overload evaluates the same double-precision decomposition of the rounded input.
        TEST_P(MiscToEulerAnglesZYXQuatTest, floatQuatShouldMatchDoubleQuat)
        {
            const glm::quat quat = toFloatQuat(GetParam().first);
            EXPECT_THAT(toEulerAnglesZYX(quat), GlmVec3Eq(toEulerAnglesZYX(glm::dquat(quat)), 1e-6f));
        }

        TEST_P(MiscToEulerAnglesZYXQuatTest, shouldReproduceForwardAndUpDirections)
        {
            const osg::Quat& quat = GetParam().first;
            const glm::dvec3 forward = glm::normalize(rotate(quat, glm::dvec3(0, 1, 0)));
            const glm::dvec3 up = glm::normalize(rotate(quat, glm::dvec3(0, 0, 1)));
            {
                const auto [actualForward, actualUp] = forwardAndUpFromZYX(toEulerAnglesZYX(toDoubleQuat(quat)));
                expectNear(actualForward, forward, 1e-6);
                expectNear(actualUp, up, 1e-6);
            }
            {
                const auto [actualForward, actualUp] = forwardAndUpFromZYX(toEulerAnglesZYX(toFloatQuat(quat)));
                expectNear(actualForward, forward, 1e-5);
                expectNear(actualUp, up, 1e-5);
            }
        }

        INSTANTIATE_TEST_SUITE_P(FromQuat, MiscToEulerAnglesZYXQuatTest, ValuesIn(eulerAnglesZYXQuat));
        INSTANTIATE_TEST_SUITE_P(
            FromQuatNearGimbal, MiscToEulerAnglesZYXQuatTest, ValuesIn(eulerAnglesZYXQuatNearGimbal));

        struct MiscToEulerAnglesZYXMatrixTest : TestWithParam<EulerCase>
        {
        };

        TEST_P(MiscToEulerAnglesZYXMatrixTest, shouldMatchQuatOverload)
        {
            const glm::quat quat = toFloatQuat(GetParam().first);
            const glm::vec3 expected = toEulerAnglesZYX(quat);
            EXPECT_THAT(toEulerAnglesZYX(glm::mat4_cast(quat)), GlmVec3Eq(expected, 1e-5f));
            // An osg::Matrixf carried over with Misc::Convert::toGlm describes the same rotation.
            EXPECT_THAT(toEulerAnglesZYX(Misc::Convert::toGlm(osg::Matrixf(Misc::Convert::toOsg(quat)))),
                GlmVec3Eq(expected, 1e-5f));
        }

        INSTANTIATE_TEST_SUITE_P(FromQuat, MiscToEulerAnglesZYXMatrixTest, ValuesIn(eulerAnglesZYXQuat));

        TEST(MiscToEulerAnglesZYXForwardUpTest, shouldMatchQuatOverload)
        {
            const glm::quat quat = glm::angleAxis(0.4f, glm::normalize(glm::vec3(1, 2, 3)));
            const glm::vec3 forward = quat * glm::vec3(0, 1, 0);
            const glm::vec3 up = quat * glm::vec3(0, 0, 1);
            EXPECT_THAT(toEulerAnglesZYX(forward, up), GlmVec3Eq(toEulerAnglesZYX(quat), 1e-6f));
        }

        TEST(MiscRotateVec2fTest, shouldRotateCounterclockwise)
        {
            const glm::vec2 result = rotateVec2f(glm::vec2(1, 0), osg::PI_2f);
            EXPECT_NEAR(result.x, 0, 1e-7f);
            EXPECT_NEAR(result.y, 1, 1e-7f);
        }

        TEST(MiscRotateVec2fTest, glmOverloadShouldMatchOsg)
        {
            for (const float angle : { 0.0f, 0.3f, -1.7f, 3.1f, 10.0f })
            {
                const osg::Vec2f expected = rotateVec2f(osg::Vec2f(2.5f, -1.25f), angle);
                const glm::vec2 actual = rotateVec2f(glm::vec2(2.5f, -1.25f), angle);
                EXPECT_EQ(actual.x, expected.x()) << angle;
                EXPECT_EQ(actual.y, expected.y()) << angle;
            }
        }

        TEST(MiscNormalizeAngleTest, shouldWrapToMinusPiPi)
        {
            EXPECT_NEAR(normalizeAngle(0), 0, 1e-12);
            EXPECT_NEAR(normalizeAngle(osg::PI * 3 / 2), -osg::PI / 2, 1e-12);
            EXPECT_NEAR(normalizeAngle(-osg::PI * 3 / 2), osg::PI / 2, 1e-12);
            EXPECT_NEAR(normalizeAngle(osg::PI * 7), -osg::PI, 1e-12);
            EXPECT_NEAR(normalizeAngle(1.0 + 4 * osg::PI), 1.0, 1e-12);
        }

        TEST(MiscGetVectorToLineTest, shouldBePerpendicularOffsetFromLine)
        {
            const glm::vec3 result = getVectorToLine(glm::vec3(0, 5, 3), glm::vec3(-1, 0, 0), glm::vec3(10, 0, 0));
            EXPECT_THAT(result, GlmVec3Eq(glm::vec3(0, 3, -5), 1e-6f));
            EXPECT_FLOAT_EQ(glm::length(result), std::sqrt(34.0f));
        }

        TEST(MiscGetVectorToLineTest, glmOverloadShouldMatchOsg)
        {
            const osg::Vec3f expected
                = getVectorToLine(osg::Vec3f(1, 2, 3), osg::Vec3f(-4, 5, 0.5f), osg::Vec3f(7, -1, 2));
            const glm::vec3 actual = getVectorToLine(glm::vec3(1, 2, 3), glm::vec3(-4, 5, 0.5f), glm::vec3(7, -1, 2));
            EXPECT_THAT(actual, GlmVec3Eq(Misc::Convert::toGlm(expected), 1e-6f));
        }

        TEST(MiscGetVectorToLineTest, zeroLengthLineShouldGiveZeroLikeOsg)
        {
            const glm::vec3 result = getVectorToLine(glm::vec3(1, 2, 3), glm::vec3(4, 4, 4), glm::vec3(4, 4, 4));
            EXPECT_EQ(result, glm::vec3(0));
            EXPECT_EQ(getVectorToLine(osg::Vec3f(1, 2, 3), osg::Vec3f(4, 4, 4), osg::Vec3f(4, 4, 4)), osg::Vec3f());
        }

        TEST(MiscMakeRotationTest, zeroVectorShouldGiveNoRotation)
        {
            const glm::vec3 zero(0);
            const glm::vec3 forward(0, 1, 0);
            const glm::quat identity = glm::identity<glm::quat>();
            EXPECT_EQ(makeRotation(forward, zero), identity);
            EXPECT_EQ(makeRotation(zero, forward), identity);
            EXPECT_EQ(makeRotation(zero, zero), identity);
        }

        TEST(MiscLength2Test, shouldMatchOsgLength2)
        {
            EXPECT_EQ(length2(glm::vec3(1, -2, 3)), osg::Vec3f(1, -2, 3).length2());
            EXPECT_EQ(length2(glm::vec2(3, 4)), 25.0f);
            EXPECT_EQ(length2(glm::dvec3(0.5, 0, -1)), 1.25);
            EXPECT_EQ(length2(glm::ivec2(-3, 4)), 25);
        }

        TEST(MiscDistance2Test, shouldBeSymmetricSquaredDistance)
        {
            const glm::vec3 a(1, 2, 3);
            const glm::vec3 b(4, -2, 3);
            EXPECT_EQ(distance2(a, b), 25.0f);
            EXPECT_EQ(distance2(b, a), 25.0f);
            EXPECT_EQ(distance2(a, a), 0.0f);
            EXPECT_EQ(distance2(a, b), (osg::Vec3f(1, 2, 3) - osg::Vec3f(4, -2, 3)).length2());
        }
    }
}
