#include "datetimemanager.hpp"

#include <algorithm>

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
    void DateTimeManager::setup(Globals& globalVariables)
    {
        // Variables in the order of TimePart.
        constexpr std::array<GlobalVariableName, TimePartCount> names{ Globals::sGameHour, Globals::sDaysPassed,
            Globals::sDay, Globals::sMonth, Globals::sYear, Globals::sTimeScale };
        for (std::size_t part = 0; part < mVariables.size(); ++part)
            mVariables[part] = &globalVariables[names[part]];

        mGameHour = mVariables[Hour]->getFloat();
        mDaysPassed = mVariables[DaysPassed]->getInteger();
        mDay = mVariables[Day]->getInteger();
        mMonth = mVariables[Month]->getInteger();
        mYear = mVariables[Year]->getInteger();
        mGameTimeScale = mVariables[TimeScale]->getFloat();

        setSimulationTimeScale(1.0);
        mPaused = false;
        mPausedTags.clear();
    }

    void DateTimeManager::setHour(double hour)
    {
        if (hour < 0)
            hour = 0;

        const Duration duration = Duration::fromHours(hour);

        mGameHour = duration.getHours();

        if (const int days = duration.getDays(); days > 0)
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
        return TimeStamp(mGameHour, mDaysPassed);
    }

    void DateTimeManager::setGameTimeScale(float scale)
    {
        mGameTimeScale = scale;
        updateVariables();
    }

    ESM::EpochTimeStamp DateTimeManager::getEpochTimeStamp() const
    {
        ESM::EpochTimeStamp timeStamp;
        timeStamp.mGameHour = mGameHour;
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
        hours += mGameHour;
        setHour(hours);

        int days = static_cast<int>(hours / 24);
        if (days > 0)
            mDaysPassed += days;

        updateVariables();
    }

    void DateTimeManager::updateVariables()
    {
        mVariables[Hour]->setFloat(mGameHour);
        mVariables[DaysPassed]->setInteger(mDaysPassed);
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
                setHour(variable.getFloat());
                break;
            case DaysPassed:
                mDaysPassed = variable.getInteger();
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
