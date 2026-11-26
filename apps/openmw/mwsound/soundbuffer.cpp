#include "soundbuffer.hpp"

#include "../mwbase/environment.hpp"
#include "../mwworld/esmstore.hpp"

#include <components/debug/debuglog.hpp>
#include <components/esm3/loadsoun.hpp>
#include <components/esm4/loadsndr.hpp>
#include <components/esm4/loadsopm.hpp>
#include <components/esm4/loadsoun.hpp>
#include <components/misc/resourcehelpers.hpp>
#include <components/misc/rng.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/settings/values.hpp>
#include <components/vfs/manager.hpp>
#include <components/vfs/pathutil.hpp>
#include <components/vfs/recursivedirectoryiterator.hpp>

#include "ffmpegdecoder.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace MWSound
{
    namespace
    {
        constexpr VFS::Path::NormalizedView soundDir("sound");
        constexpr VFS::Path::ExtensionView mp3("mp3");
        constexpr VFS::Path::ExtensionView ogg("ogg");
        constexpr VFS::Path::ExtensionView xwm("xwm");

        constexpr VFS::Path::ExtensionView esm4SoundExts[] = { xwm, ogg, mp3 };

        // TODO: Use some kind of per-game default
        constexpr float esm4DefaultMinDistance = 150.f;
        constexpr float esm4DefaultMaxDistance = 2000.f;

        // ESM4 static attenuation is in hundredths of a dB
        float calculateVolumeFromStaticAttenuation(int staticAttenuation)
        {
            return std::pow(10.f, -staticAttenuation / 2000.f);
        }

        std::pair<float, float> calculateESM4Distances(float minDistance, float maxDistance)
        {
            if (maxDistance <= 0)
                return { esm4DefaultMinDistance, esm4DefaultMaxDistance };
            const float min = std::max(minDistance, 1.f);
            return { min, std::max(maxDistance * 0.85f, min) }; // HACK: Remove 0.85f when we have attenuation curves
        }

        VFS::Path::Normalized correctESM4SoundPath(std::string_view file)
        {
            return Misc::ResourceHelpers::correctResourcePath({ { soundDir } }, VFS::Path::toNormalized(file),
                *MWBase::Environment::get().getResourceSystem()->getVFS(), esm4SoundExts);
        }

        // TES4/FO3/FNV sound paths can be folders of variations instead of single files
        VFS::Path::Normalized getESM4SoundPath(std::string_view fileOrFolder)
        {
            if (!fileOrFolder.ends_with("/") && !fileOrFolder.ends_with("\\"))
                return correctESM4SoundPath(fileOrFolder);

            const VFS::Path::Normalized folder = soundDir / VFS::Path::toNormalized(fileOrFolder);
            const VFS::Manager& vfs = *MWBase::Environment::get().getResourceSystem()->getVFS();
            std::vector<VFS::Path::Normalized> variations;
            for (const VFS::Path::Normalized& path :
                vfs.getRecursiveDirectoryIterator(VFS::Path::NormalizedView(folder)))
            {
                if (path.view().find('/', folder.size()) == std::string_view::npos && hasAudioExtension(path))
                    variations.push_back(path);
            }
            if (variations.empty())
                return {};
            return variations[Misc::Rng::rollDice(static_cast<int>(variations.size()))];
        }

        struct AudioParams
        {
            float mAudioDefaultMinDistance;
            float mAudioDefaultMaxDistance;
            float mAudioMinDistanceMult;
            float mAudioMaxDistanceMult;
        };

        AudioParams makeAudioParams(const MWWorld::Store<ESM::GameSetting>& settings)
        {
            AudioParams params;
            params.mAudioDefaultMinDistance = settings.find("fAudioDefaultMinDistance")->mValue.getFloat();
            params.mAudioDefaultMaxDistance = settings.find("fAudioDefaultMaxDistance")->mValue.getFloat();
            params.mAudioMinDistanceMult = settings.find("fAudioMinDistanceMult")->mValue.getFloat();
            params.mAudioMaxDistanceMult = settings.find("fAudioMaxDistanceMult")->mValue.getFloat();
            return params;
        }
    }

    const ESM4::SoundReference* findSoundRefDescriptor(const ESM4::SoundReference& soundRef, int depth)
    {
        if (soundRef.mDescriptorType == ESM4::SNDR_Type_Standard) // Single list of variants
            return soundRef.mAlternateSoundFiles.empty() ? nullptr : &soundRef;

        // Compounds are sets of descriptors that resolve to Standard-types.
        // Each descriptor represents a part of the overall compound sound.
        // It's very rare, but a descriptor can also be another Compound-type.
        if (soundRef.mDescriptorType == ESM4::SNDR_Type_Compound && depth <= 8)
        {
            const auto& store = MWBase::Environment::get().getESMStore()->get<ESM4::SoundReference>();
            for (const ESM::FormId childId : soundRef.mDescriptors)
            {
                // TODO: apply the child's target conditions (CTDA)
                if (const ESM4::SoundReference* child = store.search(childId))
                {
                    // FIXME: We need to play one ref from each child simultaneously. We can't do that
                    // right now, so we just take the first standard-type child we find instead.
                    if (const ESM4::SoundReference* played = findSoundRefDescriptor(*child, depth + 1))
                        return played;
                }
            }
        }
        // TODO: soundRef.mDescriptorType ==  ESM4::SNDR_Type_AutoWeapon
        return nullptr;
    }

    SoundBufferPool::SoundBufferPool(SoundOutput& output)
        : mOutput(&output)
        , mBufferCacheMax(Settings::sound().mBufferCacheMax * 1024 * 1024)
        , mBufferCacheMin(
              std::min(static_cast<std::size_t>(Settings::sound().mBufferCacheMin) * 1024 * 1024, mBufferCacheMax))
    {
    }

    SoundBufferPool::~SoundBufferPool()
    {
        clear();
    }

    SoundBuffer* SoundBufferPool::lookup(const ESM::RefId& soundId) const
    {
        const auto it = mBufferNameMap.find(soundId);
        if (it != mBufferNameMap.end())
        {
            SoundBuffer* sfx = it->second;
            if (sfx->getHandle() != nullptr)
                return sfx;
        }
        return nullptr;
    }

    SoundBuffer* SoundBufferPool::lookup(VFS::Path::NormalizedView fileName) const
    {
        const auto it = mBufferFileNameMap.find(fileName);
        if (it != mBufferFileNameMap.end())
        {
            SoundBuffer* sfx = it->second;
            if (sfx->getHandle() != nullptr)
                return sfx;
        }
        return nullptr;
    }

    SoundBuffer* SoundBufferPool::loadSfx(SoundBuffer* sfx)
    {
        if (sfx->getHandle() != nullptr)
            return sfx;

        auto [handle, size] = mOutput->loadSound(sfx->getResourceName());
        if (handle == nullptr)
            return {};

        sfx->mHandle = handle;

        mBufferCacheSize += size;
        if (mBufferCacheSize > mBufferCacheMax)
        {
            unloadUnused();
            if (!mUnusedBuffers.empty() && mBufferCacheSize > mBufferCacheMax)
                Log(Debug::Warning) << "No unused sound buffers to free, using " << mBufferCacheSize << " bytes!";
        }
        mUnusedBuffers.push_front(sfx);

        return sfx;
    }

    SoundBuffer* SoundBufferPool::load(const ESM::RefId& soundId)
    {
        if (mBufferNameMap.empty())
        {
            const MWWorld::ESMStore* esmstore = MWBase::Environment::get().getESMStore();
            for (const ESM::Sound& sound : esmstore->get<ESM::Sound>())
                insertSound(sound.mId, sound);
            for (const ESM4::Sound& sound : esmstore->get<ESM4::Sound>())
                insertSound(sound.mId, sound);
            for (const ESM4::SoundReference& sound : esmstore->get<ESM4::SoundReference>())
                insertSound(sound.mId, sound);
        }

        SoundBuffer* sfx;
        const auto it = mBufferNameMap.find(soundId);
        if (it != mBufferNameMap.end())
            sfx = it->second;
        else
        {
            const ESM::Sound* sound = MWBase::Environment::get().getESMStore()->get<ESM::Sound>().search(soundId);
            if (sound == nullptr)
                return {};
            sfx = insertSound(soundId, *sound);
        }

        return loadSfx(sfx);
    }

    SoundBuffer* SoundBufferPool::load(VFS::Path::NormalizedView fileName)
    {
        SoundBuffer* sfx;
        const auto it = mBufferFileNameMap.find(fileName);
        if (it != mBufferFileNameMap.end())
            sfx = it->second;
        else
            sfx = insertSound(fileName);

        return loadSfx(sfx);
    }

    void SoundBufferPool::clear()
    {
        for (auto& sfx : mSoundBuffers)
        {
            if (sfx.mHandle)
                mOutput->unloadSound(sfx.mHandle);
            sfx.mHandle = nullptr;
        }

        mBufferFileNameMap.clear();
        mBufferNameMap.clear();
        mUnusedBuffers.clear();
    }

    SoundBuffer* SoundBufferPool::insertSound(VFS::Path::NormalizedView fileName)
    {
        static const AudioParams audioParams
            = makeAudioParams(MWBase::Environment::get().getESMStore()->get<ESM::GameSetting>());

        float volume = 1.f;
        float min = std::max(audioParams.mAudioDefaultMinDistance * audioParams.mAudioMinDistanceMult, 1.f);
        float max = std::max(min, audioParams.mAudioDefaultMaxDistance * audioParams.mAudioMaxDistanceMult);

        min = std::max(min, 1.0f);
        max = std::max(min, max);

        SoundBuffer& sfx = mSoundBuffers.emplace_back(fileName, volume, min, max);

        mBufferFileNameMap.emplace(fileName, &sfx);
        return &sfx;
    }

    SoundBuffer* SoundBufferPool::insertSound(const ESM::RefId& soundId, const ESM::Sound& sound)
    {
        static const AudioParams audioParams
            = makeAudioParams(MWBase::Environment::get().getESMStore()->get<ESM::GameSetting>());

        float volume = static_cast<float>(std::pow(10.0, (sound.mData.mVolume / 255.0 * 3348.0 - 3348.0) / 2000.0));
        float min = sound.mData.mMinRange;
        float max = sound.mData.mMaxRange;
        if (min == 0 && max == 0)
        {
            min = audioParams.mAudioDefaultMinDistance;
            max = audioParams.mAudioDefaultMaxDistance;
        }

        min *= audioParams.mAudioMinDistanceMult;
        max *= audioParams.mAudioMaxDistanceMult;
        min = std::max(min, 1.0f);
        max = std::max(min, max);

        SoundBuffer& sfx = mSoundBuffers.emplace_back(
            Misc::ResourceHelpers::correctSoundPath(VFS::Path::toNormalized(sound.mSound)), volume, min, max);

        mBufferNameMap.emplace(soundId, &sfx);
        return &sfx;
    }

    SoundBuffer* SoundBufferPool::insertSound(const ESM::RefId& soundId, const ESM4::Sound& sound)
    {
        // TES5, FO4
        if (sound.mSoundDescriptor.mIndex != 0)
        {
            const auto& soundRefs = MWBase::Environment::get().getESMStore()->get<ESM4::SoundReference>();
            if (const ESM4::SoundReference* soundRef = soundRefs.search(sound.mSoundDescriptor))
                return insertSound(soundId, *soundRef);
        }

        // TES4, FO3, FNV
        VFS::Path::Normalized path
            = sound.mSoundFileOrFolder.empty() ? VFS::Path::Normalized() : getESM4SoundPath(sound.mSoundFileOrFolder);
        const auto [min, max]
            = calculateESM4Distances(sound.mData.mMinAttenuation * 5.f, sound.mData.mMaxAttenuation * 100.f);

        SoundBuffer& sfx = mSoundBuffers.emplace_back(
            std::move(path), calculateVolumeFromStaticAttenuation(sound.mData.mStaticAttenuation), min, max);

        mBufferNameMap.emplace(soundId, &sfx);
        return &sfx;
    }

    SoundBuffer* SoundBufferPool::insertSound(const ESM::RefId& soundId, const ESM4::SoundReference& sound)
    {
        VFS::Path::Normalized path;
        float volume = 1.f;
        std::pair<float, float> range = calculateESM4Distances(0.f, 0.f);
        if (const ESM4::SoundReference* played = findSoundRefDescriptor(sound))
        {
            const std::vector<std::string>& variations = played->mAlternateSoundFiles;
            path = correctESM4SoundPath(variations[Misc::Rng::rollDice(static_cast<int>(variations.size()))]);
            volume = calculateVolumeFromStaticAttenuation(played->mData.mStaticAttenuation);

            const auto& outputModels = MWBase::Environment::get().getESMStore()->get<ESM4::SoundOutputModel>();
            if (const ESM4::SoundOutputModel* outputModel = outputModels.search(played->mOutputModel))
            {
                volume = calculateVolumeFromStaticAttenuation(
                    outputModel->mStaticAttenuation + played->mData.mStaticAttenuation);
                range = calculateESM4Distances(outputModel->mMinDistance, outputModel->mMaxDistance);
            }
            // TODO: Handle soundrefs without output models in a better way
        }
        SoundBuffer& sfx = mSoundBuffers.emplace_back(std::move(path), volume, range.first, range.second);
        mBufferNameMap.emplace(soundId, &sfx);
        return &sfx;
    }

    void SoundBufferPool::unloadUnused()
    {
        while (!mUnusedBuffers.empty() && mBufferCacheSize > mBufferCacheMin)
        {
            SoundBuffer* const unused = mUnusedBuffers.back();

            mBufferCacheSize -= mOutput->unloadSound(unused->getHandle());
            unused->mHandle = nullptr;

            mUnusedBuffers.pop_back();
        }
    }
}
