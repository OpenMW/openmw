#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include "apps/openmw/mwworld/datetimemanager.hpp"
#include "apps/openmw/mwworld/timestamp.hpp"

namespace MWWorld
{
    namespace
    {
        TEST(MWWorldDateTimeManagerTest, toTimeStampShouldSplitHoursIntoDaysAndHour)
        {
            const TimeStamp time = toTimeStamp(24 + 11.5);
            EXPECT_FLOAT_EQ(time.getHour(), 11.5f);
            EXPECT_EQ(time.getDay(), 1);
        }

        TEST(MWWorldDateTimeManagerTest, toTimeStampShouldMoveDaysAtMidnight)
        {
            const TimeStamp time = toTimeStamp(24 + 23.5 + 1);
            EXPECT_FLOAT_EQ(time.getHour(), 0.5f);
            EXPECT_EQ(time.getDay(), 2);
        }

        TEST(MWWorldDateTimeManagerTest, toTimeStampShouldKeepHourBelowDayAfterRounding)
        {
            const TimeStamp time = toTimeStamp(std::nextafter(48.0, 0.0));
            EXPECT_LT(time.getHour(), 24.f);
            EXPECT_EQ(time.getDay(), 1);
        }

        TEST(MWWorldDateTimeManagerTest, toTimeStampShouldCountNegativeDaysDown)
        {
            const TimeStamp time = toTimeStamp(-1);
            EXPECT_FLOAT_EQ(time.getHour(), 23.f);
            EXPECT_EQ(time.getDay(), -1);
        }

        TEST(MWWorldDateTimeManagerTest, writeHourShouldKeepDay)
        {
            EXPECT_DOUBLE_EQ(writeHour(24 + 9, 11.5f), 24 + 11.5);
        }

        TEST(MWWorldDateTimeManagerTest, writeHourShouldMoveDaysForHourAboveDay)
        {
            const TimeStamp time = toTimeStamp(writeHour(24 + 12, 25));
            EXPECT_FLOAT_EQ(time.getHour(), 1.f);
            EXPECT_EQ(time.getDay(), 2);
        }

        TEST(MWWorldDateTimeManagerTest, writeHourShouldMoveSeveralDays)
        {
            EXPECT_EQ(toTimeStamp(writeHour(24, 49)).getDay(), 3);
        }

        TEST(MWWorldDateTimeManagerTest, writeHourShouldClampNegativeHour)
        {
            EXPECT_DOUBLE_EQ(writeHour(24 + 5, -1), 24);
        }

        TEST(MWWorldDateTimeManagerTest, writeHourShouldKeepNan)
        {
            EXPECT_TRUE(std::isnan(writeHour(24 + 5, std::numeric_limits<float>::quiet_NaN())));
        }
    }
}
