/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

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
            std::uint8_t mFlags; // 0x01 = not playable, 0x02 = not male, 0x04 = not female, ?? = fixed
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

        enum HeadPartIndexTES4
        {
            TES4_Head = 0,
            TES4_EarMale = 1,
            TES4_EarFemale = 2,
            TES4_Mouth = 3,
            TES4_TeethLower = 4,
            TES4_TeethUpper = 5,
            TES4_Tongue = 6,
            TES4_EyeLeft = 7, // no texture
            TES4_EyeRight = 8, // no texture
            TES4_NumHeadParts = 9
        };

        enum HeadPartIndexFO3 // FO3, FNV
        {
            FO3_Head = 0,
            FO3_Ears = 1,
            FO3_Mouth = 2,
            FO3_TeethLower = 3,
            FO3_TeethUpper = 4,
            FO3_Tongue = 5,
            FO3_EyeLeft = 6,
            FO3_EyeRight = 7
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

        enum TintSlotType // only FO4
        {
            TintSlot_ForeheadMask = 0,
            TintSlot_EyesMask = 1,
            TintSlot_NoseMask = 2,
            TintSlot_EarsMask = 3,
            TintSlot_CheeksMask = 4,
            TintSlot_MouthMask = 5,
            TintSlot_NeckMask = 6,
            TintSlot_LipColor = 7,
            TintSlot_CheekColor = 8,
            TintSlot_Eyeliner = 9,
            TintSlot_EyeSocketUpper = 10,
            TintSlot_EyeSocketLower = 11,
            TintSlot_SkinTone = 12,
            TintSlot_Paint = 13,
            TintSlot_LaughLines = 14,
            TintSlot_CheekColorLower = 15,
            TintSlot_Nose = 16,
            TintSlot_Chin = 17,
            TintSlot_Neck = 18,
            TintSlot_Forehead = 19,
            TintSlot_Dirt = 20,
            TintSlot_Scars = 21,
            TintSlot_FaceDetail = 22,
            TintSlot_Brows = 23,
            TintSlot_Wrinkles = 24,
            TintSlot_Beards = 25,
        };

        enum TintFlags // only FO4
        {
            TintFlag_OnOffOnly = 0x0001,
            TintFlag_ChargenDetail = 0x0002,
            TintFlag_TakesSkinTone = 0x0004,
        };

        enum BlendOperation // only FO4
        {
            Blend_Default = 0,
            Blend_Multiply = 1,
            Blend_Overlay = 2,
            Blend_SoftLight = 3,
            Blend_HardLight = 4,
        };

        enum BodyPartIndexTES4
        {
            TES4_UpperBody = 0,
            TES4_LowerBody = 1,
            TES4_Hands = 2,
            TES4_Feet = 3,
            TES4_Tail = 4,
            TES4_NumBodyParts = 5
        };

        enum BodyPartIndexFO3 // FO3, FNV
        {
            FO3_UpperBody = 0,
            FO3_LeftHand = 1,
            FO3_RightHand = 2,
            FO3_UpperBodyTexture = 3
        };

        struct BodyPart
        {
            std::string mMesh; // can be empty for arms, hands, etc
            std::string mTexture; // can be empty e.g. eye left, eye right
        };

        struct TintPreset // TES5 preset, FO4 template color
        {
            ESM::FormId mColor;
            float mDefaultValue = 0.f; // 0-1, FO4 alpha
            std::uint16_t mIndex = 0; // see Npc::TintLayer::mPreset
            std::uint32_t mBlendOperation = Blend_Default; // FO4
        };

        struct TintLayer // TES5 tint layer, FO4 tint option
        {
            std::uint16_t mIndex = 0; // see Npc::TintLayer::mIndex
            std::uint16_t mType = 0; // TES5 TintMaskType, FO4 TintSlotType
            std::vector<std::string> mTextures; // TES5 one mask
            std::vector<TintPreset> mPresets;
            ESM::FormId mDefaultPreset; // TES5
            float mDefaultValue = 0.f; // FO4
            std::int32_t mGroup = -1; // FO4, index in mTintGroupsMale/Female
            std::string mName; // FO4
            std::uint16_t mFlags = 0; // FO4, see TintFlags
            std::uint32_t mBlendOperation = Blend_Default; // FO4
        };

        struct TintGroup // only FO4
        {
            std::string mName;
            std::uint32_t mCategoryIndex = 0;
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

        std::vector<BodyPart> mHeadParts; // see HeadPartIndex enums
        std::vector<BodyPart> mHeadPartsFemale; // see HeadPartIndexFO3

        std::vector<BodyPart> mBodyPartsMale; // see BodyPartIndex enums
        std::vector<BodyPart> mBodyPartsFemale; // see BodyPartIndex enums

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

        std::uint32_t mNumKeywords = 0;
        std::vector<ESM::FormId> mKeywords;

        ESM::FormId mMorphRace; // TES5, FO4
        std::vector<TintLayer> mTintLayersMale; // TES5, FO4
        std::vector<TintLayer> mTintLayersFemale; // TES5, FO4
        std::vector<TintGroup> mTintGroupsMale; // FO4
        std::vector<TintGroup> mTintGroupsFemale; // FO4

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
