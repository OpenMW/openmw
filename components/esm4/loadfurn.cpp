/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2016, 2018, 2021 cc9cii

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
#include "loadfurn.hpp"

#include <stdexcept>

#include "common.hpp"
#include "reader.hpp"
//#include "writer.hpp"

void ESM4::Furniture::load(ESM4::Reader& reader)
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
            {
                std::string name;
                reader.getLocalizedString(name);
                // FIXME: subsequent FULL subrecords name object combinations (FO4)
                if (mFullName.empty())
                    mFullName = std::move(name);
                break;
            }
            case ESM::fourCC("MODL"):
                reader.getZString(mModel);
                break;
            case ESM::fourCC("SCRI"):
                reader.getFormId(mScriptId);
                break;
            case ESM::fourCC("MNAM"):
                reader.get(mActiveMarkerFlags);
                break;
            case ESM::fourCC("MODB"):
                reader.get(mBoundRadius);
                break;
            case ESM::fourCC("MODT"): // Model data
            case ESM::fourCC("MODC"):
            case ESM::fourCC("MODS"):
            case ESM::fourCC("MODF"): // Model data end
            case ESM::fourCC("DAMC"): // Destructible
            case ESM::fourCC("DEST"):
            case ESM::fourCC("DMDC"):
            case ESM::fourCC("DMDL"):
            case ESM::fourCC("DMDT"):
            case ESM::fourCC("DMDS"):
            case ESM::fourCC("DSTA"):
            case ESM::fourCC("DSTD"):
            case ESM::fourCC("DSTF"): // Destructible end
            case ESM::fourCC("ENAM"):
            case ESM::fourCC("FNAM"):
            case ESM::fourCC("FNMK"):
            case ESM::fourCC("FNPR"):
            case ESM::fourCC("KNAM"):
            case ESM::fourCC("KSIZ"):
            case ESM::fourCC("KWDA"):
            case ESM::fourCC("NAM0"):
            case ESM::fourCC("OBND"):
            case ESM::fourCC("PNAM"):
            case ESM::fourCC("VMAD"):
            case ESM::fourCC("WBDT"):
            case ESM::fourCC("XMRK"):
            case ESM::fourCC("PRPS"):
            case ESM::fourCC("CTDA"):
            case ESM::fourCC("CIS1"):
            case ESM::fourCC("CIS2"):
            case ESM::fourCC("APPR"): // FO4
            case ESM::fourCC("ATTX"): // FO4
            case ESM::fourCC("CITC"): // FO4
            case ESM::fourCC("CNTO"): // FO4
            case ESM::fourCC("COCT"): // FO4
            case ESM::fourCC("COED"): // FO4
            case ESM::fourCC("FTYP"): // FO4
            case ESM::fourCC("NAM1"): // FO4
            case ESM::fourCC("NTRM"): // FO4
            case ESM::fourCC("NVNM"): // FO4
            case ESM::fourCC("PTRN"): // FO4
            case ESM::fourCC("SNAM"): // FO4
            case ESM::fourCC("WNAM"): // FO4
            case ESM::fourCC("OBTE"): // FO4 object template start
            case ESM::fourCC("OBTF"):
            case ESM::fourCC("OBTS"):
            case ESM::fourCC("STOP"): // FO4 object template end
                reader.skipSubRecordData();
                break;
            default:
                throw std::runtime_error("ESM4::FURN::load - Unknown subrecord " + ESM::printName(subHdr.typeId));
        }
    }
}

// void ESM4::Furniture::save(ESM4::Writer& writer) const
//{
// }

bool ESM4::Furniture::isFlaggedMarker() const
{
    return (mGameFormat == ESM::GameFormat::TES5 || mGameFormat == ESM::GameFormat::FO4)
        && (mFlags & ESM4::Rec_Marker) != 0;
}

// void ESM4::Furniture::blank()
//{
// }
