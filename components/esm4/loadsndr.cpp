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
#include "loadsndr.hpp"

#include <stdexcept>

#include "reader.hpp"
//#include "writer.hpp"

void ESM4::SoundReference::load(ESM4::Reader& reader)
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
            case ESM::fourCC("CTDA"):
                reader.get(&mTargetCondition, 20);
                reader.get(mTargetCondition.runOn);
                reader.get(mTargetCondition.reference);
                if (mTargetCondition.reference)
                    reader.adjustFormId(mTargetCondition.reference);
                reader.skipSubRecordData(4); // unknown
                break;
            case ESM::fourCC("GNAM"):
                reader.getFormId(mSoundCategory);
                break;
            case ESM::fourCC("SNAM"):
                reader.getFormId(mSoundId);
                break;
            case ESM::fourCC("ONAM"):
                reader.getFormId(mOutputModel);
                break;
            case ESM::fourCC("ANAM"):
            {
                std::string soundFile;
                if (reader.getZString(soundFile))
                    mAlternateSoundFiles.push_back(std::move(soundFile));
                break;
            }
            case ESM::fourCC("LNAM"):
                reader.get(mLoopInfo);
                break;
            case ESM::fourCC("BNAM"):
            {
                if (subHdr.dataSize == 6)
                    reader.get(mData);
                else if (subHdr.dataSize == 4)
                    reader.getFormId(mBaseDescriptor);
                else
                    reader.skipSubRecordData();
                break;
            }
            case ESM::fourCC("CNAM"):
                reader.get(mDescriptorType);
                break;
            case ESM::fourCC("DNAM"):
            {
                ESM::FormId descriptor;
                reader.getFormId(descriptor);
                if (descriptor.mIndex != 0)
                    mDescriptors.push_back(descriptor);
                break;
            }
            case ESM::fourCC("FNAM"):
            {
                switch (mGameFormat)
                {
                    case ESM::GameFormat::TES5:
                    {
                        if (reader.formVersion() < 35 && subHdr.dataSize == 4)
                        {
                            std::uint32_t flags = 0;
                            reader.get(flags);
                            if (flags & 0x10) // legacy form of the loop flag, others unknown
                                mLoopInfo.mLoopType = SNDR_LoopType_Loop;
                        }
                        else
                            reader.skipSubRecordData();
                        break;
                    }
                    case ESM::GameFormat::FO4:
                    {
                        std::string fireRateSoundFile;
                        reader.getZString(fireRateSoundFile); // multiple per record
                        break;
                    }
                    default:
                        reader.skipSubRecordData();
                        break;
                }
                break;
            }
            case ESM::fourCC("CIS1"):
            case ESM::fourCC("CIS2"):
            case ESM::fourCC("INTV"): // FO4
            case ESM::fourCC("ITMC"): // FO4
            case ESM::fourCC("ITME"): // FO4
            case ESM::fourCC("ITMS"): // FO4
            case ESM::fourCC("NNAM"): // FO4
                reader.skipSubRecordData();
                break;
            default:
                throw std::runtime_error("ESM4::SNDR::load - Unknown subrecord " + ESM::printName(subHdr.typeId));
        }
    }
}

// void ESM4::SoundReference::save(ESM4::Writer& writer) const
//{
// }

// void ESM4::SoundReference::blank()
//{
// }
