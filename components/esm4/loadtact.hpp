/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2019, 2020 cc9cii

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
#ifndef ESM4_TACT_H
#define ESM4_TACT_H

#include <cstdint>
#include <string>

#include <components/esm/defs.hpp>
#include <components/esm/formid.hpp>
#include <components/esm/path.hpp>

namespace ESM4
{
    class Reader;
    class Writer;

    enum TalkingActivatorFlags
    {
        TACT_OnLocalMap = 0x00000200,
        TACT_QuestItem = 0x00000400,
        TACT_NoVoiceFilter = 0x00002000,
        TACT_RandomAnimStart = 0x00010000,
        TACT_RadioStation = 0x00020000,
        TACT_NonProxy = 0x10000000, // only valid if Radio Station
        TACT_ContBroadcast = 0x40000000 // only valid if Radio Station
    };

    struct TalkingActivator
    {
        ESM::FormId mId; // from the header
        std::uint32_t mFlags; // from the header, see above for details

        std::string mEditorId;
        std::string mFullName;

        ESM::Path mModel;

        ESM::FormId mScriptId;
        ESM::FormId mVoiceType; // VTYP
        ESM::FormId mLoopSound; // SOUN
        ESM::FormId mRadioTemplate; // SOUN

        void load(ESM4::Reader& reader);
        // void save(ESM4::Writer& writer) const;

        // void blank();
        static constexpr ESM::RecNameInts sRecordId = ESM::RecNameInts::REC_TACT4;
    };
}

#endif // ESM4_TACT_H
