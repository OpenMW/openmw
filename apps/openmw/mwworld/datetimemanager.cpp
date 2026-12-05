#include "datetimemanager.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include <components/esm/defs.hpp>
#include <components/esm3/esmreader.hpp>
#include <components/esm3/esmwriter.hpp>
#include <components/l10n/manager.hpp>

#include "../mwbase/environment.hpp"
#include "../mwbase/soundmanager.hpp"
#include "../mwbase/statemanager.hpp"
#include "../mwbase/windowmanager.hpp"

#include "duration.hpp"
#include "globals.hpp"
#include "timestamp.hpp"

namespace
{
    // The largest game time whose days fit TimeStamp.
    constexpr double maxGameHours = std::numeric_limits<int32_t>::max() * 24.0;

    static int getDaysPerMonth(int month)
    {
        switch (month)
        {
            case 0:
                return 31;
            case 1:
                return 28;
            case 2:
                return 31;
            case 3:
                return 30;
            case 4:
                return 31;
            case 5:
                return 30;
            case 6:
                return 31;
            case 7:
                return 31;
            case 8:
                return 30;
            case 9:
                return 31;
            case 10:
                return 30;
            case 11:
                return 31;
        }

        throw std::runtime_error("month out of range");
    }
}

namespace MWWorld
{
    TimeStamp toTimeStamp(double gameHours)
    {
        const double days = std::floor(gameHours / 24);
        // The hour must stay below 24 after it is rounded to float.
        return TimeStamp(static_cast<float>(std::min(gameHours - days * 24, maxFloatHour)), static_cast<int>(days));
    }

    double writeHour(double gameHours, float hour)
    {
        // Unlike std::max, this keeps NaN, which setGameHours then rejects.
        return std::floor(gameHours / 24) * 24 + (hour < 0 ? 0.f : hour);
    }

    void DateTimeManager::clear()
    {
        setSimulationTimeScale(1.0);
        mPaused = false;
        mPausedTags.clear();
    }

    void DateTimeManager::setup(Globals& globalVariables)
    {
        // Variables in the order of TimePart.
        constexpr std::array<GlobalVariableName, TimePartCount> names{ Globals::sGameHour, Globals::sDaysPassed,
            Globals::sDay, Globals::sMonth, Globals::sYear, Globals::sTimeScale };
        for (std::size_t part = 0; part < mVariables.size(); ++part)
            mVariables[part] = &globalVariables[names[part]];

        mGameHours = mVariables[DayCounter]->getInteger() * 24.0;
        mDayCounterShift = 0;
        mDay = mVariables[Day]->getInteger();
        mMonth = mVariables[Month]->getInteger();
        mYear = mVariables[Year]->getInteger();
        mGameTimeScale = mVariables[TimeScale]->getFloat();
        // GameHour in the variables may be 24 or more.
        setGameHours(writeHour(mGameHours, mVariables[Hour]->getFloat()));
        mRecordLoaded = false;
        updateVariables();
    }

    void DateTimeManager::setGameHours(double gameHours)
    {
        // A value that is not a number, or too large for TimeStamp, would stay in the game time for good.
        if (!std::isfinite(gameHours) || std::abs(gameHours) > maxGameHours)
            return;

        const int days = toTimeStamp(gameHours).getDay() - getTimeStamp().getDay();
        mGameHours = gameHours;
        if (days > 0)
            setDay(days + mDay);
    }

    void DateTimeManager::setDay(int day)
    {
        if (day < 1)
            day = 1;

        int month = mMonth;
        while (true)
        {
            int days = getDaysPerMonth(month);
            if (day <= days)
                break;

            if (month < 11)
            {
                ++month;
            }
            else
            {
                month = 0;
                mYear++;
            }

            day -= days;
        }

        mDay = day;
        mMonth = month;
    }

    TimeStamp DateTimeManager::getTimeStamp() const
    {
        return toTimeStamp(mGameHours);
    }

    int DateTimeManager::getDayCounter() const
    {
        return getTimeStamp().getDay() + mDayCounterShift;
    }

    void DateTimeManager::setGameTimeScale(float scale)
    {
        mGameTimeScale = scale;
        updateVariables();
    }

    ESM::EpochTimeStamp DateTimeManager::getEpochTimeStamp() const
    {
        ESM::EpochTimeStamp timeStamp;
        timeStamp.mGameHour = getTimeStamp().getHour();
        timeStamp.mDay = mDay;
        timeStamp.mMonth = mMonth;
        timeStamp.mYear = mYear;
        return timeStamp;
    }

    void DateTimeManager::setMonth(int month)
    {
        if (month < 0)
            month = 0;

        int years = month / 12;
        month = month % 12;

        int days = getDaysPerMonth(month);
        if (mDay > days)
            mDay = days;

        mMonth = month;

        if (years > 0)
            mYear += years;
    }

    void DateTimeManager::advanceTime(double hours)
    {
        // A negative time scale stops at the start of the day, like a write of a negative hour.
        setGameHours(std::max(mGameHours + hours, std::floor(mGameHours / 24) * 24));
        updateVariables();
    }

    void DateTimeManager::updateVariables()
    {
        mVariables[Hour]->setFloat(getTimeStamp().getHour());
        mVariables[DayCounter]->setInteger(getDayCounter());
        mVariables[Day]->setInteger(mDay);
        mVariables[Month]->setInteger(mMonth);
        mVariables[Year]->setInteger(mYear);
        mVariables[TimeScale]->setFloat(mGameTimeScale);
    }

    static std::vector<std::string> getMonthNames()
    {
        auto calendarL10n = MWBase::Environment::get().getL10nManager()->getContext("Calendar");
        std::string prefix = "month";
        std::vector<std::string> months;
        int count = 12;
        months.reserve(count);
        for (int i = 1; i <= count; ++i)
            months.push_back(calendarL10n->formatMessage(prefix + std::to_string(i), {}, {}));
        return months;
    }

    std::string_view DateTimeManager::getMonthName(int month) const
    {
        static std::vector<std::string> months = getMonthNames();

        if (month == -1)
            month = mMonth;
        if (month < 0 || month >= static_cast<int>(months.size()))
            return {};
        else
            return months[month];
    }

    std::string DateTimeManager::formatTimeOfDay(float hour) const
    {
        const int minutes = static_cast<int>(hour * 60);
        const int hour24 = minutes / 60;
        auto calendarL10n = MWBase::Environment::get().getL10nManager()->getContext("Calendar");
        const std::string period = calendarL10n->formatMessage(hour24 < 12 ? "am" : "pm", {}, {});
        return calendarL10n->formatMessage("timeFormat", { "hour", "hour12", "minute", "period" },
            { hour24, (hour24 + 11) % 12 + 1, minutes % 60, L10n::toUnicode(period) });
    }

    void DateTimeManager::variableWritten(const ESM::Variant& variable)
    {
        const auto written = std::ranges::find(mVariables, &variable);
        if (written == mVariables.end())
            return;

        switch (static_cast<TimePart>(written - mVariables.begin()))
        {
            case Hour:
                setGameHours(writeHour(mGameHours, variable.getFloat()));
                break;
            case DayCounter:
                mDayCounterShift = variable.getInteger() - getTimeStamp().getDay();
                break;
            case Day:
                setDay(variable.getInteger());
                break;
            case Month:
                setMonth(variable.getInteger());
                break;
            case Year:
                mYear = variable.getInteger();
                break;
            case TimeScale:
                mGameTimeScale = variable.getFloat();
                break;
            case TimePartCount:
                break;
        }

        updateVariables();
    }

    void DateTimeManager::saveLoaded(Globals& globalVariables)
    {
        if (std::exchange(mRecordLoaded, false))
            updateVariables();
        else
            setup(globalVariables);
    }

    void DateTimeManager::write(ESM::ESMWriter& writer) const
    {
        writer.startRecord(ESM::REC_TIME);
        writer.writeHNT("GTIM", mGameHours);
        writer.writeHNT("DCSH", mDayCounterShift);
        writer.startSubRecord("DATE");
        writer.writeT(mDay);
        writer.writeT(mMonth);
        writer.writeT(mYear);
        writer.endRecord("DATE");
        writer.writeHNT("TSCL", mGameTimeScale);
        writer.endRecord(ESM::REC_TIME);
    }

    void DateTimeManager::readRecord(ESM::ESMReader& reader)
    {
        reader.getHNT(mGameHours, "GTIM");
        reader.getHNT(mDayCounterShift, "DCSH");
        reader.getHNT("DATE", mDay, mMonth, mYear);
        reader.getHNT(mGameTimeScale, "TSCL");
        mRecordLoaded = true;
    }

    void DateTimeManager::setSimulationTimeScale(float scale)
    {
        mSimulationTimeScale = std::max(0.f, scale);
        MWBase::Environment::get().getSoundManager()->setSimulationTimeScale(mSimulationTimeScale);
    }

    void DateTimeManager::unpause(std::string_view tag)
    {
        auto it = mPausedTags.find(tag);
        if (it != mPausedTags.end())
            mPausedTags.erase(it);
    }

    void DateTimeManager::updateIsPaused()
    {
        auto stateManager = MWBase::Environment::get().getStateManager();
        auto wm = MWBase::Environment::get().getWindowManager();
        mPaused = !mPausedTags.empty() || wm->isConsoleMode() || wm->isPostProcessorHudVisible()
            || wm->isInteractiveMessageBoxActive() || stateManager->getState() == MWBase::StateManager::State_NoGame;
    }
}
