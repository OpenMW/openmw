/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2016, 2018, 2020 cc9cii

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.

  cc9cii cc9c@iinet.net.au

  Much of the information on the data structures are based on the information
  from Tes4Mod:Mod_File_Format and Tes5Mod:File_Formats but also refined by
  trial & error.  See http://en.uesp.net/wiki for details.

*/
#ifndef ESM4_SOUN_H
#define ESM4_SOUN_H

#include <cstdint>
#include <string>

#include <components/esm/defs.hpp>
#include <components/esm/formid.hpp>
#include <components/esm/gameformat.hpp>

namespace ESM4
{
    class Reader;
    class Writer;

    struct Sound
    {
        enum Flags
        {
            Flag_RandomFreqShift = 0x0001,
            Flag_PlayAtRandom = 0x0002,
            Flag_EnvIgnored = 0x0004,
            Flag_RandomLocation = 0x0008,
            Flag_Loop = 0x0010,
            Flag_MenuSound = 0x0020,
            Flag_2D = 0x0040,
            Flag_360LFE = 0x0080,
            Flag_DialogueSound = 0x0100, // FO3, FNV
            Flag_EnvelopeFast = 0x0200, // FO3, FNV
            Flag_EnvelopeSlow = 0x0400, // FO3, FNV
            Flag_2DRadius = 0x0800, // FO3, FNV
            Flag_MuteWhenSubmerged = 0x1000, // FO3, FNV
            Flag_StartAtRandomPosition = 0x2000, // FNV
        };

#pragma pack(push, 1)
        struct SoundData
        {
            std::uint8_t mMinAttenuation; // min attenuation distance
            std::uint8_t mMaxAttenuation; // max attenuation distance
            std::int8_t mFreqAdjustment; // %, signed
            std::uint8_t mUnknown; // unused
            std::uint32_t mSoundFlags; // TES4 is uint16_t
            std::uint16_t mStaticAttenuation; // divide by 100 to get value in dB
            std::uint8_t mStopTime; // multiply by 1440/256 to get value in minutes
            std::uint8_t mStartTime; // multiply by 1440/256 to get value in minutes
        };

        struct SoundExtra
        {
            std::int16_t mAttenuationPoint1;
            std::int16_t mAttenuationPoint2;
            std::int16_t mAttenuationPoint3;
            std::int16_t mAttenuationPoint4;
            std::int16_t mAttenuationPoint5;
            std::int16_t mReverbAttenuationControl;
            std::int32_t mPriority;
            std::int32_t mX;
            std::int32_t mY;
        };
#pragma pack(pop)

        ESM::FormId mId; // from the header
        std::uint32_t mFlags; // from the header, see enum type RecordFlag for details
        ESM::GameFormat mGameFormat = ESM::GameFormat::Unknown; // assumed per-file from context clues

        std::string mEditorId;

        std::string mSoundFileOrFolder;
        SoundData mData{};
        SoundExtra mExtra{};

        ESM::FormId mSoundDescriptor;

        void load(ESM4::Reader& reader);
        // void save(ESM4::Writer& writer) const;

        bool checkAllowedTimeOfDay(float hour) const;

        // void blank();
        static constexpr ESM::RecNameInts sRecordId = ESM::RecNameInts::REC_SOUN4;
    };
}

#endif // ESM4_SOUN_H
