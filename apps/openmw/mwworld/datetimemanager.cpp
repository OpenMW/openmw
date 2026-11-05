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

    const ESM::Variant& getStartValue(const MWWorld::TimeVariable& variable)
    {
        return variable.mValue != nullptr ? *variable.mValue : variable.mDefault;
    }

    void updateVariable(const MWWorld::TimeVariable& variable, int value)
    {
        if (variable.mValue != nullptr)
            variable.mValue->setInteger(value);
    }

    void updateVariable(const MWWorld::TimeVariable& variable, float value)
    {
        if (variable.mValue != nullptr)
            variable.mValue->setFloat(value);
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
        if (mDaysPerMonth.empty())
            throw std::runtime_error("calendar.yaml has not been read, see the errors of scripts/omw/calendardata.lua");

        for (TimeVariable& variable : mVariables)
            variable.mValue = variable.mName.empty() ? nullptr : globalVariables.search(variable.mName);

        mGameHours = getStartValue(mVariables[DayCounter]).getInteger() * 24.0;
        mDayCounterShift = 0;
        mDay = getStartValue(mVariables[Day]).getInteger();
        mMonth = getStartValue(mVariables[Month]).getInteger();
        mYear = getStartValue(mVariables[Year]).getInteger();
        mGameTimeScale = getStartValue(mVariables[TimeScale]).getFloat();
        // GameHour in the variables may be 24 or more.
        setGameHours(writeHour(mGameHours, getStartValue(mVariables[Hour]).getFloat()));
        mRecordLoaded = false;
        updateVariables();
    }

    void DateTimeManager::setCalendar(std::vector<int> daysPerMonth, std::array<TimeVariable, TimePartCount> variables)
    {
        if (daysPerMonth.empty() || std::ranges::any_of(daysPerMonth, [](int days) { return days < 1; }))
            throw std::runtime_error("calendar.yaml must have at least one month, and every month at least one day");

        mDaysPerMonth = std::move(daysPerMonth);
        mVariables = std::move(variables);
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

            if (month + 1 < static_cast<int>(mDaysPerMonth.size()))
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

        const int monthCount = static_cast<int>(mDaysPerMonth.size());
        int years = month / monthCount;
        month = month % monthCount;

        int days = getDaysPerMonth(month);
        if (mDay > days)
            mDay = days;

        mMonth = month;

        if (years > 0)
            mYear += years;
    }

    int DateTimeManager::getDaysPerMonth(int month) const
    {
        if (month < 0 || month >= static_cast<int>(mDaysPerMonth.size()))
            throw std::runtime_error("month out of range");
        return mDaysPerMonth[month];
    }

    void DateTimeManager::advanceTime(double hours)
    {
        // A negative time scale stops at the start of the day, like a write of a negative hour.
        setGameHours(std::max(mGameHours + hours, std::floor(mGameHours / 24) * 24));
        updateVariables();
    }

    void DateTimeManager::updateVariables()
    {
        updateVariable(mVariables[Hour], getTimeStamp().getHour());
        updateVariable(mVariables[DayCounter], getDayCounter());
        updateVariable(mVariables[Day], mDay);
        updateVariable(mVariables[Month], mMonth);
        updateVariable(mVariables[Year], mYear);
        updateVariable(mVariables[TimeScale], mGameTimeScale);
    }

    std::string_view DateTimeManager::getMonthName(int month) const
    {
        if (month == -1)
            month = mMonth;
        if (month < 0 || month >= static_cast<int>(mDaysPerMonth.size()))
            return {};

        if (mMonthNames.empty())
        {
            auto calendarL10n = MWBase::Environment::get().getL10nManager()->getContext("Calendar");
            for (std::size_t i = 1; i <= mDaysPerMonth.size(); ++i)
                mMonthNames.push_back(calendarL10n->formatMessage("month" + std::to_string(i), {}, {}));
        }
        return mMonthNames[month];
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
        const auto written = std::ranges::find(mVariables, &variable, &TimeVariable::mValue);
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
        writer.startSubRecord("DATA");
        writer.writeT(mGameHours);
        writer.writeT(mDayCounterShift);
        writer.writeT(mDay);
        writer.writeT(mMonth);
        writer.writeT(mYear);
        writer.writeT(mGameTimeScale);
        writer.endRecord("DATA");
        writer.endRecord(ESM::REC_TIME);
    }

    void DateTimeManager::readRecord(ESM::ESMReader& reader)
    {
        reader.getHNT("DATA", mGameHours, mDayCounterShift, mDay, mMonth, mYear, mGameTimeScale);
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
