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
*/
#ifndef OPENMW_COMPONENTS_FG_SHAPE_H
#define OPENMW_COMPONENTS_FG_SHAPE_H

#include <vector>

#include <osg/Array>

#include "ctl.hpp"

namespace Fg
{
    struct Egm;

    // Returns combined race and NPC coefficients.
    std::vector<float> addCoefficients(const std::vector<float>& race, const std::vector<float>& npc);

    // Returns the age of a face from its symmetric shape coefficients.
    float getAge(const Ctl& ctl, const std::vector<float>& symCoefficients,
        const Ctl::RaceGroup race = Ctl::RaceGroup::RaceGroup_All);

    // Applies morph modes of the EGM to the head mesh's base vertices.
    bool morphVertices(osg::Vec3Array& vertices, const Egm& egm, const std::vector<float>& symCoefficients,
        const std::vector<float>& asymCoefficients);
}

#endif
