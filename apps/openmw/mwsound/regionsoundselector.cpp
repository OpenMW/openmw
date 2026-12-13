#include "regionsoundselector.hpp"

#include <components/esm3/loadregn.hpp>
#include <components/esm4/loadregn.hpp>
#include <components/fallback/fallback.hpp>
#include <components/misc/rng.hpp>

#include "../mwbase/environment.hpp"
#include "../mwbase/soundmanager.hpp"
#include "../mwworld/esmstore.hpp"

namespace MWSound
{
    RegionSoundSelector::RegionSoundSelector()
        : mMinTimeBetweenSounds(Fallback::Map::getFloat("Weather_Minimum_Time_Between_Environmental_Sounds"))
        , mMaxTimeBetweenSounds(Fallback::Map::getFloat("Weather_Maximum_Time_Between_Environmental_Sounds"))
    {
    }

    ESM::RefId RegionSoundSelector::getNextRandom(float duration, const ESM::RefId& regionName)
    {
        mTimePassed += duration;

        if (mTimePassed < mTimeToNextEnvSound)
            return {};

        const float a = Misc::Rng::rollClosedProbability();
        mTimeToNextEnvSound = mMinTimeBetweenSounds + (mMaxTimeBetweenSounds - mMinTimeBetweenSounds) * a;
        mTimePassed = 0;

        const MWWorld::ESMStore& store = *MWBase::Environment::get().getESMStore();
        const ESM::Region* region = store.get<ESM::Region>().search(regionName);

        if (region != nullptr)
        {
            for (const ESM::Region::SoundRef& sound : region->mSoundList)
            {
                if (Misc::Rng::roll0to99() < sound.mChance)
                    return sound.mSound;
            }
            return {};
        }
        const ESM4::Region* region4 = store.get<ESM4::Region>().search(regionName);

        if (region4 == nullptr)
            return {};

        MWBase::SoundManager& soundManager = *MWBase::Environment::get().getSoundManager();
        for (const ESM4::Region::RegionSound& entry : region4->mSounds)
        {
            if (!soundManager.isESM4SoundAllowed(entry.mSoundId))
                continue;
            // TODO: Account for weather flags and script conditions
            if (!soundManager.isESM4SoundLooping(entry.mSoundId) && Misc::Rng::rollClosedProbability() < entry.mChance)
                return ESM::RefId(entry.mSoundId);
        }
        return {};
    }
}
