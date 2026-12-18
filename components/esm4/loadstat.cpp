/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2015-2016, 2018 cc9cii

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
#include "loadstat.hpp"

#include <stdexcept>

#include "common.hpp"
#include "reader.hpp"
// #include "writer.hpp"

void ESM4::Static::load(ESM4::Reader& reader)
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
            case ESM::fourCC("FULL"):
                reader.getLocalizedString(mFullName);
                break;
            case ESM::fourCC("MODL"):
                reader.getZString(mModel);
                break;
            case ESM::fourCC("MODB"):
                reader.get(mBoundRadius);
                break;
            case ESM::fourCC("MODT"):
            {
                // version is only availabe in TES5 (seems to be 27 or 28?)
                // if (format == ESM::GameFormat::TES5)
                // std::cout << "STAT MODT ver: " << std::hex << reader.hdr().record.version << std::endl;

                // for TES4 these are just a sequence of bytes
                mMODT.resize(subHdr.dataSize / sizeof(std::uint8_t));
                for (std::vector<std::uint8_t>::iterator it = mMODT.begin(); it != mMODT.end(); ++it)
                {
                    reader.get(*it);
#if 0
                    std::string padding;
                    padding.insert(0, reader.stackSize()*2, ' ');
                    std::cout << padding  << "MODT: " << std::hex << *it << std::endl;
#endif
                }
                break;
            }
            case ESM::fourCC("MNAM"):
            {
                constexpr std::size_t pathSize = 260;
                if (subHdr.dataSize != mLOD.size() * pathSize)
                {
                    reader.skipSubRecordData();
                    break;
                }
                for (std::string& level : mLOD)
                {
                    level.resize(pathSize);
                    reader.get(level.data(), pathSize);
                    size_t end = level.find('\0');
                    if (end != std::string::npos)
                        level.erase(end);
                }
                break;
            }
            case ESM::fourCC("MODC"): // More model data
            case ESM::fourCC("MODS"):
            case ESM::fourCC("MODF"): // Model data end
            case ESM::fourCC("OBND"):
            case ESM::fourCC("DNAM"):
            case ESM::fourCC("BRUS"): // FNV
            case ESM::fourCC("RNAM"): // FNV
            case ESM::fourCC("FTYP"): // FO4
            case ESM::fourCC("NVNM"): // FO4
            case ESM::fourCC("PRPS"): // FO4
            case ESM::fourCC("PTRN"): // FO4
            case ESM::fourCC("VMAD"): // FO4
                reader.skipSubRecordData();
                break;
            default:
                throw std::runtime_error("ESM4::STAT::load - Unknown subrecord " + ESM::printName(subHdr.typeId));
        }
    }
}

// void ESM4::Static::save(ESM4::Writer& writer) const
//{
// }

bool ESM4::Static::isFlaggedHasDistantLOD() const
{
    return (mFlags & ESM4::Rec_HasDistantLOD) != 0;
}

bool ESM4::Static::isFlaggedMarker() const
{
    return (mGameFormat == ESM::GameFormat::TES5 || mGameFormat == ESM::GameFormat::FO4)
        && (mFlags & ESM4::Rec_Marker) != 0;
}

// void ESM4::Static::blank()
//{
// }
