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

  Based on the cryptic notes on https://facegen.com/dl/sdk/doc/manual/indepth.html
  and https://facegen.com/dl/sdk/doc/manual/fileformats.html.
*/
#include "shape.hpp"

#include <algorithm>

#include "egm.hpp"

namespace Fg
{
    std::vector<float> addCoefficients(const std::vector<float>& race, const std::vector<float>& npc)
    {
        std::vector<float> sum(std::max(race.size(), npc.size()));
        for (std::size_t j = 0; j < race.size(); ++j)
            sum[j] += race[j];
        for (std::size_t j = 0; j < npc.size(); ++j)
            sum[j] += npc[j];
        return sum;
    }

    float getAge(const Ctl& ctl, const std::vector<float>& symCoefficients, const Ctl::RaceGroup race)
    {
        const Ctl::OffsetLinearControl& control = ctl.mRaceGroups[race].mAgeShape;
        float age = control.mOffset;
        for (std::size_t j = 0; j < std::min(control.mCoefficients.size(), symCoefficients.size()); ++j)
            age += control.mCoefficients[j] * symCoefficients[j];
        return age;
    }

    bool morphVertices(osg::Vec3Array& vertices, const Egm& egm, const std::vector<float>& symCoefficients,
        const std::vector<float>& asymCoefficients)
    {
        // NOTE: EGM files have "Stat Morph Vertices" of the TRI file after the base vertices.
        //       The base vertices of the NIF correspond to the TRI's, in the same order, though
        //       not always at exactly the same positions.
        if (vertices.size() > egm.mNumVertices)
            return false;

        const auto addModes = [&](const std::vector<std::vector<osg::Vec3f>>& modes, const std::vector<float>& coeffs) {
            for (std::size_t j = 0; j < std::min(modes.size(), coeffs.size()); ++j)
                for (std::size_t v = 0; v < vertices.size(); ++v)
                    vertices[v] += modes[j][v] * coeffs[j];
        };
        addModes(egm.mSymMorphModes, symCoefficients);
        addModes(egm.mAsymMorphModes, asymCoefficients);

        // FIXME: update normals, tangents and bitangents?

        vertices.dirty();
        return true;
    }
}
