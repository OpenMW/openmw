/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2015-2016, 2018, 2020-2021 cc9cii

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
#include "loadregn.hpp"

#include <stdexcept>

#include "reader.hpp"
//#include "writer.hpp"

#include <components/debug/debuglog.hpp>

void ESM4::Region::load(ESM4::Reader& reader)
{
    mId = reader.getFormIdFromHeader();
    mFlags = reader.hdr().record.flags;
    mGameFormat = reader.gameFormat();

    constexpr std::size_t soundSize = sizeof(ESM::FormId32) + sizeof(std::uint32_t) * 2;

    while (reader.getSubRecordHeader())
    {
        const ESM4::SubRecordHeader& subHdr = reader.subRecordHeader();
        switch (subHdr.typeId)
        {
            case ESM::fourCC("EDID"):
                reader.getZString(mEditorId);
                break;
            case ESM::fourCC("RCLR"):
                reader.get(mColour);
                break;
            case ESM::fourCC("WNAM"):
                reader.getFormId(mWorldId);
                break;
            case ESM::fourCC("ICON"):
                reader.getZString(mShader);
                break;
            case ESM::fourCC("RPLI"):
                reader.get(mAreas.emplace_back().mEdgeFalloff);
                break;
            case ESM::fourCC("RPLD"):
            {
                if (subHdr.dataSize % sizeof(RegionPoint) != 0)
                {
                    reader.skipSubRecordData();
                    break;
                }
                if (mAreas.empty())
                {
                    Log(Debug::Warning) << "ESM4::REGN::load - area without falloff " << ESM::printName(subHdr.typeId);
                    mAreas.emplace_back();
                }
                std::vector<RegionPoint>& points = mAreas.back().mPoints;
                points.resize(subHdr.dataSize / sizeof(RegionPoint));
                for (RegionPoint& point : points)
                {
                    reader.get(point.mX);
                    reader.get(point.mY);
                }
                break;
            }
            case ESM::fourCC("RDAT"):
            {
                RegionData data;
                reader.get(data);
                switch (data.mType)
                {
                    case ESM::RegionDataType::Objects:
                        mObjectData = data;
                        break;
                    case ESM::RegionDataType::Weather:
                        mWeatherData = data;
                        break;
                    case ESM::RegionDataType::Map:
                        mMapData = data;
                        break;
                    case ESM::RegionDataType::Landscape:
                        mLandscapeData = data;
                        break;
                    case ESM::RegionDataType::Grass:
                        mGrassData = data;
                        break;
                    case ESM::RegionDataType::Sound:
                        mSoundData = data;
                        break;
                    case ESM::RegionDataType::Imposter:
                        mImposterData = data;
                        break;
                    default:
                        Log(Debug::Warning) << "ESM4::REGN::load - unexpected data type "
                                            << ESM::printName(static_cast<std::uint32_t>(data.mType));
                        break;
                }
                break;
            }
            case ESM::fourCC("RDMP"):
            {
                if (mMapData.mType == ESM::RegionDataType::None)
                {
                    Log(Debug::Warning) << "ESM4::REGN::load - missing map data " << ESM::printName(subHdr.typeId);
                    reader.skipSubRecordData();
                    break;
                }
                reader.getLocalizedString(mMapName);
                break;
            }
            case ESM::fourCC("RDMD"):
                if (mSoundData.mType == ESM::RegionDataType::None)
                {
                    Log(Debug::Warning) << "ESM4::REGN::load - missing sound data " << ESM::printName(subHdr.typeId);
                    reader.skipSubRecordData();
                    break;
                }
                reader.get(mMusicType);
                break;
            case ESM::fourCC("RDMO"):
                if (mSoundData.mType == ESM::RegionDataType::None)
                {
                    Log(Debug::Warning) << "ESM4::REGN::load - missing sound data " << ESM::printName(subHdr.typeId);
                    reader.skipSubRecordData();
                    break;
                }
                reader.getFormId(mMusic);
                break;
            case ESM::fourCC("RDSD"): // TES4, FO3, FNV
            {
                if (mSoundData.mType == ESM::RegionDataType::None)
                {
                    Log(Debug::Warning) << "ESM4::REGN::load - missing sound data " << ESM::printName(subHdr.typeId);
                    reader.skipSubRecordData();
                    break;
                }
                if (subHdr.dataSize % soundSize != 0)
                {
                    reader.skipSubRecordData();
                    break;
                }

                std::size_t numSounds = subHdr.dataSize / soundSize;
                mSounds.reserve(numSounds);
                for (std::size_t i = 0; i < numSounds; ++i)
                {
                    RegionSound& sound = mSounds.emplace_back();
                    reader.getFormId(sound.mSoundId);
                    reader.get(sound.mFlags);
                    std::uint32_t chance = 0;
                    reader.get(chance);
                    sound.mChance = chance / 10000000.f; // seems to be treated as 100%
                }
                break;
            }
            case ESM::fourCC("RDSA"): // TES5, FO4
            {
                if (mSoundData.mType == ESM::RegionDataType::None)
                {
                    Log(Debug::Warning) << "ESM4::REGN::load - missing sound data " << ESM::printName(subHdr.typeId);
                    reader.skipSubRecordData();
                    break;
                }
                if (subHdr.dataSize % soundSize != 0)
                {
                    reader.skipSubRecordData();
                    break;
                }

                std::size_t numSounds = subHdr.dataSize / soundSize;
                mSounds.reserve(numSounds);
                for (std::size_t i = 0; i < numSounds; ++i)
                {
                    RegionSound& sound = mSounds.emplace_back();
                    reader.getFormId(sound.mSoundId);
                    reader.get(sound.mFlags);
                    reader.get(sound.mChance);
                }
                break;
            }
            case ESM::fourCC("RDGS"): // grass data
            case ESM::fourCC("RDWT"): // weather data
            case ESM::fourCC("RDOT"): // object data
            case ESM::fourCC("RDID"): // FNV: imposter formids
            case ESM::fourCC("RDSB"): // FNV: battle media formid
            case ESM::fourCC("RDSI"): // FNV: incidental media formid
            case ESM::fourCC("NVMI"): // TES5 but not in xEdit?
            case ESM::fourCC("ANAM"): // FO4 occlusion accuracy distance?
            case ESM::fourCC("RLDM"): // FO4 LOD display distance multiplier
                reader.skipSubRecordData();
                break;
            default:
                throw std::runtime_error("ESM4::REGN::load - Unknown subrecord " + ESM::printName(subHdr.typeId));
        }
    }
}

// void ESM4::Region::save(ESM4::Writer& writer) const
//{
// }

const ESM4::Region::RegionData* ESM4::Region::getData(ESM::RegionDataType type) const
{
    const RegionData* data = nullptr;
    switch (type)
    {
        case ESM::RegionDataType::Objects:
            data = &mObjectData;
            break;
        case ESM::RegionDataType::Weather:
            data = &mWeatherData;
            break;
        case ESM::RegionDataType::Map:
            data = &mMapData;
            break;
        case ESM::RegionDataType::Landscape:
            data = &mLandscapeData;
            break;
        case ESM::RegionDataType::Grass:
            data = &mGrassData;
            break;
        case ESM::RegionDataType::Sound:
            data = &mSoundData;
            break;
        case ESM::RegionDataType::Imposter:
            data = &mImposterData;
            break;
        default:
            return nullptr;
    }
    return data->mType == type ? data : nullptr;
}

void ESM4::Region::blank() {}
