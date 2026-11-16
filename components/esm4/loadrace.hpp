/*
  Copyright (C) 2016, 2018-2020 cc9cii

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
#ifndef ESM4_RACE
#define ESM4_RACE

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "actor.hpp" // AttributeValues, BodyTemplate
#include <components/esm/defs.hpp>
#include <components/esm/formid.hpp>
#include <components/esm/gameformat.hpp>
#include <components/esm/path.hpp>

namespace ESM4
{
    class Reader;
    class Writer;

    struct Race
    {
#pragma pack(push, 1)
        struct Data
        {
            std::uint8_t flags; // 0x01 = not playable, 0x02 = not male, 0x04 = not female, ?? = fixed
        };
#pragma pack(pop)

        enum SkillIndex
        {
            Skill_Armorer = 0x0C,
            Skill_Athletics = 0x0D,
            Skill_Blade = 0x0E,
            Skill_Block = 0x0F,
            Skill_Blunt = 0x10,
            Skill_HandToHand = 0x11,
            Skill_HeavyArmor = 0x12,
            Skill_Alchemy = 0x13,
            Skill_Alteration = 0x14,
            Skill_Conjuration = 0x15,
            Skill_Destruction = 0x16,
            Skill_Illusion = 0x17,
            Skill_Mysticism = 0x18,
            Skill_Restoration = 0x19,
            Skill_Acrobatics = 0x1A,
            Skill_LightArmor = 0x1B,
            Skill_Marksman = 0x1C,
            Skill_Mercantile = 0x1D,
            Skill_Security = 0x1E,
            Skill_Sneak = 0x1F,
            Skill_Speechcraft = 0x20,
            Skill_None = 0xFF,
            Skill_Unknown = 0x00
        };

        enum HeadPartIndex // TES4
        {
            Head = 0,
            EarMale = 1,
            EarFemale = 2,
            Mouth = 3,
            TeethLower = 4,
            TeethUpper = 5,
            Tongue = 6,
            EyeLeft = 7, // no texture
            EyeRight = 8, // no texture
            NumHeadParts = 9
        };

        enum RaceFlags // TES5, FO4
        {
            RaceFlag_Playable = 0x00000001,
            RaceFlag_FaceGenHead = 0x00000002,
        };

        enum TintMaskType // only TES5
        {
            TintMask_None = 0,
            TintMask_LipColor = 1,
            TintMask_CheekColor = 2,
            TintMask_Eyeliner = 3,
            TintMask_EyeSocketUpper = 4,
            TintMask_EyeSocketLower = 5,
            TintMask_SkinTone = 6,
            TintMask_Paint = 7,
            TintMask_LaughLines = 8,
            TintMask_CheekColorLower = 9,
            TintMask_Nose = 10,
            TintMask_Chin = 11,
            TintMask_Neck = 12,
            TintMask_Forehead = 13,
            TintMask_Dirt = 14,
        };

        enum BodyPartIndex // TES4
        {
            UpperBody = 0,
            LowerBody = 1,
            Hands = 2,
            Feet = 3,
            Tail = 4,
            NumBodyParts = 5
        };

        struct BodyPart
        {
            std::string mesh; // can be empty for arms, hands, etc
            std::string texture; // can be empty e.g. eye left, eye right
        };

        struct TintPreset // only TES5
        {
            ESM::FormId color;
            float defaultValue = 0.f; // 0-1
            std::uint16_t index = 0; // see Npc::TintLayer::preset
        };

        struct TintLayer // only TES5
        {
            std::uint16_t index = 0; // see Npc::TintLayer::index
            std::string mask; // texture path
            std::uint16_t maskType = TintMask_None;
            ESM::FormId defaultPreset;
            std::vector<TintPreset> presets;
        };

        ESM::FormId mId; // from the header
        std::uint32_t mFlags; // from the header, see enum type RecordFlag for details
        ESM::GameFormat mGameFormat = ESM::GameFormat::Unknown; // assumed per-file from context clues

        std::string mEditorId;
        std::string mFullName;
        std::string mDesc;
        ESM::Path mModelMale; // TES5 skeleton (in TES4 skeleton is found in npc_)
        ESM::Path mModelFemale; // TES5 skeleton (in TES4 skeleton is found in npc_)

        AttributeValues mAttribMale;
        AttributeValues mAttribFemale;
        std::map<SkillIndex, std::uint8_t> mSkillBonus;

        // DATA
        float mHeightMale = 1.0f;
        float mHeightFemale = 1.0f;
        float mWeightMale = 1.0f;
        float mWeightFemale = 1.0f;
        std::uint32_t mRaceFlags = 0;

        std::vector<BodyPart> mHeadParts; // see HeadPartIndex
        std::vector<BodyPart> mHeadPartsFemale; // see HeadPartIndex

        std::vector<BodyPart> mBodyPartsMale; // see BodyPartIndex
        std::vector<BodyPart> mBodyPartsFemale; // see BodyPartIndex

        std::vector<ESM::FormId> mEyeChoices; // texture only
        std::vector<ESM::FormId> mHairChoices; // not for TES5

        float mFaceGenMainClamp;
        float mFaceGenFaceClamp;
        std::vector<float> mSymShapeModeCoefficients; // should be 50
        std::vector<float> mSymShapeModeCoeffFemale; // should be 50
        std::vector<float> mAsymShapeModeCoefficients; // should be 30
        std::vector<float> mAsymShapeModeCoeffFemale; // should be 30
        std::vector<float> mSymTextureModeCoefficients; // should be 50
        std::vector<float> mSymTextureModeCoeffFemale; // should be 50

        std::map<ESM::FormId, std::int32_t> mDisposition; // race adjustments
        std::vector<ESM::FormId> mBonusSpells; // race ability/power
        std::array<ESM::FormId, 2> mVNAM; // don't know what these are; 1 or 2 RACE FormIds
        std::array<ESM::FormId, 2> mDefaultHair; // male/female (HAIR FormId for TES4)

        std::uint32_t mNumKeywords;
        std::vector<ESM::FormId> mKeywords;

        ESM::FormId mMorphRace; // TES5
        std::vector<TintLayer> mTintLayersMale; // TES5
        std::vector<TintLayer> mTintLayersFemale; // TES5

        ESM::FormId mSkin; // TES5
        BodyTemplate mBodyTemplate; // TES5

        // FIXME: there's no fixed order?
        // head, mouth, eyes, brow, hair
        std::vector<ESM::FormId> mHeadPartIdsMale; // TES5
        std::vector<ESM::FormId> mHeadPartIdsFemale; // TES5

        void load(ESM4::Reader& reader);
        // void save(ESM4::Writer& writer) const;

        // void blank();
        static constexpr ESM::RecNameInts sRecordId = ESM::RecNameInts::REC_RACE4;
    };
}

#endif // ESM4_RACE
