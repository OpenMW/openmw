#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <memory>
#include <sstream>

#include <components/esm/defs.hpp>
#include <components/esm3/esmreader.hpp>
#include <components/esm3/esmwriter.hpp>
#include <components/esm3/formatversion.hpp>
#include <components/esm3/loadglob.hpp>

#include "apps/openmw/mwworld/datetimemanager.hpp"
#include "apps/openmw/mwworld/esmstore.hpp"
#include "apps/openmw/mwworld/globals.hpp"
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

        class MWWorldDateTimeManagerGlobalsTest : public testing::Test
        {
        protected:
            ESMStore mStore;
            Globals mGlobals;
            DateTimeManager mManager;

            void SetUp() override
            {
                // 9 a.m., 16 Last Seed 427, as Morrowind starts
                addGlobal(Globals::sGameHour, ESM::Variant(9.f));
                addGlobal(Globals::sDaysPassed, ESM::Variant(1));
                addGlobal(Globals::sDay, ESM::Variant(16));
                addGlobal(Globals::sMonth, ESM::Variant(7));
                addGlobal(Globals::sYear, ESM::Variant(427));
                addGlobal(Globals::sTimeScale, ESM::Variant(30.f));
                mGlobals.fill(mStore);
                mManager.setup(mGlobals);
            }

            void addGlobal(GlobalVariableName name, const ESM::Variant& value)
            {
                ESM::Global global;
                global.mId = ESM::RefId::stringRefId(name.getValue());
                global.mValue = value;
                global.mRecordFlags = 0;
                mStore.insertStatic(global);
            }

            // As World::setGlobalInt does
            void setGlobalInt(GlobalVariableName name, int value)
            {
                ESM::Variant& variable = mGlobals[name];
                variable.setInteger(value);
                mManager.variableWritten(variable);
            }

            // As World::setGlobalFloat does
            void setGlobalFloat(GlobalVariableName name, float value)
            {
                ESM::Variant& variable = mGlobals[name];
                variable.setFloat(value);
                mManager.variableWritten(variable);
            }
        };

        TEST_F(MWWorldDateTimeManagerGlobalsTest, shouldKeepGameTimeWhenDaysPassedIsWritten)
        {
            setGlobalInt(Globals::sDaysPassed, 200);
            EXPECT_EQ(mManager.getDayCounter(), 200);
            EXPECT_EQ(mGlobals[Globals::sDaysPassed].getInteger(), 200);
            EXPECT_EQ(mManager.getTimeStamp().getDay(), 1);
            EXPECT_FLOAT_EQ(mManager.getTimeStamp().getHour(), 9.f);
        }

        TEST_F(MWWorldDateTimeManagerGlobalsTest, shouldCountDaysPassedFromWrittenValue)
        {
            setGlobalInt(Globals::sDaysPassed, 200);
            mManager.advanceTime(24);
            EXPECT_EQ(mGlobals[Globals::sDaysPassed].getInteger(), 201);
        }

        TEST_F(MWWorldDateTimeManagerGlobalsTest, shouldMoveDateWhenGameHourIsWrittenPastMidnight)
        {
            setGlobalFloat(Globals::sGameHour, 33.f);
            EXPECT_EQ(mManager.getTimeStamp().getDay(), 2);
            EXPECT_FLOAT_EQ(mGlobals[Globals::sGameHour].getFloat(), 9.f);
            EXPECT_EQ(mGlobals[Globals::sDaysPassed].getInteger(), 2);
            EXPECT_EQ(mGlobals[Globals::sDay].getInteger(), 17);
        }

        TEST_F(MWWorldDateTimeManagerGlobalsTest, shouldCarryDayOverEndOfMonth)
        {
            setGlobalInt(Globals::sDay, 40);
            EXPECT_EQ(mGlobals[Globals::sDay].getInteger(), 9);
            EXPECT_EQ(mGlobals[Globals::sMonth].getInteger(), 8);
            EXPECT_EQ(mManager.getTimeStamp().getDay(), 1);
        }

        TEST_F(MWWorldDateTimeManagerGlobalsTest, shouldCarryDayOverEndOfYear)
        {
            setGlobalInt(Globals::sMonth, 11);
            setGlobalInt(Globals::sDay, 32);
            EXPECT_EQ(mGlobals[Globals::sDay].getInteger(), 1);
            EXPECT_EQ(mGlobals[Globals::sMonth].getInteger(), 0);
            EXPECT_EQ(mGlobals[Globals::sYear].getInteger(), 428);
        }

        TEST_F(MWWorldDateTimeManagerGlobalsTest, shouldCarryMonthOverEndOfYear)
        {
            setGlobalInt(Globals::sMonth, 12);
            EXPECT_EQ(mGlobals[Globals::sMonth].getInteger(), 0);
            EXPECT_EQ(mGlobals[Globals::sYear].getInteger(), 428);
        }

        TEST_F(MWWorldDateTimeManagerGlobalsTest, shouldClampDayToLengthOfMonth)
        {
            setGlobalInt(Globals::sDay, 31);
            setGlobalInt(Globals::sMonth, 1);
            EXPECT_EQ(mGlobals[Globals::sDay].getInteger(), 28);
            EXPECT_EQ(mGlobals[Globals::sMonth].getInteger(), 1);
        }

        TEST_F(MWWorldDateTimeManagerGlobalsTest, shouldKeepTimeFromTimeRecord)
        {
            setGlobalInt(Globals::sDaysPassed, 200);
            mManager.advanceTime(30.5);
            setGlobalInt(Globals::sDay, 3);
            setGlobalFloat(Globals::sTimeScale, 10.f);

            auto stream = std::make_unique<std::stringstream>();
            ESM::ESMWriter writer;
            writer.setFormatVersion(ESM::CurrentSaveGameFormatVersion);
            writer.save(*stream);
            mManager.write(writer);

            // As a game is loaded: the time comes from the content first, then from the save.
            Globals globals;
            globals.fill(mStore);
            DateTimeManager loaded;
            loaded.setup(globals);

            ESM::ESMReader reader;
            reader.open(std::move(stream), "time-record");
            ASSERT_EQ(reader.getRecName().toInt(), ESM::REC_TIME);
            reader.getRecHeader();
            loaded.readRecord(reader);
            loaded.saveLoaded(globals);

            EXPECT_DOUBLE_EQ(loaded.getGameTime(), (33 + 30.5) * 3600);
            EXPECT_EQ(loaded.getDayCounter(), 201);
            EXPECT_FLOAT_EQ(loaded.getGameTimeScale(), 10.f);
            EXPECT_FLOAT_EQ(globals[Globals::sGameHour].getFloat(), 15.5f);
            EXPECT_EQ(globals[Globals::sDaysPassed].getInteger(), 201);
            EXPECT_EQ(globals[Globals::sDay].getInteger(), 3);
            EXPECT_EQ(globals[Globals::sMonth].getInteger(), 7);
            EXPECT_EQ(globals[Globals::sYear].getInteger(), 427);
            EXPECT_FLOAT_EQ(globals[Globals::sTimeScale].getFloat(), 10.f);
        }
    }
}
