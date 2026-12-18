/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2016, 2018 cc9cii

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
#include "loadtree.hpp"

#include <stdexcept>

#include <components/esm/gameformat.hpp>

#include "reader.hpp"
//#include "writer.hpp"

void ESM4::Tree::load(ESM4::Reader& reader)
{
    mId = reader.getFormIdFromHeader();
    mFlags = reader.hdr().record.flags;
    const ESM::GameFormat gameFormat = reader.gameFormat();
    const bool usesSpeedTree = gameFormat == ESM::GameFormat::TES4 || gameFormat == ESM::GameFormat::FO3
        || gameFormat == ESM::GameFormat::FNV;

    while (reader.getSubRecordHeader())
    {
        const ESM4::SubRecordHeader& subHdr = reader.subRecordHeader();
        switch (subHdr.typeId)
        {
            case ESM::fourCC("EDID"):
                reader.getZString(mEditorId);
                break;
            case ESM::fourCC("MODL"):
                reader.getZString(mModel);
                break;
            case ESM::fourCC("ICON"):
                reader.getZString(mLeafTexture);
                break;
            case ESM::fourCC("MODB"):
                reader.get(mBoundRadius);
                break;
            case ESM::fourCC("SNAM"):
                if (usesSpeedTree)
                {
                    mSpeedTreeSeeds.resize(subHdr.dataSize / sizeof(std::uint32_t));
                    for (std::uint32_t& seed : mSpeedTreeSeeds)
                        reader.get(seed);
                    reader.skipSubRecordData(subHdr.dataSize % sizeof(std::uint32_t));
                }
                else
                    reader.skipSubRecordData();
                break;
            case ESM::fourCC("CNAM"):
                if (usesSpeedTree)
                    reader.get(mData);
                else
                    reader.skipSubRecordData();
                break;
            case ESM::fourCC("BNAM"):
                reader.get(mBillboardWidth);
                reader.get(mBillboardHeight);
                break;
            case ESM::fourCC("MODT"): // Model data
            case ESM::fourCC("MODC"):
            case ESM::fourCC("MODS"):
            case ESM::fourCC("MODF"): // Model data end
            case ESM::fourCC("FULL"):
            case ESM::fourCC("OBND"):
            case ESM::fourCC("PFIG"):
            case ESM::fourCC("PFPC"):
            case ESM::fourCC("VMAD"):
                reader.skipSubRecordData();
                break;
            default:
                throw std::runtime_error("ESM4::TREE::load - Unknown subrecord " + ESM::printName(subHdr.typeId));
        }
    }
}

// void ESM4::Tree::save(ESM4::Writer& writer) const
//{
// }

// void ESM4::Tree::blank()
//{
// }
