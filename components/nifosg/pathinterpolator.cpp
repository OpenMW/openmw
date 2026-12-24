#include "pathinterpolator.hpp"

#include <algorithm>
#include <cmath>

#include <osg/Matrixf>

namespace NifOsg
{
    namespace
    {
        constexpr std::size_t sSamplesPerKey = 32;

        std::shared_ptr<const std::vector<float>> measureTravelledLengths(
            const Vec3Interpolator& path, std::size_t keyCount)
        {
            const std::size_t steps = keyCount * sSamplesPerKey;
            auto lengths = std::make_shared<std::vector<float>>();
            lengths->reserve(steps + 1);
            lengths->push_back(0.f);
            osg::Vec3f previous = path.interpKey(0.f);
            for (std::size_t i = 1; i <= steps; ++i)
            {
                const osg::Vec3f current = path.interpKey(static_cast<float>(i) / steps);
                lengths->push_back(lengths->back() + (current - previous).length());
                previous = current;
            }
            return lengths;
        }

        float getKeyTimeAtLength(const std::vector<float>& travelledLengths, float length)
        {
            const auto next = std::upper_bound(travelledLengths.begin(), travelledLengths.end(), length);
            if (next == travelledLengths.begin())
                return 0.f;
            if (next == travelledLengths.end())
                return 1.f;
            const auto previous = next - 1;
            const float step = (previous - travelledLengths.begin()) + (length - *previous) / (*next - *previous);
            return step / (travelledLengths.size() - 1);
        }
    }

    PathInterpolator::PathInterpolator(const Nif::NiPathController& controller)
        : PathInterpolator(controller.mPathData, controller.mPercentData, controller.mPathFlags, controller.mFollowAxis,
            controller.mMaxBankAngle * controller.mBankDirection)
    {
    }

    PathInterpolator::PathInterpolator(const Nif::NiPathInterpolator& interpolator)
        : PathInterpolator(interpolator.mPathData, interpolator.mPercentData, interpolator.mFlags,
            interpolator.mFollowAxis, interpolator.mMaxBankAngle * interpolator.mBankDirection)
    {
    }

    PathInterpolator::PathInterpolator(const Nif::NiPosDataPtr& path, const Nif::NiFloatDataPtr& percent,
        std::uint16_t flags, std::uint16_t followAxis, float maxBankAngle)
        : mFlags(flags)
        , mFollowAxis(followAxis)
        , mMaxBankAngle(maxBankAngle)
    {
        if (path.empty() || percent.empty())
            return;

        mPath = Vec3Interpolator(path->mKeyList);
        mPercent = FloatInterpolator(percent->mKeyList);

        if (mPath.empty())
            return;

        const std::size_t keyCount = path->mKeyList->mKeys.size();
        if (hasFlag(Nif::NiPathController::Flag_ConstVelocity))
            mTravelledLengths = measureTravelledLengths(mPath, keyCount);
        if (hasFlag(Nif::NiPathController::Flag_Bank) && mMaxBankAngle != 0.f)
            mSharpestTurn = getSharpestTurn(keyCount);
    }

    osg::Vec3f PathInterpolator::getTranslation(float time) const
    {
        return mPath.interpKey(getPathKeyTime(time));
    }

    std::optional<osg::Quat> PathInterpolator::getRotation(float time) const
    {
        if (!hasFlag(Nif::NiPathController::Flag_Follow))
            return std::nullopt;

        const float pathKeyTime = getPathKeyTime(time);
        osg::Vec3f forward = getDirection(pathKeyTime);
        if (forward.normalize() == 0.f)
            return std::nullopt;
        const osg::Quat bank(-getBankAngle(pathKeyTime), forward);
        const bool backwards = hasFlag(Nif::NiPathController::Flag_FlipFollowAxis);

        osg::Vec3f side;
        if (hasFlag(Nif::NiPathController::Flag_AllowFlip))
            side = getAwayFromBend(pathKeyTime, forward);
        if (side.normalize() == 0.f)
        {
            side = osg::Vec3f(osg::Z_AXIS) ^ forward;
            if (side.normalize() == 0.f)
                side = backwards ? -osg::Y_AXIS : osg::Y_AXIS;
        }
        side = bank * side;
        if (backwards)
        {
            forward = -forward;
            side = -side;
        }

        osg::Vec3f x, y, z;
        switch (mFollowAxis)
        {
            case 1:
                x = -side;
                y = forward;
                z = x ^ y;
                break;
            case 2:
                y = side;
                z = forward;
                x = y ^ z;
                break;
            default:
                x = forward;
                y = side;
                z = x ^ y;
                break;
        }

        return osg::Matrixf(x.x(), x.y(), x.z(), 0, y.x(), y.y(), y.z(), 0, z.x(), z.y(), z.z(), 0, 0, 0, 0, 1)
            .getRotate();
    }

    float PathInterpolator::keepOnPath(float position) const
    {
        if (hasFlag(Nif::NiPathController::Flag_OpenCurve))
            return std::clamp(position, 0.f, 1.f);
        if (position < 0.f || position > 1.f)
            return position - std::floor(position);
        return position;
    }

    float PathInterpolator::getPathKeyTime(float time) const
    {
        const float percent = keepOnPath(mPercent.interpKey(time));
        if (mTravelledLengths == nullptr)
            return percent;
        return getKeyTimeAtLength(*mTravelledLengths, percent * mTravelledLengths->back());
    }

    osg::Vec3f PathInterpolator::getDirection(float pathKeyTime) const
    {
        constexpr float step = 0.0005f;
        return mPath.interpKey(std::min(pathKeyTime + step, 1.f)) - mPath.interpKey(std::max(pathKeyTime - step, 0.f));
    }

    osg::Vec3f PathInterpolator::getAwayFromBend(float pathKeyTime, const osg::Vec3f& direction) const
    {
        constexpr float step = 0.01f;
        const float middle = std::clamp(pathKeyTime, step, 1.f - step);
        const osg::Vec3f before = mPath.interpKey(middle) - mPath.interpKey(middle - step);
        const osg::Vec3f after = mPath.interpKey(middle + step) - mPath.interpKey(middle);
        const osg::Vec3f change = after - before;
        const osg::Vec3f bend = change - direction * (change * direction);
        constexpr float straight = 1e-4f;
        if (bend.length() <= straight * (before.length() + after.length()))
            return osg::Vec3f();
        return -bend;
    }

    float PathInterpolator::getTurn(float pathKeyTime) const
    {
        constexpr float step = 0.05f;
        osg::Vec3f before = getDirection(keepOnPath(pathKeyTime - step));
        osg::Vec3f after = getDirection(keepOnPath(pathKeyTime + step));
        before.normalize();
        after.normalize();
        return (after - before).length();
    }

    float PathInterpolator::getSharpestTurn(std::size_t keyCount) const
    {
        const std::size_t steps = keyCount * sSamplesPerKey;
        float sharpest = 0.f;
        for (std::size_t i = 0; i <= steps; ++i)
            sharpest = std::max(sharpest, getTurn(static_cast<float>(i) / steps));
        return sharpest;
    }

    float PathInterpolator::getBankAngle(float pathKeyTime) const
    {
        constexpr float straight = 1e-3f;
        if (mSharpestTurn <= straight)
            return 0.f;
        // Bends of any size reach the full angle, and paths lean to the same side in left and right turns
        return mMaxBankAngle * std::min(getTurn(pathKeyTime) / mSharpestTurn, 1.f);
    }
}
