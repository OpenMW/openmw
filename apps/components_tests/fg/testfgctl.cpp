#include <components/fg/ctl.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "writer.hpp"

namespace Fg
{
    namespace
    {
        void writeLabel(Writer& w, const std::string& label)
        {
            w.write(static_cast<std::uint32_t>(label.size()));
            w.mData.append(label);
        }

        Writer makeCtlHeader()
        {
            Writer w;
            w.mData.append("FRCTL001");
            w.write<std::uint32_t>(11);
            w.write<std::uint32_t>(12);
            for (std::uint32_t numModes : { 2, 1, 1, 0 })
                w.write(numModes);

            w.write<std::uint32_t>(2);
            w.write(1.f);
            w.write(2.f);
            writeLabel(w, "Brow Ridge - high / low");
            w.write(3.f);
            w.write(4.f);
            writeLabel(w, "");
            w.write<std::uint32_t>(1);
            w.write(5.f);
            writeLabel(w, "Cheeks - tilt");
            w.write<std::uint32_t>(1);
            w.write(6.f);
            writeLabel(w, "Complexion");
            w.write<std::uint32_t>(0);
            return w;
        }

        Writer makeCtl()
        {
            Writer w = makeCtlHeader();
            for (int group = 0; group < 5; ++group)
            {
                const float base = 100.f * group;
                for (int i = 1; i <= 10; ++i)
                    w.write(base + i);
            }
            return w;
        }

        TEST(FgCtlTest, shouldReadAgeControlForAllRace)
        {
            const Ctl ctl = readCtl(makeCtl().makeStream());
            const Ctl::OffsetLinearControl& age = ctl.mRaceGroups[Ctl::RaceGroup_All].mAgeShape;
            EXPECT_EQ(age.mCoefficients, (std::vector<float>{ 1.f, 2.f }));
            EXPECT_EQ(age.mOffset, 3.f);
        }

        TEST(FgCtlTest, shouldReadEachRaceGroupsAgeAndGenderControls)
        {
            const Ctl ctl = readCtl(makeCtl().makeStream());
            const Ctl::RaceGroupControls& asia = ctl.mRaceGroups[Ctl::RaceGroup_Asia];
            EXPECT_EQ(asia.mAgeTexture.mCoefficients, (std::vector<float>{ 204.f }));
            EXPECT_EQ(asia.mAgeTexture.mOffset, 205.f);
            const Ctl::RaceGroupControls& euro = ctl.mRaceGroups[Ctl::RaceGroup_Euro];
            EXPECT_EQ(euro.mGenderShape.mCoefficients, (std::vector<float>{ 406.f, 407.f }));
            EXPECT_EQ(euro.mGenderShape.mOffset, 408.f);
            EXPECT_EQ(euro.mGenderTexture.mCoefficients, (std::vector<float>{ 409.f }));
            EXPECT_EQ(euro.mGenderTexture.mOffset, 410.f);
        }

        TEST(FgCtlTest, shouldReadBasisVersionsAndNamedControls)
        {
            const Ctl ctl = readCtl(makeCtl().makeStream());
            EXPECT_EQ(ctl.mGeometryBasisVersion, 11u);
            EXPECT_EQ(ctl.mTextureBasisVersion, 12u);
            ASSERT_EQ(ctl.mSymShapeLinearControls.size(), 2u);
            EXPECT_EQ(ctl.mSymShapeLinearControls[0].mCoefficients, (std::vector<float>{ 1.f, 2.f }));
            EXPECT_EQ(ctl.mSymShapeLinearControls[0].mLabel, "Brow Ridge - high / low");
            EXPECT_EQ(ctl.mSymShapeLinearControls[1].mLabel, "");
            ASSERT_EQ(ctl.mAsymShapeLinearControls.size(), 1u);
            EXPECT_EQ(ctl.mAsymShapeLinearControls[0].mCoefficients, (std::vector<float>{ 5.f }));
            EXPECT_EQ(ctl.mAsymShapeLinearControls[0].mLabel, "Cheeks - tilt");
            ASSERT_EQ(ctl.mSymTextureLinearControls.size(), 1u);
            EXPECT_EQ(ctl.mSymTextureLinearControls[0].mLabel, "Complexion");
            EXPECT_TRUE(ctl.mAsymTextureLinearControls.empty());
        }

        TEST(FgCtlTest, shouldRejectMissingRaceGroups)
        {
            EXPECT_THROW(readCtl(makeCtlHeader().makeStream()), std::runtime_error);
        }

        TEST(FgCtlTest, shouldRejectWrongMagic)
        {
            Writer w = makeCtl();
            w.mData[7] = '2';
            EXPECT_THROW(readCtl(w.makeStream()), std::runtime_error);
        }

        TEST(FgCtlTest, shouldRejectLabelPastEndOfFile)
        {
            Writer w;
            w.mData.append("FRCTL001");
            w.write<std::uint32_t>(11);
            w.write<std::uint32_t>(12);
            for (std::uint32_t numModes : { 0, 0, 0, 0 })
                w.write(numModes);
            w.write<std::uint32_t>(1);
            w.write<std::uint32_t>(0xffffffff);
            w.mData.append("Brow Ridge");
            EXPECT_THROW(readCtl(w.makeStream()), std::runtime_error);
        }

        TEST(FgCtlTest, shouldRejectMissingAgeControl)
        {
            Writer w = makeCtlHeader();
            w.write(1.f);
            w.write(2.f);
            EXPECT_THROW(readCtl(w.makeStream()), std::runtime_error);
        }
    }
}
