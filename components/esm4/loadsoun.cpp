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
#include "loadsoun.hpp"

#include <stdexcept>

#include "reader.hpp"
//#include "writer.hpp"

void ESM4::Sound::load(ESM4::Reader& reader)
{
    mId = reader.getFormIdFromHeader();
    mFlags = reader.hdr().record.flags;
    mGameFormat = reader.gameFormat();

    while (reader.getSubRecordHeader())
    {
        const ESM4::SubRecordHeader& subHdr = reader.subRecordHeader();
        switch (subHdr.typeId)
        {
            case ESM::fourCC("EDID"):
                reader.getZString(mEditorId);
                break;
            case ESM::fourCC("FNAM"):
                reader.getZString(mSoundFileOrFolder);
                break;
            case ESM::fourCC("SNDX"):
                reader.get(mData);
                break;
            case ESM::fourCC("SNDD"):
                if (subHdr.dataSize == 8)
                    reader.get(&mData, 8);
                else if (subHdr.dataSize == 12)
                    reader.get(mData);
                else if (subHdr.dataSize == 36)
                {
                    reader.get(mData);
                    reader.get(mExtra);
                }
                else
                    reader.skipSubRecordData();
                break;
            case ESM::fourCC("SDSC"): // TES5, FO4
                reader.getFormId(mSoundDescriptor);
                break;
            case ESM::fourCC("OBND"): // FO3, FNV, TES5, FO4
            case ESM::fourCC("ANAM"): // FO3, FNV
            case ESM::fourCC("GNAM"): // FO3, FNV
            case ESM::fourCC("HNAM"): // FO3, FNV
            case ESM::fourCC("RNAM"): // FNV
            case ESM::fourCC("REPT"): // FO4
                reader.skipSubRecordData();
                break;
            default:
                throw std::runtime_error("ESM4::SOUN::load - Unknown subrecord " + ESM::printName(subHdr.typeId));
        }
    }
    if (mGameFormat == ESM::GameFormat::TES4)
        mData.mSoundFlags &= 0xFFFF; // TES4 is uint16_t
}

// void ESM4::Sound::save(ESM4::Writer& writer) const
//{
// }

bool ESM4::Sound::checkAllowedTimeOfDay(float hour) const
{
    const int start = mData.mStartTime;
    const int stop = mData.mStopTime;
    const int timeSlot = static_cast<int>(hour * 256.f / 24.f);

    if (start == stop)
        return true;
    if (start < stop)
        return timeSlot >= start && timeSlot <= stop;
    return timeSlot >= start || timeSlot <= stop;
}

// void ESM4::Sound::blank()
//{
// }
