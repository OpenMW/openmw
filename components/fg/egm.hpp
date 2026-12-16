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
#ifndef OPENMW_COMPONENTS_FG_EGM_H
#define OPENMW_COMPONENTS_FG_EGM_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include <osg/Vec3f>

#include <components/files/istreamptr.hpp>

namespace Fg
{
    // A FaceGen EGM file (FREGM002). Morph modes of a statistical face model.
    struct Egm
    {
        std::size_t mNumVertices = 0;
        std::uint32_t mGeometryBasisVersion = 0;
        std::vector<std::vector<osg::Vec3f>> mSymMorphModes; // Should be 50
        std::vector<std::vector<osg::Vec3f>> mAsymMorphModes; // Should be 30
    };

    // Throws std::runtime_error if the file is malformed or truncated
    Egm readEgm(Files::IStreamPtr&& stream);
}

#endif
