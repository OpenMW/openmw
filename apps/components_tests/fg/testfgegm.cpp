#include <components/fg/egm.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>

#include "writer.hpp"

namespace Fg
{
    namespace
    {
        Writer makeEgm()
        {
            Writer w;
            w.mData.append("FREGM002");
            w.write<std::uint32_t>(2);
            w.write<std::uint32_t>(2);
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(7);
            w.mData.append(40, '\0');
            for (int mode = 0; mode < 3; ++mode)
            {
                w.write(0.5f * (mode + 1));
                for (int v = 0; v < 6; ++v)
                    w.write(static_cast<std::int16_t>(10 * mode + v));
            }
            return w;
        }

        TEST(FgEgmTest, shouldReadGeometryBasisVersion)
        {
            EXPECT_EQ(readEgm(makeEgm().makeStream()).mGeometryBasisVersion, 7u);
        }

        TEST(FgEgmTest, shouldReadScaledModes)
        {
            const Egm egm = readEgm(makeEgm().makeStream());
            EXPECT_EQ(egm.mNumVertices, 2u);
            ASSERT_EQ(egm.mSymMorphModes.size(), 2u);
            ASSERT_EQ(egm.mAsymMorphModes.size(), 1u);
            EXPECT_EQ(egm.mSymMorphModes[0][0], osg::Vec3f(0, 0.5f, 1));
            EXPECT_EQ(egm.mSymMorphModes[1][1], osg::Vec3f(13, 14, 15));
            EXPECT_EQ(egm.mAsymMorphModes[0][0], osg::Vec3f(30, 31.5f, 33));
        }

        TEST(FgEgmTest, shouldRejectWrongMagic)
        {
            Writer w = makeEgm();
            w.mData[7] = '1';
            EXPECT_THROW(readEgm(w.makeStream()), std::runtime_error);
        }

        TEST(FgEgmTest, shouldRejectVerticesPastEndOfFile)
        {
            Writer w;
            w.mData.append("FREGM002");
            w.write<std::uint32_t>(0x7fffffff);
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(0);
            w.write<std::uint32_t>(7);
            w.mData.append(40, '\0');
            w.write(1.f);
            for (int v = 0; v < 6; ++v)
                w.write<std::int16_t>(0);
            EXPECT_THROW(readEgm(w.makeStream()), std::runtime_error);
        }

        TEST(FgEgmTest, shouldRejectTruncatedFile)
        {
            Writer w = makeEgm();
            w.mData.pop_back();
            EXPECT_THROW(readEgm(w.makeStream()), std::runtime_error);
        }
    }
}
