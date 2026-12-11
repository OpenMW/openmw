/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2019-2020 cc9cii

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
#include "egt.hpp"

#include <cstdint>
#include <stdexcept>

#include "stream.hpp"

namespace Fg
{
    Egt readEgt(Files::IStreamPtr&& stream)
    {
        Stream egt(std::move(stream));

        if (egt.readFileType() != FileType::Egt)
            throw std::runtime_error("Fg::readEgt: not a known EGT file type");

        Egt result;
        result.mNumRows = egt.read<std::uint32_t>();
        result.mNumColumns = egt.read<std::uint32_t>();
        const std::size_t numSymTextureModes = egt.read<std::uint32_t>();
        const std::size_t numAsymTextureModes = egt.read<std::uint32_t>();
        result.mTextureBasisVersion = egt.read<std::uint32_t>();

        egt.skip(36); // Reserved

        const std::size_t modeSize = 3 * result.mNumRows * result.mNumColumns; // * sizeof(std::int8_t)
        const auto readModes = [&](std::size_t numModes, std::vector<Egt::Mode>& modes) {
            modes.reserve(numModes);
            for (std::size_t j = 0; j < numModes; ++j)
            {
                Egt::Mode& mode = modes.emplace_back();
                mode.mScale = egt.read<float>();
                // (R image + G image + B image) for each mode j
                egt.readArray(mode.mValues, modeSize);
            }
        };
        egt.checkRead((numSymTextureModes + numAsymTextureModes) * (sizeof(float) + modeSize));
        readModes(numSymTextureModes, result.mSymTextureModes);
        readModes(numAsymTextureModes, result.mAsymTextureModes);

        return result;
    }
}
