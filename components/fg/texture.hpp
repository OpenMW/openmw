/*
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

  This version was altered from the original source for OpenMW and OSG.
*/
#ifndef OPENMW_COMPONENTS_FG_TEXTURE_H
#define OPENMW_COMPONENTS_FG_TEXTURE_H

#include <string>
#include <string_view>
#include <vector>

#include <components/vfs/pathutil.hpp>

#include <osg/Image>
#include <osg/Vec3f>
#include <osg/ref_ptr>

namespace Fg
{
    struct Egt;

    // Returns an 8-bit RGBA copy of the image
    osg::ref_ptr<osg::Image> decodeImage(const osg::Image& image);

    // Returns the age-based detail texture of a head texture
    std::string getDetailTexture(VFS::Path::NormalizedView texture, float age, bool isFemale);

    // Returns an EGT's texture modes added to the given texture
    osg::ref_ptr<osg::Image> addTextureModes(
        const osg::Image& texture, const Egt& egt, const std::vector<float>& coefficients);

    // Returns the average colour offset of an EGT's texture modes
    osg::Vec3f getMeanOffset(const Egt& egt, const std::vector<float>& coefficients);

    // Returns the texture with the offset added to every pixel
    osg::ref_ptr<osg::Image> addOffset(const osg::Image& texture, const osg::Vec3f& offset);

    // Returns the texture modulated by the given detail texture
    osg::ref_ptr<osg::Image> multiplyDetail(const osg::Image& texture, const osg::Image& detail);
}

#endif
