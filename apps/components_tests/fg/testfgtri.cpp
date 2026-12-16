#include <components/fg/tri.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>

#include "writer.hpp"

namespace Fg
{
    namespace
    {
        struct TriWriter : Writer
        {
            void writeHeader(std::uint32_t numVertices, std::uint32_t numTriangles, std::uint32_t numQuads,
                std::uint32_t numTextureCoordinates, std::uint32_t extensionInfo, std::uint32_t numLabelledDiffMorphs,
                std::uint32_t numLabelledStatMorphs, std::uint32_t numTotalStatMorphVertices,
                std::uint32_t numLabelledVertices = 0, std::uint32_t numLabelledSurfacePoints = 0)
            {
                mData.append("FRTRI003");
                write(numVertices);
                write(numTriangles);
                write(numQuads);
                write(numLabelledVertices);
                write(numLabelledSurfacePoints);
                write(numTextureCoordinates);
                write(extensionInfo);
                write(numLabelledDiffMorphs);
                write(numLabelledStatMorphs);
                write(numTotalStatMorphVertices);
                mData.append(16, '\0');
            }
        };

        TriWriter makeTri()
        {
            TriWriter w;
            w.writeHeader(4, 2, 1, 4, 1, 2, 1, 1);
            for (float v : { 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.f, 1.f, 0.f })
                w.write(v);
            w.write(5.f);
            w.write(6.f);
            w.write(7.f);
            for (std::int32_t i : { 0, 1, 2, 0, 2, 3 })
                w.write(i);
            for (std::int32_t i : { 0, 1, 2, 3 })
                w.write(i);
            for (int i = 0; i < 4 * 2; ++i)
                w.write(0.5f);
            for (std::int32_t i : { 0, 1, 2, 0, 2, 3 })
                w.write(i);
            for (std::int32_t i : { 0, 1, 2, 3 })
                w.write(i);

            w.writeString("Blink");
            w.write(0.5f);
            for (int i : { 0, 0, 0, 0, 0, 0, 2, 4, 6, 0, 0, 0 })
                w.write<std::int16_t>(static_cast<std::int16_t>(i));

            w.writeString("SkinnyMorph");
            w.write(1.f);
            for (int i = 0; i < 4 * 3; ++i)
                w.write<std::int16_t>(1);

            w.writeString("LookUp");
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(2);
            return w;
        }

        TEST(FgTriTest, shouldReadMorphsAfterLabelsAndPerVertexTextureCoordinates)
        {
            TriWriter w;
            w.writeHeader(1, 0, 0, 0, 1, 1, 0, 0, 1, 1);
            for (float v : { 1.f, 2.f, 3.f })
                w.write(v);
            w.write<std::int32_t>(0);
            w.writeString("Nose tip");
            w.write<std::int32_t>(5);
            for (float weight : { 0.25f, 0.25f, 0.5f })
                w.write(weight);
            w.writeString("Chin");
            for (float uv : { 0.f, 0.25f })
                w.write(uv);
            w.writeString("Blink");
            w.write(1.f);
            for (int i : { 1, 2, 3 })
                w.write<std::int16_t>(static_cast<std::int16_t>(i));
            const Tri tri = readTri(w.makeStream());
            ASSERT_EQ(tri.mMorphs.size(), 1u);
            EXPECT_EQ(tri.mMorphs[0].mLabel, "Blink");
            EXPECT_EQ(tri.mMorphs[0].mOffsets[0], osg::Vec3f(1, 2, 3));
        }

        TEST(FgTriTest, shouldReadMorphsAfterFacesAndIndexedTextureCoordinates)
        {
            TriWriter w;
            w.writeHeader(3, 1, 1, 2, 1, 1, 0, 0);
            for (int i = 0; i < 9; ++i)
                w.write(0.f);
            for (std::int32_t i : { 0, 1, 2, 0, 1, 2, 0 })
                w.write(i);
            for (float uv : { 0.f, 0.25f, 1.f, 0.75f })
                w.write(uv);
            for (std::int32_t i : { 0, 1, 0, 0, 1, 1, 0 })
                w.write(i);
            w.writeString("Blink");
            w.write(1.f);
            for (int i : { 0, 0, 0, 0, 0, 0, 4, 5, 6 })
                w.write<std::int16_t>(static_cast<std::int16_t>(i));
            const Tri tri = readTri(w.makeStream());
            ASSERT_EQ(tri.mMorphs.size(), 1u);
            EXPECT_EQ(tri.mMorphs[0].mLabel, "Blink");
            EXPECT_EQ(tri.mMorphs[0].mOffsets[2], osg::Vec3f(4, 5, 6));
        }

        TEST(FgTriTest, shouldReadBaseVertices)
        {
            const Tri tri = readTri(makeTri().makeStream());
            ASSERT_EQ(tri.mVertices.size(), 4u);
            EXPECT_EQ(tri.mVertices[2], osg::Vec3f(1, 1, 0));
        }

        TEST(FgTriTest, diffMorphOffsetsShouldBeScaled)
        {
            const Tri tri = readTri(makeTri().makeStream());
            const Tri::Morph* blink = tri.findMorph("Blink");
            ASSERT_NE(blink, nullptr);
            ASSERT_EQ(blink->mOffsets.size(), 4u);
            EXPECT_EQ(blink->mOffsets[0], osg::Vec3f(0, 0, 0));
            EXPECT_EQ(blink->mOffsets[2], osg::Vec3f(1, 2, 3));
        }

        TEST(FgTriTest, findMorphShouldIgnoreCase)
        {
            const Tri tri = readTri(makeTri().makeStream());
            ASSERT_NE(tri.findMorph("skinnymorph"), nullptr);
            EXPECT_EQ(tri.findMorph("skinnymorph")->mLabel, "SkinnyMorph");
            EXPECT_EQ(tri.findMorph("Missing"), nullptr);
        }

        TEST(FgTriTest, findMorphShouldReturnFirstMatch)
        {
            TriWriter w;
            w.writeHeader(1, 0, 0, 0, 0, 2, 0, 0);
            for (int i = 0; i < 3; ++i)
                w.write(0.f);
            for (float scale : { 1.f, 2.f })
            {
                w.writeString("NoseType9");
                w.write(scale);
                for (int i = 0; i < 3; ++i)
                    w.write<std::int16_t>(1);
            }

            const Tri tri = readTri(w.makeStream());
            ASSERT_NE(tri.findMorph("nosetype9"), nullptr);
            EXPECT_EQ(tri.findMorph("nosetype9")->mOffsets[0], osg::Vec3f(1, 1, 1));
        }

        TEST(FgTriTest, shouldReadEmptyMorphLabel)
        {
            TriWriter w;
            w.writeHeader(1, 0, 0, 0, 0, 1, 0, 0);
            for (int i = 0; i < 3; ++i)
                w.write(0.f);
            w.writeString("");
            w.write(1.f);
            for (int i = 0; i < 3; ++i)
                w.write<std::int16_t>(0);

            const Tri tri = readTri(w.makeStream());
            ASSERT_EQ(tri.mMorphs.size(), 1u);
            EXPECT_EQ(tri.mMorphs[0].mLabel, "");
        }

        TEST(FgTriTest, shouldRejectWrongMagic)
        {
            TriWriter w = makeTri();
            w.mData[7] = '2';
            EXPECT_THROW(readTri(w.makeStream()), std::runtime_error);
        }

        TEST(FgTriTest, shouldRejectTruncatedFile)
        {
            TriWriter w = makeTri();
            w.mData.pop_back();
            EXPECT_THROW(readTri(w.makeStream()), std::runtime_error);
        }

        TEST(FgTriTest, shouldRejectVerticesPastEndOfFile)
        {
            TriWriter w;
            w.writeHeader(0x7fffffff, 0, 0, 0, 0, 0, 0, 0);
            EXPECT_THROW(readTri(w.makeStream()), std::runtime_error);
        }

        TEST(FgTriTest, shouldRejectNamePastEndOfFile)
        {
            TriWriter w;
            w.writeHeader(1, 0, 0, 0, 0, 1, 0, 0);
            for (int i = 0; i < 3; ++i)
                w.write(0.f);
            w.write<std::uint32_t>(0xffffffff);
            w.mData.append("Blink");
            EXPECT_THROW(readTri(w.makeStream()), std::runtime_error);
        }

        TEST(FgTriTest, shouldRejectStatMorphIndexOutOfRange)
        {
            TriWriter w;
            w.writeHeader(1, 0, 0, 0, 0, 0, 1, 1);
            for (int i = 0; i < 6; ++i)
                w.write(0.f);
            w.writeString("LookUp");
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(1);
            EXPECT_THROW(readTri(w.makeStream()), std::runtime_error);
        }
    }
}
