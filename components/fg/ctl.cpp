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
#include "ctl.hpp"

#include <cstdint>
#include <stdexcept>

#include "stream.hpp"

namespace Fg
{
    Ctl readCtl(Files::IStreamPtr&& stream)
    {
        Stream ctl(std::move(stream));

        if (ctl.readFileType() != FileType::Ctl)
            throw std::runtime_error("Fg::readCtl: not a known CTL file type");

        Ctl result;
        result.mGeometryBasisVersion = ctl.read<std::uint32_t>(); // FIXME: assert that it is the same as EGM
        result.mTextureBasisVersion = ctl.read<std::uint32_t>(); // FIXME: assert that it is the same as EGT
        const std::size_t numSymMorphModes = ctl.read<std::uint32_t>();
        const std::size_t numAsymMorphModes = ctl.read<std::uint32_t>();
        const std::size_t numSymTextureModes = ctl.read<std::uint32_t>();
        const std::size_t numAsymTextureModes = ctl.read<std::uint32_t>();

        // The named sliders: coefficients, then a label without a null terminator
        const auto readLinearControls = [&](std::size_t numModes, std::vector<Ctl::LinearControl>& controls) {
            const std::size_t numControls = ctl.read<std::uint32_t>();
            for (std::size_t i = 0; i < numControls; ++i)
            {
                Ctl::LinearControl& control = controls.emplace_back();
                ctl.readArray(control.mCoefficients, numModes);
                std::vector<char> label;
                ctl.readArray(label, ctl.read<std::uint32_t>());
                control.mLabel.assign(label.begin(), label.end());
            }
        };
        readLinearControls(numSymMorphModes, result.mSymShapeLinearControls);
        readLinearControls(numAsymMorphModes, result.mAsymShapeLinearControls);
        readLinearControls(numSymTextureModes, result.mSymTextureLinearControls);
        readLinearControls(numAsymTextureModes, result.mAsymTextureLinearControls);

        const auto readOffsetLinearControl = [&](std::size_t numModes, Ctl::OffsetLinearControl& control) {
            ctl.readArray(control.mCoefficients, numModes);
            control.mOffset = ctl.read<float>();
        };
        // The age and gender controls for all races come first, then those of each race group
        for (Ctl::RaceGroupControls& group : result.mRaceGroups)
        {
            readOffsetLinearControl(numSymMorphModes, group.mAgeShape);
            readOffsetLinearControl(numSymTextureModes, group.mAgeTexture);
            readOffsetLinearControl(numSymMorphModes, group.mGenderShape);
            readOffsetLinearControl(numSymTextureModes, group.mGenderTexture);
        }
        // TODO: remainder of si.ctl, race morphing offset linear controls, density
        //       distribution for each race group, etc
        return result;
    }
}
