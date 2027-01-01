#ifndef GAME_MWWORLD_DATETIMEMANAGER_H
#define GAME_MWWORLD_DATETIMEMANAGER_H

#include <array>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <components/esm3/variant.hpp>

namespace ESM
{
    class ESMReader;
    class ESMWriter;
    struct EpochTimeStamp;
}

namespace MWWorld
{
    class Globals;
    class TimeStamp;

    // Global variable that shows a part of the time.
    struct TimeVariable
    {
        // Empty if no variable shows this part of the time.
        std::string mName;
        // Start value of this part of the time if mName is empty or the content does not declare that variable.
        ESM::Variant mDefault;
        // Points into Globals, nullptr if mDefault is used; setup binds it again whenever the globals are filled.
        ESM::Variant* mValue = nullptr;
    };

    // Splits game time in hours into whole days and the hour of the day.
    TimeStamp toTimeStamp(double gameHours);

    // Game time after a script writes GameHour: an hour of 24 or more moves it forward by whole days, a negative hour
    // becomes 0.
    double writeHour(double gameHours, float hour);

    class DateTimeManager
    {
    public:
        // Game time.
        // Note that game time generally goes faster than the simulation time.
        std::string_view getMonthName(int month = -1) const; // -1: current month
        // The time of the day as the Calendar localization shows it.
        std::string formatTimeOfDay(float hour) const;
        TimeStamp getTimeStamp() const;
        ESM::EpochTimeStamp getEpochTimeStamp() const;
        double getGameTime() const { return mGameHours * 3600.0; }
        // The day counter: the days of the game time, shifted by script writes to DaysPassed.
        int getDayCounter() const;
        float getGameTimeScale() const { return mGameTimeScale; }
        void setGameTimeScale(float scale); // game time to simulation time ratio

        // Rendering simulation time (summary simulation time of rendering frames since application start).
        double getRenderingSimulationTime() const { return mRenderingSimulationTime; }
        void setRenderingSimulationTime(double t) { mRenderingSimulationTime = t; }

        // World simulation time (the number of seconds passed from the beginning of the game).
        double getSimulationTime() const { return mSimulationTime; }
        void setSimulationTime(double t) { mSimulationTime = t; }
        float getSimulationTimeScale() const { return mSimulationTimeScale; }
        void setSimulationTimeScale(float scale); // simulation time to real time ratio

        // Whether the game is paused in the current frame.
        bool isPaused() const { return mPaused; }

        // Pauses the game starting from the next frame until `unpause` is called with the same tag.
        void pause(std::string_view tag) { mPausedTags.emplace(tag); }
        void unpause(std::string_view tag);
        const std::set<std::string, std::less<>>& getPausedTags() const { return mPausedTags; }

        // Updates mPaused; should be called once a frame.
        void updateIsPaused();

        // Parts of the time that the variables show.
        enum TimePart
        {
            Hour,
            DayCounter,
            Day,
            Month,
            Year,
            TimeScale,
            TimePartCount
        };

        // Keys of the time variables in calendar.yaml, in the order of TimePart.
        static constexpr std::array<std::string_view, TimePartCount> sTimePartKeys{ "hour", "dayCounter", "day",
            "month", "year", "timeScale" };

        // Takes the month lengths and the time variables, in the order of TimePart, from calendar.yaml.
        // scripts/omw/calendardata.lua calls it once when the content is loaded, before any setup.
        void setCalendar(std::vector<int> daysPerMonth, std::array<TimeVariable, TimePartCount> variables);

        // Resets what the global scripts may have changed: the simulation time scale and the pauses.
        void clear();
        // Binds the time variables and takes the time from them: from the content for a new game, or from a save
        // without the TIME record. A part of the time that no variable shows starts from its default.
        void setup(Globals& globalVariables);
        // Keeps the time from the TIME record, or calls setup if the save has none.
        void saveLoaded(Globals& globalVariables);
        void write(ESM::ESMWriter& writer) const;
        void readRecord(ESM::ESMReader& reader);

        void advanceTime(double hours);
        // Applies a script write to a time variable. GameHour moves the game time (see writeHour), DaysPassed only
        // moves the day counter, and the date is kept within the calendar.
        void variableWritten(const ESM::Variant& variable);

    private:
        // Writes the time to the time variables.
        void updateVariables();
        // Moves the game time; day rollovers move the date forward.
        void setGameHours(double gameHours);
        void setDay(int day);
        void setMonth(int month);
        int getDaysPerMonth(int month) const;

        // Game time in hours since the start of the game.
        double mGameHours = 0;
        // The day counter minus the days of the game time; scripts change it by writing to DaysPassed.
        int32_t mDayCounterShift = 0;
        int32_t mDay = 0;
        int32_t mMonth = 0;
        int32_t mYear = 0;
        float mGameTimeScale = 0.f;
        std::array<TimeVariable, TimePartCount> mVariables;
        // Set by readRecord, so that saveLoaded keeps the time from the save.
        bool mRecordLoaded = false;

        std::vector<int> mDaysPerMonth;
        // Filled on first use, not in setCalendar: the names may come from GMSTs that later LOAD scripts change.
        // Only the GUI asks for the names, on the main thread, so filling it needs no lock.
        mutable std::vector<std::string> mMonthNames;

        float mSimulationTimeScale = 1.0;
        double mRenderingSimulationTime = 0.0;
        double mSimulationTime = 0.0;
        bool mPaused = false;
        std::set<std::string, std::less<>> mPausedTags;
    };
}

#endif
