#ifndef OPENMW_COMPONENTS_NIFOSG_PATHINTERPOLATOR_HPP
#define OPENMW_COMPONENTS_NIFOSG_PATHINTERPOLATOR_HPP

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <osg/Quat>
#include <osg/Vec3f>

#include <components/nif/controller.hpp>
#include <components/nif/data.hpp>

#include "valueinterpolator.hpp"

namespace NifOsg
{
    class PathInterpolator
    {
    public:
        PathInterpolator() = default;
        explicit PathInterpolator(const Nif::NiPathController& controller);
        explicit PathInterpolator(const Nif::NiPathInterpolator& interpolator);

        bool empty() const { return mPath.empty() || mPercent.empty(); }

        osg::Vec3f getTranslation(float time) const;

        std::optional<osg::Quat> getRotation(float time) const;

    private:
        PathInterpolator(const Nif::NiPosDataPtr& path, const Nif::NiFloatDataPtr& percent, std::uint16_t flags,
            std::uint16_t followAxis, float maxBankAngle);

        bool hasFlag(Nif::NiPathController::Flags flag) const { return (mFlags & flag) != 0; }

        float keepOnPath(float position) const;
        float getPathKeyTime(float time) const;
        osg::Vec3f getDirection(float pathKeyTime) const;
        osg::Vec3f getAwayFromBend(float pathKeyTime, const osg::Vec3f& direction) const;
        float getTurn(float pathKeyTime) const;
        float getSharpestTurn(std::size_t keyCount) const;
        float getBankAngle(float pathKeyTime) const;

        Vec3Interpolator mPath;
        FloatInterpolator mPercent;
        std::uint16_t mFlags = 0;
        std::uint16_t mFollowAxis = 0;
        float mMaxBankAngle = 0.f;
        float mSharpestTurn = 0.f;
        // The path's length up to evenly spaced key times
        std::shared_ptr<const std::vector<float>> mTravelledLengths;
    };
}

#endif
