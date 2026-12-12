/*
  Copyright (C) 2015-2016, 2018, 2020 cc9cii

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
#ifndef ESM4_REGN_H
#define ESM4_REGN_H

#include <cstdint>
#include <string>
#include <vector>

#include <components/esm/defs.hpp>
#include <components/esm/formid.hpp>
#include <components/esm/gameformat.hpp>

#include "cellcommon.hpp"

namespace ESM4
{
    class Reader;
    class Writer;

    enum RegionDataType : std::uint32_t
    {
        RDAT_None = 0x00,
        RDAT_Objects = 0x02,
        RDAT_Weather = 0x03,
        RDAT_Map = 0x04,
        RDAT_Landscape = 0x05,
        RDAT_Grass = 0x06,
        RDAT_Sound = 0x07,
        RDAT_Imposter = 0x08
    };

    struct Region
    {
        enum RegionDataOverride : std::uint8_t
        {
            RDAT_NoOverride = 0x00,
            RDAT_Override = 0x01
        };

        enum RegionSoundFlags
        {
            RDSD_Pleasant = 0x01,
            RDSD_Cloudy = 0x02,
            RDSD_Rainy = 0x04,
            RDSD_Snowy = 0x08
        };

        struct RegionData
        {
            RegionDataType mType = RDAT_None;
            RegionDataOverride mFlag = RDAT_NoOverride;
            std::uint8_t mPriority = 0;
            std::uint16_t mUnknown = 0;
        };

        struct RegionPoint
        {
            float mX;
            float mY;
        };

        // FIXME: Purpose still unclear. Map names use the areas, but not sounds?
        struct RegionArea
        {
            std::uint32_t mEdgeFalloff = 0;
            std::vector<RegionPoint> mPoints;
        };

        struct RegionSound
        {
            ESM::FormId mSoundId;
            std::uint32_t mFlags = 0;
            float mChance = 0.f;
        };

        ESM::FormId mId; // from the header
        std::uint32_t mFlags; // from the header, see enum type RecordFlag for details
        ESM::GameFormat mGameFormat = ESM::GameFormat::Unknown; // assumed per-file from context clues

        std::string mEditorId;
        std::uint32_t mColour = 0; // RGBA
        ESM::FormId mWorldId; // worldspace formid

        std::string mShader; //?? ICON
        std::string mMapName;

        std::vector<RegionArea> mAreas;

        RegionData mObjectData;
        RegionData mWeatherData;
        RegionData mMapData;
        RegionData mLandscapeData;
        RegionData mGrassData;
        RegionData mImposterData;

        RegionData mSoundData;
        std::vector<RegionSound> mSounds;

        ESM::FormId mMusic; // FO3/FNV/TES5/FO4
        MusicType mMusicType = MusicType::MusicType_Default; // TES4/FO3/FNV

        void load(ESM4::Reader& reader);
        // void save(ESM4::Writer& writer) const;

        const RegionData* getData(RegionDataType type) const;

        void blank();
        static constexpr ESM::RecNameInts sRecordId = ESM::RecNameInts::REC_REGN4;
    };
}

#endif // ESM4_REGN_H
