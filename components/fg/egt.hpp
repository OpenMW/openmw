/*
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

  This version was altered from the original source for OpenMW and OSG.
*/
#ifndef OPENMW_COMPONENTS_FG_EGT_H
#define OPENMW_COMPONENTS_FG_EGT_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include <components/files/istreamptr.hpp>

namespace Fg
{
    // A FaceGen EGT file (FREGT003). Texture modes of a statistical face model.
    struct Egt
    {
        struct Mode
        {
            float mScale;
            std::vector<std::int8_t> mValues; // R image, G image, B image
        };

        std::size_t mNumRows = 0;
        std::size_t mNumColumns = 0;
        std::uint32_t mTextureBasisVersion = 0;
        std::vector<Mode> mSymTextureModes; // image starts at top left corner, should be 50
        std::vector<Mode> mAsymTextureModes; // should be 0 (unused)
    };

    // Throws std::runtime_error if the file is malformed or truncated
    Egt readEgt(Files::IStreamPtr&& stream);
}

#endif
