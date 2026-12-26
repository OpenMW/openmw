#include <components/nif/controller.hpp>
#include <components/nif/data.hpp>
#include <components/nifosg/pathinterpolator.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <vector>

namespace
{
    using Flags = Nif::NiPathController::Flags;

    struct NifOsgPathInterpolatorTest : testing::Test
    {
        Nif::NiPosData mPath;
        Nif::NiFloatData mPercent;
        Nif::NiPathInterpolator mInterpolator;

        NifOsgPathInterpolatorTest()
        {
            mPath.mKeyList = std::make_shared<Nif::Vector3KeyMap>();
            mPath.mKeyList->mInterpolationType = Nif::InterpolationType_Linear;
            mPercent.mKeyList = std::make_shared<Nif::FloatKeyMap>();
            mPercent.mKeyList->mInterpolationType = Nif::InterpolationType_Linear;
            mInterpolator.mPathData = Nif::NiPosDataPtr(&mPath);
            mInterpolator.mPercentData = Nif::NiFloatDataPtr(&mPercent);
            mInterpolator.mFollowAxis = 0;
            setPercent(0.f, 1.f);
        }

        void setPath(const std::vector<osg::Vec3f>& points)
        {
            mPath.mKeyList->mKeys.clear();
            for (std::size_t i = 0; i < points.size(); ++i)
                mPath.mKeyList->mKeys.push_back({ static_cast<float>(i) / (points.size() - 1), { points[i], {}, {} } });
        }

        void setLeftHandCircle(float radius)
        {
            constexpr int segments = 8;
            const float step = std::numbers::pi_v<float> * 2 / segments;
            mPath.mKeyList->mInterpolationType = Nif::InterpolationType_Quadratic;
            mPath.mKeyList->mKeys.clear();
            for (int i = 0; i <= segments; ++i)
            {
                const osg::Vec3f out(std::cos(i * step), std::sin(i * step), 0);
                const osg::Vec3f tangent = osg::Vec3f(-out.y(), out.x(), 0) * (radius * step);
                mPath.mKeyList->mKeys.push_back(
                    { static_cast<float>(i) / segments, { out * radius, tangent, tangent } });
            }
        }

        void setPercent(float start, float stop)
        {
            mPercent.mKeyList->mKeys = { { 0.f, { start, 0.f, 0.f } }, { 1.f, { stop, 0.f, 0.f } } };
        }

        osg::Vec3f getTranslation(int flags, float time)
        {
            mInterpolator.mFlags = static_cast<std::uint16_t>(flags);
            return NifOsg::PathInterpolator(mInterpolator).getTranslation(time);
        }

        osg::Quat getRotation(int flags, std::uint16_t axis, float time = 0.5f)
        {
            mInterpolator.mFlags = static_cast<std::uint16_t>(flags);
            mInterpolator.mFollowAxis = axis;
            return NifOsg::PathInterpolator(mInterpolator).getRotation(time).value();
        }
    };

    void expectNear(const osg::Vec3f& actual, const osg::Vec3f& expected, float tolerance = 1e-3f)
    {
        EXPECT_LE((actual - expected).length(), tolerance)
            << "actual: " << actual.x() << ", " << actual.y() << ", " << actual.z() << "; expected: " << expected.x()
            << ", " << expected.y() << ", " << expected.z();
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldUseKeyTimeWithoutConstantVelocity)
    {
        setPath({ { 0, 0, 0 }, { 10, 0, 0 }, { 100, 0, 0 } });
        expectNear(getTranslation(Flags::Flag_OpenCurve, 0.5f), { 10, 0, 0 });
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldUsePartOfLengthWithConstantVelocity)
    {
        setPath({ { 0, 0, 0 }, { 10, 0, 0 }, { 100, 0, 0 } });
        const int flags = Flags::Flag_OpenCurve | Flags::Flag_ConstVelocity;
        for (float time : { 0.f, 0.05f, 0.25f, 0.5f, 1.f })
            expectNear(getTranslation(flags, time), { 100 * time, 0, 0 }, 0.05f);
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldStopAtEndsOfOpenCurve)
    {
        setPath({ { 0, 0, 0 }, { 10, 0, 0 } });
        setPercent(-0.5f, 1.5f);
        expectNear(getTranslation(Flags::Flag_OpenCurve, 0.f), { 0, 0, 0 });
        expectNear(getTranslation(Flags::Flag_OpenCurve, 1.f), { 10, 0, 0 });
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldGoRoundClosedCurve)
    {
        setPath({ { 0, 0, 0 }, { 10, 0, 0 }, { 10, 10, 0 }, { 0, 10, 0 }, { 0, 0, 0 } });
        setPercent(-0.75f, 1.25f);
        expectNear(getTranslation(0, 0.f), { 10, 0, 0 });
        expectNear(getTranslation(0, 1.f), { 10, 0, 0 });
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldNotRotateWithoutFollow)
    {
        setPath({ { 0, 0, 0 }, { 10, 0, 0 } });
        mInterpolator.mFlags = Flags::Flag_OpenCurve;
        EXPECT_FALSE(NifOsg::PathInterpolator(mInterpolator).getRotation(0.5f).has_value());
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldPointFollowAxisAlongPathAndStayLevel)
    {
        const osg::Vec3f forward(0.6f, 0, 0.8f);
        const osg::Vec3f up(-0.8f, 0, 0.6f);
        const osg::Vec3f left(0, 1, 0);
        setPath({ { 0, 0, 0 }, forward * 10 });
        const int flags = Flags::Flag_OpenCurve | Flags::Flag_Follow;

        const osg::Quat xFollows = getRotation(flags, 0);
        expectNear(xFollows * osg::Vec3f(1, 0, 0), forward);
        expectNear(xFollows * osg::Vec3f(0, 1, 0), left);
        expectNear(xFollows * osg::Vec3f(0, 0, 1), up);

        const osg::Quat yFollows = getRotation(flags, 1);
        expectNear(yFollows * osg::Vec3f(1, 0, 0), -left);
        expectNear(yFollows * osg::Vec3f(0, 1, 0), forward);
        expectNear(yFollows * osg::Vec3f(0, 0, 1), up);

        const osg::Quat zFollows = getRotation(flags, 2);
        expectNear(zFollows * osg::Vec3f(1, 0, 0), -up);
        expectNear(zFollows * osg::Vec3f(0, 1, 0), left);
        expectNear(zFollows * osg::Vec3f(0, 0, 1), forward);
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldPointFlippedFollowAxisBackwardsAndStayUpright)
    {
        setPath({ { 0, 0, 0 }, { 10, 0, 0 } });
        const osg::Quat rotation
            = getRotation(Flags::Flag_OpenCurve | Flags::Flag_Follow | Flags::Flag_FlipFollowAxis, 1);
        expectNear(rotation * osg::Vec3f(0, 1, 0), { -1, 0, 0 });
        expectNear(rotation * osg::Vec3f(0, 0, 1), { 0, 0, 1 });
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldPointSideAwayFromBendWithAllowFlip)
    {
        mPath.mKeyList->mInterpolationType = Nif::InterpolationType_Quadratic;
        const osg::Vec3f start(10, 0, 0);
        const osg::Vec3f stop(-10, 0, 0);
        const osg::Vec3f up(0, 0, 40);
        mPath.mKeyList->mKeys = { { 0.f, { start, up, up } }, { 1.f, { stop, -up, -up } } };
        const osg::Quat rotation = getRotation(Flags::Flag_OpenCurve | Flags::Flag_Follow | Flags::Flag_AllowFlip, 0);
        expectNear(rotation * osg::Vec3f(1, 0, 0), { -1, 0, 0 });
        expectNear(rotation * osg::Vec3f(0, 1, 0), { 0, 0, 1 });
        expectNear(rotation * osg::Vec3f(0, 0, 1), { 0, 1, 0 });
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldTurnSideAroundWithFlippedFollowAxisAndAllowFlip)
    {
        setLeftHandCircle(10);
        const osg::Quat rotation
            = getRotation(Flags::Flag_Follow | Flags::Flag_AllowFlip | Flags::Flag_FlipFollowAxis, 0, 0.25f);
        expectNear(rotation * osg::Vec3f(1, 0, 0), { 1, 0, 0 });
        expectNear(rotation * osg::Vec3f(0, 1, 0), { 0, -1, 0 });
        expectNear(rotation * osg::Vec3f(0, 0, 1), { 0, 0, -1 });
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldStayLevelOnStraightPathWithAllowFlip)
    {
        setPath({ { 0, 0, 0 }, { 10, 0, 0 } });
        const osg::Quat rotation = getRotation(Flags::Flag_OpenCurve | Flags::Flag_Follow | Flags::Flag_AllowFlip, 0);
        expectNear(rotation * osg::Vec3f(0, 0, 1), { 0, 0, 1 });
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldBankByMaximumAngleOnCirclesOfAnySize)
    {
        mInterpolator.mBankDirection = 1;
        mInterpolator.mMaxBankAngle = 0.5f;
        for (const float radius : { 2.f, 300.f })
        {
            setLeftHandCircle(radius);
            for (const float time : { 0.f, 0.25f, 0.6f, 1.f })
            {
                const osg::Quat rotation = getRotation(Flags::Flag_Follow | Flags::Flag_Bank, 0, time);
                const osg::Vec3f left = rotation * osg::Vec3f(0, 1, 0);
                EXPECT_NEAR(left.z(), -std::sin(0.5f), 0.02f) << "radius " << radius << ", time " << time;
            }
        }
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldChooseSideByBankDirection)
    {
        mInterpolator.mBankDirection = -1;
        mInterpolator.mMaxBankAngle = 0.5f;
        setLeftHandCircle(10);
        const osg::Quat rotation = getRotation(Flags::Flag_Follow | Flags::Flag_Bank, 0);
        EXPECT_NEAR((rotation * osg::Vec3f(0, 1, 0)).z(), std::sin(0.5f), 0.02f);
    }

    TEST_F(NifOsgPathInterpolatorTest, shouldNotBankOnStraightPath)
    {
        mInterpolator.mBankDirection = 1;
        mInterpolator.mMaxBankAngle = 0.5f;
        setPath({ { 0, 0, 0 }, { 10, 0, 0 } });
        const osg::Quat rotation = getRotation(Flags::Flag_OpenCurve | Flags::Flag_Follow | Flags::Flag_Bank, 0);
        expectNear(rotation * osg::Vec3f(0, 0, 1), { 0, 0, 1 });
    }
}
