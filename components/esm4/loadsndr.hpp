/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2020 cc9cii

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
#ifndef ESM4_SNDR_H
#define ESM4_SNDR_H

#include <cstdint>
#include <string>

#include "script.hpp" // TargetCondition
#include <components/esm/defs.hpp>
#include <components/esm/formid.hpp>
#include <components/esm/gameformat.hpp>

namespace ESM4
{
    class Reader;
    class Writer;

    enum SoundDescriptorType
    {
        SNDR_Type_Standard = 0x1EEF540A, // TES5, FO4
        SNDR_Type_Compound = 0x54651A43, // FO4
        SNDR_Type_AutoWeapon = 0xED157AE3, // FO4
    };

    enum SoundDescriptorLoopType : std::uint8_t
    {
        SNDR_LoopType_None = 0x00,
        SNDR_LoopType_Loop = 0x08,
        SNDR_LoopType_Envelope_Fast = 0x10,
        SNDR_LoopType_Envelope_Slow = 0x20,
    };

#pragma pack(push, 1)
    struct LoopInfo
    {
        std::uint8_t mUnknown = 0;
        SoundDescriptorLoopType mLoopType = SNDR_LoopType_None;
        std::uint8_t mSidechain = 0;
        std::uint8_t mRumble = 0;
    };

    struct SoundInfo
    {
        std::int8_t mFrequencyAdjustment; // %, signed
        std::int8_t mFrequencyVariance; // %
        std::uint8_t mPriority; // default 128
        std::uint8_t mDBVariance;
        std::uint16_t mStaticAttenuation; // divide by 100 to get value in dB
    };
#pragma pack(pop)

    struct SoundReference
    {
        ESM::FormId mId; // from the header
        std::uint32_t mFlags; // from the header, see enum type RecordFlag for details
        ESM::GameFormat mGameFormat = ESM::GameFormat::Unknown; // assumed per-file from context clues

        std::string mEditorId;

        ESM::FormId mSoundCategory; // SNCT
        ESM::FormId mSoundId; // another SNDR
        ESM::FormId mOutputModel; // SOPM
        ESM::FormId mBaseDescriptor; // BNAM

        SoundDescriptorType mDescriptorType = SNDR_Type_Standard;
        std::vector<ESM::FormId> mDescriptors;

        std::vector<std::string> mAlternateSoundFiles;
        LoopInfo mLoopInfo;
        SoundInfo mData{};

        TargetCondition mTargetCondition;

        void load(ESM4::Reader& reader);
        // void save(ESM4::Writer& writer) const;

        // void blank();
        static constexpr ESM::RecNameInts sRecordId = ESM::RecNameInts::REC_SNDR4;
    };
}

#endif // ESM4_SNDR_H
