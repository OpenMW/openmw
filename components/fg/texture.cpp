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

  Based on the cryptic notes on https://facegen.com/dl/sdk/doc/manual/indepth.html
  and https://facegen.com/dl/sdk/doc/manual/fileformats.html.

  This version was altered from the original source for OpenMW and OSG.
*/
#include "texture.hpp"

#include <algorithm>
#include <format>

#include "egt.hpp"

namespace Fg
{
    namespace
    {
        bool isRgba8(const osg::Image& image)
        {
            return image.getPixelFormat() == GL_RGBA && image.getDataType() == GL_UNSIGNED_BYTE;
        }

        osg::ref_ptr<osg::Image> makeImage(int width, int height, osg::Image::Origin origin)
        {
            osg::ref_ptr<osg::Image> image = new osg::Image;
            image->allocateImage(width, height, 1, GL_RGBA, GL_UNSIGNED_BYTE);
            image->setOrigin(origin);
            return image;
        }

        // Bilinear, with x and y in pixels
        template <class T, class Pixel>
        T sample(Pixel pixel, int width, int height, float x, float y)
        {
            x = std::clamp(x, 0.f, width - 1.f);
            y = std::clamp(y, 0.f, height - 1.f);
            const int x0 = static_cast<int>(x);
            const int y0 = static_cast<int>(y);
            const int x1 = std::min(x0 + 1, width - 1);
            const int y1 = std::min(y0 + 1, height - 1);
            const float fx = x - x0;
            const float fy = y - y0;
            return (pixel(x0, y0) * (1 - fx) + pixel(x1, y0) * fx) * (1 - fy)
                + (pixel(x0, y1) * (1 - fx) + pixel(x1, y1) * fx) * fy;
        }

        // With u and v from 0 to 1 over the image's pixels in memory order
        osg::Vec4f sampleImage(const osg::Image& image, float u, float v)
        {
            const auto pixel = [&](int s, int t) {
                const unsigned char* p = image.data(s, t);
                return osg::Vec4f(p[0], p[1], p[2], p[3]);
            };
            return sample<osg::Vec4f>(pixel, image.s(), image.t(), u * image.s() - 0.5f, v * image.t() - 0.5f);
        }

        void setPixel(osg::Image& image, int s, int t, const osg::Vec3f& color, float alpha)
        {
            unsigned char* p = image.data(s, t);
            for (int c = 0; c < 3; ++c)
                p[c] = static_cast<unsigned char>(std::clamp(color[c], 0.f, 255.f));
            p[3] = static_cast<unsigned char>(alpha);
        }

        // The sum of an EGT's texture modes per pixel
        std::vector<osg::Vec3f> getOffsets(const Egt& egt, const std::vector<float>& coefficients)
        {
            const std::size_t size = egt.mNumRows * egt.mNumColumns;
            std::vector<osg::Vec3f> offsets(size);
            for (std::size_t j = 0; j < std::min(egt.mSymTextureModes.size(), coefficients.size()); ++j)
            {
                const Egt::Mode& mode = egt.mSymTextureModes[j];
                const float weight = coefficients[j] * mode.mScale;
                for (std::size_t i = 0; i < size; ++i)
                    offsets[i]
                        += osg::Vec3f(mode.mValues[i], mode.mValues[size + i], mode.mValues[2 * size + i]) * weight;
            }
            return offsets;
        }
    }

    osg::ref_ptr<osg::Image> decodeImage(const osg::Image& image)
    {
        osg::ref_ptr<osg::Image> decoded = makeImage(image.s(), image.t(), image.getOrigin());
        for (int t = 0; t < image.t(); ++t)
            for (int s = 0; s < image.s(); ++s)
                decoded->setColor(image.getColor(s, t), s, t);
        return decoded;
    }

    // FIXME: not sure if we're meant to interpolate the textures or simply pick the bottom one
    // TODO: choose the closest one instead?   i.e. if age is 56 choose 60 rather than 50
    std::string getDetailTexture(VFS::Path::NormalizedView texture, float age, bool isFemale)
    {
        if (texture.extension().empty())
            return {};

        // The textures are for ages 10 to 60. NecromancerMaleHighElf4 has an age of 8.7744 in the construction set.
        const int decade = static_cast<int>(std::clamp(age, 10.f, 60.f)) / 10;
        const std::string_view path = texture.value();
        return std::format(
            "{}{}{}0.dds", path.substr(0, path.size() - texture.extension().size() - 1), isFemale ? 'f' : 'm', decade);
    }

    osg::ref_ptr<osg::Image> addTextureModes(
        const osg::Image& texture, const Egt& egt, const std::vector<float>& coefficients)
    {
        if (!isRgba8(texture) || egt.mNumRows == 0 || egt.mNumColumns == 0)
            return nullptr;

        const std::vector<osg::Vec3f> offsets = getOffsets(egt, coefficients);
        const int columns = static_cast<int>(egt.mNumColumns);
        const int rows = static_cast<int>(egt.mNumRows);
        const auto offset = [&](int x, int y) { return offsets[y * columns + x]; };

        const int width = std::max(texture.s(), columns);
        const int height = std::max(texture.t(), rows);
        osg::ref_ptr<osg::Image> result = makeImage(width, height, texture.getOrigin());
        // NOTE: the EGT images start at the bottom left, the texture usually at the top left
        const bool fromTop = texture.getOrigin() == osg::Image::TOP_LEFT;
        for (int t = 0; t < height; ++t)
        {
            const float v = (t + 0.5f) / height;
            const float y = (fromTop ? 1 - v : v) * rows - 0.5f;
            for (int s = 0; s < width; ++s)
            {
                const float u = (s + 0.5f) / width;
                const osg::Vec4f color = sampleImage(texture, u, v);
                const osg::Vec3f morph = sample<osg::Vec3f>(offset, columns, rows, u * columns - 0.5f, y);
                setPixel(*result, s, t, osg::Vec3f(color.x(), color.y(), color.z()) + morph, color.w());
            }
        }
        return result;
    }

    osg::Vec3f getMeanOffset(const Egt& egt, const std::vector<float>& coefficients)
    {
        const std::vector<osg::Vec3f> offsets = getOffsets(egt, coefficients);
        osg::Vec3f sum;
        for (const osg::Vec3f& offset : offsets)
            sum += offset;
        return offsets.empty() ? sum : sum / static_cast<float>(offsets.size());
    }

    osg::ref_ptr<osg::Image> addOffset(const osg::Image& texture, const osg::Vec3f& offset)
    {
        if (!isRgba8(texture))
            return nullptr;

        osg::ref_ptr<osg::Image> result = makeImage(texture.s(), texture.t(), texture.getOrigin());
        for (int t = 0; t < texture.t(); ++t)
        {
            for (int s = 0; s < texture.s(); ++s)
            {
                const unsigned char* p = texture.data(s, t);
                setPixel(*result, s, t, osg::Vec3f(p[0], p[1], p[2]) + offset, p[3]);
            }
        }
        return result;
    }

    osg::ref_ptr<osg::Image> multiplyDetail(const osg::Image& texture, const osg::Image& detail)
    {
        if (!isRgba8(texture) || !isRgba8(detail))
            return nullptr;

        // The detail texture can be finer than the texture, e.g. 256x256 against 128x128 in Oblivion
        const int width = std::max(texture.s(), detail.s());
        const int height = std::max(texture.t(), detail.t());
        osg::ref_ptr<osg::Image> result = makeImage(width, height, texture.getOrigin());
        for (int t = 0; t < height; ++t)
        {
            const float v = (t + 0.5f) / height;
            for (int s = 0; s < width; ++s)
            {
                const float u = (s + 0.5f) / width;
                const osg::Vec4f color = sampleImage(texture, u, v);
                const osg::Vec4f modulation = sampleImage(detail, u, v) / 64;
                setPixel(*result, s, t,
                    osg::Vec3f(color.x() * modulation.x(), color.y() * modulation.y(), color.z() * modulation.z()),
                    color.w());
            }
        }
        return result;
    }
}
