#include <components/fg/egt.hpp>
#include <components/fg/texture.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace Fg
{
    namespace
    {
        Egt makeEgt(int bottomRed = 10, int topRed = -10)
        {
            Egt egt;
            egt.mNumRows = 2;
            egt.mNumColumns = 1;
            const auto value = [](int v) { return static_cast<std::int8_t>(v); };
            egt.mSymTextureModes = { { 1.f, { value(bottomRed), value(topRed), 0, 0, 0, 0 } } };
            return egt;
        }

        osg::ref_ptr<osg::Image> makeTexture(GLenum pixelFormat = GL_RGBA)
        {
            osg::ref_ptr<osg::Image> texture = new osg::Image;
            texture->allocateImage(1, 2, 1, pixelFormat, GL_UNSIGNED_BYTE);
            texture->setOrigin(osg::Image::TOP_LEFT);
            std::fill_n(texture->data(), texture->getTotalSizeInBytes(), 100);
            return texture;
        }

        TEST(FgTextureTest, shouldAddTextureModesFromTheBottomUp)
        {
            const osg::ref_ptr<osg::Image> morphed = addTextureModes(*makeTexture(), makeEgt(), { 1 });
            ASSERT_NE(morphed, nullptr);
            EXPECT_EQ(morphed->data(0, 0)[0], 90); // top
            EXPECT_EQ(morphed->data(0, 1)[0], 110); // bottom
            EXPECT_EQ(morphed->data(0, 1)[1], 100);
            EXPECT_EQ(morphed->data(0, 1)[3], 100);
        }

        TEST(FgTextureTest, shouldModulateByTheDetailTexture)
        {
            const osg::ref_ptr<osg::Image> detail = makeTexture();
            std::fill_n(detail->data(), detail->getTotalSizeInBytes(), 32);
            const osg::ref_ptr<osg::Image> morphed = addTextureModes(*makeTexture(), makeEgt(), { 1 });
            const osg::ref_ptr<osg::Image> result = multiplyDetail(*morphed, *detail);
            ASSERT_NE(result, nullptr);
            EXPECT_EQ(result->data(0, 0)[0], 45);
            EXPECT_EQ(result->data(0, 1)[1], 50);
            EXPECT_EQ(result->data(0, 1)[3], 100);
        }

        TEST(FgTextureTest, shouldNameTheDetailTextureByAgeAndGender)
        {
            EXPECT_EQ(
                getDetailTexture(VFS::Path::NormalizedView("textures/characters/imperial/headhuman.dds"), 45.f, false),
                "textures/characters/imperial/headhumanm40.dds");
            EXPECT_EQ(getDetailTexture(VFS::Path::NormalizedView("headhuman.dds"), 8.7744f, true), "headhumanf10.dds");
            EXPECT_EQ(getDetailTexture(VFS::Path::NormalizedView("headhuman.dds"), 70.2f, false), "headhumanm60.dds");
        }

        TEST(FgTextureTest, shouldAverageTheTextureModes)
        {
            EXPECT_EQ(getMeanOffset(makeEgt(30, -10), { 2 }), osg::Vec3f(20, 0, 0));
        }

        TEST(FgTextureTest, shouldAddTheOffsetToEveryPixel)
        {
            const osg::ref_ptr<osg::Image> result = addOffset(*makeTexture(), osg::Vec3f(-20, 200, 0));
            ASSERT_NE(result, nullptr);
            EXPECT_EQ(result->data(0, 0)[0], 80);
            EXPECT_EQ(result->data(0, 1)[0], 80);
            EXPECT_EQ(result->data(0, 1)[1], 255);
            EXPECT_EQ(result->data(0, 1)[3], 100);
        }

        TEST(FgTextureTest, shouldRejectTexturesThatAreNotRgba)
        {
            EXPECT_EQ(addTextureModes(*makeTexture(GL_RGB), makeEgt(), { 1 }), nullptr);
            EXPECT_EQ(addOffset(*makeTexture(GL_RGB), osg::Vec3f(1, 1, 1)), nullptr);
            EXPECT_EQ(multiplyDetail(*makeTexture(GL_RGB), *makeTexture()), nullptr);
        }

        TEST(FgTextureTest, shouldDecodeToRgba)
        {
            const osg::ref_ptr<osg::Image> decoded = decodeImage(*makeTexture(GL_RGB));
            ASSERT_EQ(decoded->getPixelFormat(), static_cast<GLenum>(GL_RGBA));
            EXPECT_EQ(decoded->data(0, 1)[0], 100);
            EXPECT_EQ(decoded->data(0, 1)[3], 255);
        }
    }
}
