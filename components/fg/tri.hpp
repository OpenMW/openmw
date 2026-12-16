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
#ifndef OPENMW_COMPONENTS_FG_TRI_H
#define OPENMW_COMPONENTS_FG_TRI_H

#include <string>
#include <string_view>
#include <vector>

#include <osg/Vec3f>

#include <components/files/istreamptr.hpp>

namespace Fg
{
    // A FaceGen TRI file (FRTRI003). Base vertices and named morphs.
    struct Tri
    {
        struct Morph
        {
            std::string mLabel;
            std::vector<osg::Vec3f> mOffsets; // one per base vertex
        };

        std::vector<osg::Vec3f> mVertices;

        // Diff morphs and stat morphs converted to offsets
        std::vector<Morph> mMorphs;

        const Morph* findMorph(std::string_view name) const;
    };

    Tri readTri(Files::IStreamPtr&& stream);
}

#endif
