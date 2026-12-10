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
*/
#ifndef OPENMW_COMPONENTS_FG_CTL_H
#define OPENMW_COMPONENTS_FG_CTL_H

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <components/files/istreamptr.hpp>

namespace Fg
{
    // A FaceGen CTL file (FRCTL001), e.g. si.ctl. Controls, densities, and slider data.
    struct Ctl
    {
        struct LinearControl
        {
            std::vector<float> mCoefficients;
            std::string mLabel;
        };

        struct OffsetLinearControl
        {
            std::vector<float> mCoefficients;
            float mOffset = 0;
        };

        struct RaceGroupControls
        {
            OffsetLinearControl mAgeShape;
            OffsetLinearControl mAgeTexture;
            OffsetLinearControl mGenderShape;
            OffsetLinearControl mGenderTexture;
        };

        enum RaceGroup
        {
            RaceGroup_All,
            RaceGroup_Afro,
            RaceGroup_Asia,
            RaceGroup_Eind,
            RaceGroup_Euro,
            RaceGroup_Count,
        };

        std::uint32_t mGeometryBasisVersion = 0;
        std::uint32_t mTextureBasisVersion = 0;
        std::vector<LinearControl> mSymShapeLinearControls;
        std::vector<LinearControl> mAsymShapeLinearControls;
        std::vector<LinearControl> mSymTextureLinearControls;
        std::vector<LinearControl> mAsymTextureLinearControls;
        std::array<RaceGroupControls, RaceGroup_Count> mRaceGroups;

        // FIXME: add rest of the data in si.ctl
    };

    Ctl readCtl(Files::IStreamPtr&& stream);
}

#endif
