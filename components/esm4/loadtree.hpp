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
#ifndef ESM4_TREE_H
#define ESM4_TREE_H

#include <cstdint>
#include <string>
#include <vector>

#include <components/esm/defs.hpp>
#include <components/esm/formid.hpp>
#include <components/esm/path.hpp>

namespace ESM4
{
    class Reader;
    class Writer;

    struct Tree
    {
        // SpeedTree parameters, TES4/FO3/FNV only
        struct Data
        {
            float mLeafCurvature;
            float mMinLeafAngle;
            float mMaxLeafAngle;
            float mBranchDimming;
            float mLeafDimming;
            std::int32_t mShadowRadius;
            float mRockSpeed;
            float mRustleSpeed;
        };

        ESM::FormId mId; // from the header
        std::uint32_t mFlags; // from the header, see enum type RecordFlag for details

        std::string mEditorId;
        ESM::Path mModel;

        float mBoundRadius = 0.f;

        std::string mLeafTexture;

        // The fields below are TES4/FO3/FNV only, TES5 and FO4 reuse SNAM and CNAM for unrelated data
        std::vector<std::uint32_t> mSpeedTreeSeeds;
        Data mData{};
        float mBillboardWidth = 0.f;
        float mBillboardHeight = 0.f;

        void load(ESM4::Reader& reader);
        // void save(ESM4::Writer& writer) const;

        // void blank();
        static constexpr ESM::RecNameInts sRecordId = ESM::RecNameInts::REC_TREE4;
    };
}

#endif // ESM4_TREE_H
