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
#include "tri.hpp"

#include <cstdint>
#include <stdexcept>

#include <osg/Vec3s>

#include <components/misc/strings/algorithm.hpp>

#include "stream.hpp"

namespace Fg
{
    Tri readTri(Files::IStreamPtr&& stream)
    {
        Stream tri(std::move(stream));

        if (tri.readFileType() != FileType::Tri)
            throw std::runtime_error("Fg::readTri: not a known TRI file type");

        const std::size_t numVertices = tri.read<std::uint32_t>();
        const std::size_t numTriangles = tri.read<std::uint32_t>();
        const std::size_t numQuads = tri.read<std::uint32_t>();
        const std::size_t numLabelledVertices = tri.read<std::uint32_t>();
        const std::size_t numLabelledSurfacePoints = tri.read<std::uint32_t>();
        const std::size_t numTextureCoordinates = tri.read<std::uint32_t>();
        const std::uint32_t extensionInfo = tri.read<std::uint32_t>();
        const std::size_t numLabelledDiffMorphs = tri.read<std::uint32_t>();
        const std::size_t numLabelledStatMorphs = tri.read<std::uint32_t>();
        const std::size_t numTotalStatMorphVertices = tri.read<std::uint32_t>();

        tri.skip(16); // Reserved

        if (numVertices == 0)
            throw std::runtime_error("Fg::readTri: no vertices");

        if ((extensionInfo & 0x02) != 0) // Manual is ambiguous here, and we don't have a test file
            throw std::runtime_error("Fg::readTri: 16-bit surface point labels are not supported");

        Tri result;
        tri.checkRead(numVertices * sizeof(osg::Vec3f));
        result.mVertices.reserve(numVertices);
        for (std::size_t i = 0; i < numVertices; ++i)
            result.mVertices.push_back(tri.read<osg::Vec3f>());

        std::vector<osg::Vec3f> statMorphVertices;
        tri.checkRead(numTotalStatMorphVertices * sizeof(osg::Vec3f));
        statMorphVertices.reserve(numTotalStatMorphVertices);
        for (std::size_t i = 0; i < numTotalStatMorphVertices; ++i)
            statMorphVertices.push_back(tri.read<osg::Vec3f>());

        // Triangles, quads, labels, and texture coords are unused.
        tri.skip(numTriangles * 3 * sizeof(std::int32_t));
        tri.skip(numQuads * 4 * sizeof(std::int32_t));
        for (std::size_t i = 0; i < numLabelledVertices; ++i)
        {
            tri.skip(sizeof(std::int32_t));
            tri.readString();
        }
        for (std::size_t i = 0; i < numLabelledSurfacePoints; ++i)
        {
            tri.skip(sizeof(std::int32_t) + 3 * sizeof(float));
            tri.readString();
        }
        if ((extensionInfo & 0x01) != 0)
        {
            if (numTextureCoordinates == 0)
                tri.skip(numVertices * 2 * sizeof(float));
            else
                tri.skip(numTextureCoordinates * 2 * sizeof(float)
                    + (numTriangles * 3 + numQuads * 4) * sizeof(std::int32_t));
        }

        for (std::size_t i = 0; i < numLabelledDiffMorphs; ++i)
        {
            Tri::Morph& morph = result.mMorphs.emplace_back();
            morph.mLabel = tri.readString();
            const float scale = tri.read<float>();

            tri.checkRead(numVertices * sizeof(osg::Vec3s));
            morph.mOffsets.reserve(numVertices);
            for (std::size_t v = 0; v < numVertices; ++v)
            {
                const osg::Vec3s offset = tri.read<osg::Vec3s>();
                morph.mOffsets.push_back(osg::Vec3f(offset.x(), offset.y(), offset.z()) * scale);
            }
        }

        std::size_t target = 0;
        for (std::size_t i = 0; i < numLabelledStatMorphs; ++i)
        {
            Tri::Morph& morph = result.mMorphs.emplace_back();
            morph.mLabel = tri.readString();
            morph.mOffsets.resize(numVertices);

            const std::size_t numAffected = tri.read<std::uint32_t>();
            if (numAffected > statMorphVertices.size() - target)
                throw std::runtime_error("Fg::readTri: too many stat morph vertices");

            for (std::size_t j = 0; j < numAffected; ++j, ++target)
            {
                const std::uint32_t index = tri.read<std::uint32_t>();
                if (index >= numVertices)
                    throw std::runtime_error("Fg::readTri: stat morph vertex index out of range");
                morph.mOffsets[index] = statMorphVertices[target] - result.mVertices[index];
            }
        }

        return result;
    }

    const Tri::Morph* Tri::findMorph(std::string_view name) const
    {
        for (const Morph& morph : mMorphs)
            if (Misc::StringUtils::ciEqual(morph.mLabel, name))
                return &morph;
        return nullptr;
    }
}
