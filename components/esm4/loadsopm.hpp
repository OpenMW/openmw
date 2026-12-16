#ifndef ESM4_SOPM_H
#define ESM4_SOPM_H

#include <cstdint>
#include <string>

#include <components/esm/defs.hpp>
#include <components/esm/formid.hpp>

namespace ESM4
{
    class Reader;

    enum SoundOutputModelFlags : std::uint8_t // NAM1
    {
        SOPM_Flag_None = 0x00,
        SOPM_Flag_AttenuatesWithDistance = 0x01,
        SOPM_Flag_AllowsRumble = 0x02,
        // below FO4 only
        SOPM_Flag_AppliesDoppler = 0x04,
        SOPM_Flag_AppliesDistanceDelay = 0x08,
        SOPM_Flag_PlayerOutputModel = 0x10,
        SOPM_Flag_TryPlayOnController = 0x20,
        SOPM_Flag_CausesDucking = 0x40,
        SOPM_Flag_AvoidsDucking = 0x80,
    };

    enum SoundOutputModelType : std::uint32_t // MNAM
    {
        SOPM_Type_UsesHRTF = 0, // positional
        SOPM_Type_DefinedSpeakerOutput = 1, // fixed channel mix
    };

    struct SoundOutputModel // TES5, FO4
    {
        ESM::FormId mId; // from the header
        std::uint32_t mFlags; // from the header, see enum type RecordFlag for details

        std::string mEditorId;

        SoundOutputModelFlags mOutputFlags = SOPM_Flag_None;
        SoundOutputModelType mOutputType = SOPM_Type_UsesHRTF;
        std::uint8_t mReverbSendPercent = 0;

        float mMinDistance = 0.f;
        float mMaxDistance = 0.f;
        float mFadeInStart = 0.f;
        float mFadeInEnd = 0.f;

        std::int16_t mStaticAttenuation = 0; // gain = 10^(-VNAM / 2000)

        void load(ESM4::Reader& reader);

        static constexpr ESM::RecNameInts sRecordId = ESM::RecNameInts::REC_SOPM4;
    };
}

#endif // ESM4_SOPM_H
