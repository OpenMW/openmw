// Equivalence of the osg math idioms used outside the renderer and the glm forms they are rewritten to.
//
// Each test computes the osg expression and its glm replacement from the same inputs and requires the
// same result. Where glm has no direct counterpart, the Misc helper standing in for it is checked
// against osg here.

#include <components/misc/convert.hpp>
#include <components/misc/glmcompare.hpp>
#include <components/misc/math.hpp>

#include <osg/Matrixf>
#include <osg/Quat>
#include <osg/Vec2f>
#include <osg/Vec2i>
#include <osg/Vec3f>
#include <osg/Vec4f>

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <random>
#include <vector>

namespace
{
    using Misc::Convert::toGlm;
    using Misc::Convert::toOsg;

    constexpr float eps = 1e-5f;

    struct Random
    {
        std::mt19937 mGenerator{ 42 };

        float scalar(float min = -100, float max = 100)
        {
            return std::uniform_real_distribution<float>(min, max)(mGenerator);
        }
        osg::Vec2f vec2() { return { scalar(), scalar() }; }
        osg::Vec3f vec3() { return { scalar(), scalar(), scalar() }; }
        osg::Vec3f unit3()
        {
            osg::Vec3f v;
            do
                v = vec3();
            while (v.length2() < 1e-2f);
            v.normalize();
            return v;
        }
        osg::Quat quat() { return osg::Quat(scalar(-10, 10), unit3()); }
    };

    constexpr int iterations = 200;

    void expectNear(const glm::vec3& actual, const osg::Vec3f& expected, float tolerance = eps)
    {
        EXPECT_NEAR(actual.x, expected.x(), tolerance);
        EXPECT_NEAR(actual.y, expected.y(), tolerance);
        EXPECT_NEAR(actual.z, expected.z(), tolerance);
    }

    // Also passes when both sides are NaN: some osg operations give NaN for degenerate input, and the glm
    // replacement must not differ there either.
    void expectSame(float actual, double expected, float tolerance)
    {
        if (std::isnan(actual) && std::isnan(expected))
            return;
        EXPECT_NEAR(actual, expected, tolerance);
    }

    void expectNear(const glm::quat& actual, const osg::Quat& expected, float tolerance = eps)
    {
        expectSame(actual.x, expected.x(), tolerance);
        expectSame(actual.y, expected.y(), tolerance);
        expectSame(actual.z, expected.z(), tolerance);
        expectSame(actual.w, expected.w(), tolerance);
    }

    // Vectors

    TEST(OsgGlmEquivalence, vectorProductIsDot)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Vec3f a = random.vec3(), b = random.vec3();
            EXPECT_FLOAT_EQ(glm::dot(toGlm(a), toGlm(b)), a * b);
            const osg::Vec2f c = random.vec2(), d = random.vec2();
            EXPECT_FLOAT_EQ(glm::dot(toGlm(c), toGlm(d)), c * d);
        }
    }

    TEST(OsgGlmEquivalence, caretIsCross)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Vec3f a = random.vec3(), b = random.vec3();
            expectNear(glm::cross(toGlm(a), toGlm(b)), a ^ b, 1e-2f);
        }
    }

    TEST(OsgGlmEquivalence, componentMultiplyIsVectorProduct)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Vec3f a = random.vec3(), b = random.vec3();
            EXPECT_EQ(toGlm(a) * toGlm(b), toGlm(osg::componentMultiply(a, b)));
        }
    }

    TEST(OsgGlmEquivalence, lengthIsGlmLengthNotMemberLength)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Vec3f a = random.vec3();
            EXPECT_FLOAT_EQ(glm::length(toGlm(a)), a.length());
            const osg::Vec2f b = random.vec2();
            EXPECT_FLOAT_EQ(glm::length(toGlm(b)), b.length());
        }
        // The member length() of a glm vector is its component count: the reason no call site may keep it.
        static_assert(glm::vec3::length() == 3);
    }

    TEST(OsgGlmEquivalence, length2)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Vec3f a = random.vec3();
            EXPECT_FLOAT_EQ(Misc::length2(toGlm(a)), a.length2());
            const osg::Vec2f b = random.vec2();
            EXPECT_FLOAT_EQ(Misc::length2(toGlm(b)), b.length2());
        }
    }

    TEST(OsgGlmEquivalence, normalizeInPlaceMatchesOsgNormalizeExactly)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            osg::Vec3f o = random.vec3();
            glm::vec3 g = toGlm(o);
            const float osgLength = o.normalize();
            const float glmLength = Misc::normalizeInPlace(g);
            EXPECT_EQ(glmLength, osgLength);
            EXPECT_EQ(g, toGlm(o));

            osg::Vec2f o2 = random.vec2();
            glm::vec2 g2 = toGlm(o2);
            EXPECT_EQ(Misc::normalizeInPlace(g2), o2.normalize());
            EXPECT_EQ(g2, toGlm(o2));
        }
    }

    TEST(OsgGlmEquivalence, normalizeInPlaceLeavesZeroVectorUnchanged)
    {
        osg::Vec3f o;
        glm::vec3 g(0);
        EXPECT_EQ(Misc::normalizeInPlace(g), o.normalize());
        EXPECT_EQ(g, toGlm(o));
        EXPECT_EQ(g, glm::vec3(0));
    }

    TEST(OsgGlmEquivalence, intVectorsCompareLexicographically)
    {
        // std::map<osg::Vec2i, ...> orders by x, then y; the glm replacement must keep that order.
        const std::vector<osg::Vec2i> points{ { 1, 2 }, { 0, 5 }, { 1, -1 }, { -3, 7 }, { 0, 0 } };
        std::map<osg::Vec2i, int> osgOrder;
        std::map<glm::ivec2, int> glmOrder;
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            osgOrder.emplace(points[i], static_cast<int>(i));
            glmOrder.emplace(toGlm(points[i]), static_cast<int>(i));
        }
        std::vector<int> osgSequence, glmSequence;
        for (const auto& [key, value] : osgOrder)
            osgSequence.push_back(value);
        for (const auto& [key, value] : glmOrder)
            glmSequence.push_back(value);
        EXPECT_EQ(glmSequence, osgSequence);
    }

    TEST(OsgGlmEquivalence, floatVectorsHaveTheSameRelationalOperators)
    {
        // Few distinct values, so that components are often equal.
        const std::array<float, 3> values{ -1.5f, 0.f, 2.f };
        std::vector<osg::Vec3f> vectors;
        for (float x : values)
            for (float y : values)
                for (float z : values)
                    vectors.emplace_back(x, y, z);
        for (const osg::Vec3f& a : vectors)
        {
            for (const osg::Vec3f& b : vectors)
            {
                EXPECT_EQ(toGlm(a) < toGlm(b), a < b);
                EXPECT_EQ(toGlm(a) > toGlm(b), b < a);
                EXPECT_EQ(toGlm(a) <= toGlm(b), !(b < a));
                EXPECT_EQ(toGlm(a) >= toGlm(b), !(a < b));
            }
        }
    }

    // Quaternions

    TEST(OsgGlmEquivalence, quatComponentConstructorTakesWFirst)
    {
        const osg::Quat o(0.1, 0.2, 0.3, 0.9);
        const glm::quat g(0.9f, 0.1f, 0.2f, 0.3f);
        // osg::Quat stores doubles, so only float rounding separates them.
        expectNear(g, o, 1e-7f);
    }

    TEST(OsgGlmEquivalence, quatAngleAxisIsAngleAxis)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const float angle = random.scalar(-10, 10);
            const osg::Vec3f axis = random.unit3();
            expectNear(glm::angleAxis(angle, toGlm(axis)), osg::Quat(angle, axis));
        }
    }

    TEST(OsgGlmEquivalence, quatThreeAxisConstructorComposesInReverse)
    {
        // osg::Quat(a1, ax1, a2, ax2, a3, ax3) == Quat(a1, ax1) * Quat(a2, ax2) * Quat(a3, ax3) in osg order.
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const float a1 = random.scalar(-4, 4), a2 = random.scalar(-4, 4), a3 = random.scalar(-4, 4);
            const osg::Quat o(a1, -osg::X_AXIS, a2, -osg::Y_AXIS, a3, -osg::Z_AXIS);
            const glm::quat g = glm::angleAxis(a3, glm::vec3(0, 0, -1)) * glm::angleAxis(a2, glm::vec3(0, -1, 0))
                * glm::angleAxis(a1, glm::vec3(-1, 0, 0));
            expectNear(g, o);
        }
    }

    TEST(OsgGlmEquivalence, quatProductOrderIsReversed)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Quat a = random.quat(), b = random.quat();
            const osg::Vec3f v = random.vec3();
            expectNear(toGlm(b) * toGlm(a), a * b);
            expectNear((toGlm(b) * toGlm(a)) * toGlm(v), (a * b) * v, 1e-3f);
        }
    }

    TEST(OsgGlmEquivalence, quatTimesVectorRotates)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Quat q = random.quat();
            const osg::Vec3f v = random.vec3();
            expectNear(toGlm(q) * toGlm(v), q * v, 1e-3f);
        }
    }

    TEST(OsgGlmEquivalence, quatInverseAndConjugate)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Quat q = random.quat();
            expectNear(glm::inverse(toGlm(q)), q.inverse());
            expectNear(glm::conjugate(toGlm(q)), q.conj());
        }
    }

    TEST(OsgGlmEquivalence, makeRotationMatchesOsgMakeRotate)
    {
        Random random;
        std::vector<std::pair<osg::Vec3f, osg::Vec3f>> cases{
            { { 0, 1, 0 }, { 0, 1, 0 } },
            { { 0, 1, 0 }, { 0, -1, 0 } },
            { { 1, 0, 0 }, { -1, 0, 0 } },
            { { 0, 0, 1 }, { 0, 0, -1 } },
            { { 0, 1, 0 }, { 0, 0, 5 } },
            { { 0, 1, 0 }, { 0, 0, 0 } },
            { { 3, 4, 0 }, { -3, -4, 0 } },
        };
        for (int i = 0; i < iterations; ++i)
            cases.emplace_back(random.vec3(), random.vec3());
        for (const auto& [from, to] : cases)
        {
            osg::Quat o;
            o.makeRotate(from, to);
            expectNear(Misc::makeRotation(toGlm(from), toGlm(to)), o);
        }
    }

    TEST(OsgGlmEquivalence, slerpMatchesOsgSlerp)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Quat a = random.quat(), b = random.quat();
            const float t = random.scalar(0, 1);
            osg::Quat o;
            o.slerp(t, a, b);
            expectNear(glm::slerp(toGlm(a), toGlm(b), t), o, 1e-4f);
        }
        // Nearly identical rotations: both fall back to linear interpolation.
        const osg::Quat a(0.1, osg::Vec3f(0, 0, 1));
        const osg::Quat b(0.1 + 1e-4, osg::Vec3f(0, 0, 1));
        osg::Quat o;
        o.slerp(0.5, a, b);
        expectNear(glm::slerp(toGlm(a), toGlm(b), 0.5f), o, 1e-6f);
    }

    // Matrices. osg multiplies row vectors (v * M) and glm column vectors (M * v); the memory images match.

    TEST(OsgGlmEquivalence, matrixTimesPointIsMatrixTimesHomogeneousPoint)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Matrixf m = osg::Matrixf::rotate(random.quat()) * osg::Matrixf::translate(random.vec3());
            const osg::Vec3f v = random.vec3();
            expectNear(glm::vec3(toGlm(m) * glm::vec4(toGlm(v), 1)), v * m, 1e-3f);
        }
    }

    TEST(OsgGlmEquivalence, matrixProductOrderIsReversed)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Matrixf a = osg::Matrixf::rotate(random.quat()) * osg::Matrixf::translate(random.vec3());
            const osg::Matrixf b = osg::Matrixf::rotate(random.quat()) * osg::Matrixf::translate(random.vec3());
            const glm::mat4 expected = toGlm(a * b);
            const glm::mat4 actual = toGlm(b) * toGlm(a);
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    EXPECT_NEAR(actual[c][r], expected[c][r], 1e-3f);
        }
    }

    TEST(OsgGlmEquivalence, matrixElementAccessKeepsIndices)
    {
        osg::Vec3f axis(1, 2, 3);
        axis.normalize();
        const osg::Matrixf m = osg::Matrixf::rotate(osg::Quat(0.3, axis)) * osg::Matrixf::translate(4, 5, 6);
        const glm::mat4 g = toGlm(m);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                EXPECT_EQ(g[i][j], m(i, j));
    }

    TEST(OsgGlmEquivalence, matrixFactories)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Vec3f v = random.vec3();
            const osg::Quat q = random.quat();
            EXPECT_EQ(glm::translate(glm::mat4(1), toGlm(v)), toGlm(osg::Matrixf::translate(v)));
            const glm::mat4 rotation = glm::mat4_cast(toGlm(q));
            const glm::mat4 osgRotation = toGlm(osg::Matrixf::rotate(q));
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    EXPECT_NEAR(rotation[c][r], osgRotation[c][r], 1e-6f);
            EXPECT_EQ(glm::scale(glm::mat4(1), toGlm(v)), toGlm(osg::Matrixf::scale(v)));
        }
        EXPECT_EQ(glm::mat4(1), toGlm(osg::Matrixf::identity()));
    }

    TEST(OsgGlmEquivalence, matrixTranslation)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            osg::Matrixf m = osg::Matrixf::rotate(random.quat()) * osg::Matrixf::translate(random.vec3());
            glm::mat4 g = toGlm(m);
            expectNear(glm::vec3(g[3]), m.getTrans(), 0);
            const osg::Vec3f t = random.vec3();
            m.setTrans(t);
            g[3] = glm::vec4(toGlm(t), g[3].w);
            EXPECT_EQ(g, toGlm(m));
        }
    }

    TEST(OsgGlmEquivalence, matrixInverse)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Matrixf m = osg::Matrixf::rotate(random.quat()) * osg::Matrixf::translate(random.vec3());
            const glm::mat4 actual = glm::inverse(toGlm(m));
            const glm::mat4 expected = toGlm(osg::Matrixf::inverse(m));
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    EXPECT_NEAR(actual[c][r], expected[c][r], 1e-3f);
        }
    }

    // Building a rotation from basis vectors placed as osg rows, then taking its quaternion.
    TEST(OsgGlmEquivalence, quatFromBasisRows)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const osg::Quat q = random.quat();
            const osg::Vec3f right = q * osg::Vec3f(1, 0, 0), dir = q * osg::Vec3f(0, 1, 0),
                             up = q * osg::Vec3f(0, 0, 1);
            // clang-format off
            const osg::Matrixf m(
                right.x(), right.y(), right.z(), 0,
                dir.x(), dir.y(), dir.z(), 0,
                up.x(), up.y(), up.z(), 0,
                0, 0, 0, 1);
            // clang-format on
            osg::Quat o;
            o.set(m);
            const glm::quat g = glm::quat_cast(glm::mat3(toGlm(right), toGlm(dir), toGlm(up)));
            // q and -q are the same rotation; compare the rotations.
            const float sign = glm::dot(g, toGlm(o)) < 0 ? -1.0f : 1.0f;
            expectNear(g * sign, o, 1e-4f);
        }
    }

    // Rotating a vector with a matrix built by makeRotate(angle, axis) in osg's row-vector convention.
    TEST(OsgGlmEquivalence, matrixMakeRotateAppliedToRowVector)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const float angle = random.scalar(-10, 10);
            const float distance = random.scalar(0, 1000);
            osg::Matrixf rotation;
            rotation.makeRotate(angle, osg::Vec3f(0, 0, 1));
            expectNear(glm::angleAxis(angle, glm::vec3(0, 0, 1)) * glm::vec3(distance, 0, 0),
                osg::Vec3f(distance, 0, 0) * rotation, 1e-2f);
        }
    }

    // Scalars

    TEST(OsgGlmEquivalence, scalarFunctions)
    {
        Random random;
        for (int i = 0; i < iterations; ++i)
        {
            const float x = random.scalar();
            EXPECT_FLOAT_EQ(glm::radians(x), osg::DegreesToRadians(x));
            EXPECT_FLOAT_EQ(glm::degrees(x), osg::RadiansToDegrees(x));
            EXPECT_EQ(Misc::square(x), osg::square(x));
            EXPECT_EQ(Misc::sign(x), osg::sign(x));
        }
        EXPECT_EQ(Misc::sign(0.0f), osg::sign(0.0f));
        EXPECT_EQ(Misc::sign(-0.0f), osg::sign(-0.0f));
        EXPECT_EQ(glm::pi<float>(), osg::PIf);
        EXPECT_EQ(glm::half_pi<float>(), osg::PI_2f);
        EXPECT_EQ(glm::pi<double>(), osg::PI);
        EXPECT_EQ(glm::half_pi<double>(), osg::PI_2);
        EXPECT_EQ(glm::quarter_pi<double>(), osg::PI_4);
    }

    TEST(OsgGlmEquivalence, axes)
    {
        EXPECT_EQ(glm::vec3(1, 0, 0), toGlm(osg::X_AXIS));
        EXPECT_EQ(glm::vec3(0, 1, 0), toGlm(osg::Y_AXIS));
        EXPECT_EQ(glm::vec3(0, 0, 1), toGlm(osg::Z_AXIS));
    }
}
