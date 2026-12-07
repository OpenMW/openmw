#include <components/fg/egt.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <vector>

#include "writer.hpp"

namespace Fg
{
    namespace
    {
        Writer makeEgt()
        {
            Writer w;
            w.mData.append("FREGT003");
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(2);
            w.write<std::uint32_t>(2);
            w.write<std::uint32_t>(0);
            w.write<std::uint32_t>(3);
            w.mData.append(36, '\0');
            w.write(0.25f);
            for (int value : { 1, 2, -3, -4, 5, 6 })
                w.write(static_cast<std::int8_t>(value));
            w.write(2.f);
            for (int value : { -128, 127, 0, 0, 0, 0 })
                w.write(static_cast<std::int8_t>(value));
            return w;
        }

        TEST(FgEgtTest, shouldReadTextureBasisVersion)
        {
            EXPECT_EQ(readEgt(makeEgt().makeStream()).mTextureBasisVersion, 3u);
        }

        TEST(FgEgtTest, shouldReadAsymmetricModesAfterSymmetricOnes)
        {
            Writer w;
            w.mData.append("FREGT003");
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(3);
            w.mData.append(36, '\0');
            w.write(1.f);
            for (int value : { 1, 2, 3 })
                w.write(static_cast<std::int8_t>(value));
            w.write(0.5f);
            for (int value : { 4, 5, 6 })
                w.write(static_cast<std::int8_t>(value));
            const Egt egt = readEgt(w.makeStream());
            ASSERT_EQ(egt.mSymTextureModes.size(), 1u);
            ASSERT_EQ(egt.mAsymTextureModes.size(), 1u);
            EXPECT_EQ(egt.mAsymTextureModes[0].mScale, 0.5f);
            EXPECT_EQ(egt.mAsymTextureModes[0].mValues, (std::vector<std::int8_t>{ 4, 5, 6 }));
        }

        TEST(FgEgtTest, shouldReadModes)
        {
            const Egt egt = readEgt(makeEgt().makeStream());
            EXPECT_EQ(egt.mNumRows, 1u);
            EXPECT_EQ(egt.mNumColumns, 2u);
            ASSERT_EQ(egt.mSymTextureModes.size(), 2u);
            EXPECT_EQ(egt.mSymTextureModes[0].mScale, 0.25f);
            EXPECT_EQ(egt.mSymTextureModes[0].mValues, (std::vector<std::int8_t>{ 1, 2, -3, -4, 5, 6 }));
            EXPECT_EQ(egt.mSymTextureModes[1].mScale, 2.f);
            EXPECT_EQ(egt.mSymTextureModes[1].mValues, (std::vector<std::int8_t>{ -128, 127, 0, 0, 0, 0 }));
        }

        TEST(FgEgtTest, shouldRejectWrongMagic)
        {
            Writer w = makeEgt();
            w.mData[0] = 'X';
            EXPECT_THROW(readEgt(w.makeStream()), std::runtime_error);
        }

        TEST(FgEgtTest, shouldRejectImagePastEndOfFile)
        {
            Writer w;
            w.mData.append("FREGT003");
            w.write<std::uint32_t>(0x7fffffff);
            w.write<std::uint32_t>(0x7fffffff);
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(0);
            w.write<std::uint32_t>(3);
            w.mData.append(36, '\0');
            w.write(1.f);
            for (int i = 0; i < 6; ++i)
                w.write<std::int8_t>(0);
            EXPECT_THROW(readEgt(w.makeStream()), std::runtime_error);
        }

        TEST(FgEgtTest, shouldRejectTruncatedFile)
        {
            Writer w = makeEgt();
            w.mData.pop_back();
            EXPECT_THROW(readEgt(w.makeStream()), std::runtime_error);
        }
    }
}
