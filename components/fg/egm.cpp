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

  Based on the cryptic notes on https://facegen.com/dl/sdk/doc/manual/indepth.html
  and https://facegen.com/dl/sdk/doc/manual/fileformats.html.
*/
#include "egm.hpp"

#include <cstdint>
#include <stdexcept>

#include "stream.hpp"

namespace Fg
{
    Egm readEgm(Files::IStreamPtr&& stream)
    {
        Stream egm(std::move(stream));

        if (egm.readFileType() != FileType::Egm)
            throw std::runtime_error("Fg::readEgm: not a known EGM file type");

        Egm result;
        result.mNumVertices = egm.read<std::uint32_t>();
        const std::size_t numSymMorphModes = egm.read<std::uint32_t>();
        const std::size_t numAsymMorphModes = egm.read<std::uint32_t>();
        result.mGeometryBasisVersion = egm.read<std::uint32_t>();

        egm.skip(40); // Reserved

        const auto readModes = [&](std::size_t numModes, std::vector<std::vector<osg::Vec3f>>& modes) {
            for (std::size_t j = 0; j < numModes; ++j)
            {
                const float scale = egm.read<float>();
                std::vector<std::int16_t> values;
                egm.readArray(values, 3 * result.mNumVertices);
                std::vector<osg::Vec3f>& mode = modes.emplace_back();
                for (std::size_t v = 0; v < result.mNumVertices; ++v)
                    mode.push_back(osg::Vec3f(values[3 * v], values[3 * v + 1], values[3 * v + 2]) * scale);
            }
        };
        readModes(numSymMorphModes, result.mSymMorphModes);
        readModes(numAsymMorphModes, result.mAsymMorphModes);

        return result;
    }
}
