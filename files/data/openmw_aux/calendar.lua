---
-- `openmw_aux.calendar` defines utility functions for formatting game time.
-- Implementation can be found in `resources/vfs/openmw_aux/calendar.lua`.
-- @module calendar
-- @context global|menu|local
-- @usage local calendar = require('openmw_aux.calendar')

local core = require('openmw.core')
local time = require('openmw_aux.time')
local conf = require('openmw_aux.calendarconfig')
local l10n = core.l10n('Calendar')

local monthsDuration = conf.monthsDuration
local daysInYear = 0
for _, d in ipairs(monthsDuration) do daysInYear = daysInYear + d end

-- The weekday of the first day of the calendar (up to whole weeks), counted back from startingWeekDay in calendarconfig.
local weekdayShift = conf.startingWeekDay - (conf.startingYear * daysInYear + conf.startingYearDay - 1)

local function epochTime(t)
    if not t then
        return epochTime(core.getDate()) + core.getGameTime() % time.day
    end
    if not (t.year and t.month and t.day) then
        error('The date table needs year, month and day')
    end
    local month = t.month - 1
    local days = (t.year + math.floor(month / #monthsDuration)) * daysInYear + t.day - 1
    for i = 1, month % #monthsDuration do
        days = days + monthsDuration[i]
    end
    return days * time.day + (t.hour or 0) * time.hour +
           (t.min or 0) * time.minute + (t.sec or 0) * time.second
end

-- Days from the first day of the calendar to game time 0. It changes when a script writes the date.
local function getEpochDays()
    return epochTime(core.getDate()) / time.day - math.floor(core.getGameTime() / time.day)
end

local function gameTime(t)
    if not t then
        return core.getGameTime()
    else
        return epochTime(t) - getEpochDays() * time.day
    end
end

local function defaultDateFormat(t)
    return l10n('dateFormat', {
        day = t.day,
        month = l10n('month' .. t.month),
        monthInGenitive = l10n('monthInGenitive' .. t.month),
        year = t.year,
    })
end

local function formatEpochTime(formatStr, timestamp)
    timestamp = timestamp or epochTime()

    local t = {}
    local day = math.floor(timestamp / time.day)
    t.year = math.floor(day / daysInYear)
    t.yday = day % daysInYear + 1
    t.wday = (day + weekdayShift - 1) % conf.daysInWeek + 1
    timestamp = timestamp % time.day
    t.hour = math.floor(timestamp / time.hour)
    timestamp = timestamp % time.hour
    t.min = math.floor(timestamp / time.minute)
    t.sec = math.floor(timestamp) % time.minute

    t.day = t.yday
    t.month = 1
    while t.day > monthsDuration[t.month] do
        t.day = t.day - monthsDuration[t.month]
        t.month = t.month + 1
    end

    if formatStr == '*t' then return t end

    local replFn = function(tag)
        if tag == '%a' or tag == '%A' then return l10n('weekday' .. t.wday) end
        if tag == '%b' or tag == '%B' then return l10n('monthInGenitive' .. t.month) end
        if tag == '%c' then
            return string.format('%02d:%02d %s', t.hour, t.min, defaultDateFormat(t))
        end
        if tag == '%d' then return string.format('%02d', t.day) end
        if tag == '%e' then return string.format('%2d', t.day) end
        if tag == '%H' then return string.format('%02d', t.hour) end
        if tag == '%I' then return string.format('%02d', (t.hour - 1) % 12 + 1) end
        if tag == '%M' then return string.format('%02d', t.min) end
        if tag == '%m' then return string.format('%02d', t.month) end
        if tag == '%p' then
            if t.hour >= 0 and t.hour < 12 then
                return l10n('am')
            else
                return l10n('pm')
            end
        end
        if tag == '%S' then return string.format('%02d', t.sec) end
        if tag == '%w' then return t.wday - 1 end
        if tag == '%x' then return defaultDateFormat(t) end
        if tag == '%X' then return string.format('%02d:%02d', t.hour, t.min) end
        if tag == '%Y' then return t.year end
        if tag == '%y' then return string.format('%02d', t.year % 100) end
        if tag == '%%' then return '%' end
        error('Unknown tag "'..tag..'"')
    end

    local res, _ = string.gsub(formatStr or '%c', '%%.', replFn)
    return res
end

local function formatGameTime(formatStr, timestamp)
    if timestamp then
        timestamp = timestamp + getEpochDays() * time.day
    end
    return formatEpochTime(formatStr, timestamp)
end

return {
    --- An equivalent of `os.time` for game time.
    -- See [https://www.lua.org/pil/22.1.html](https://www.lua.org/pil/22.1.html)
    -- The table needs `year`, `month` and `day`; `hour`, `min` and `sec` are optional. Values out of range carry over, as in `os.time`.
    -- Like `formatGameTime`, it goes by the current date of the game: after a script changes the date, the same table gives another time.
    -- @function [parent=#calendar] gameTime
    -- @param #table table a table which describes a date (optional).
    -- @return #number a timestamp.
    gameTime = gameTime,

    --- An equivalent of `os.date` for game time.
    -- See [https://www.lua.org/pil/22.1.html](https://www.lua.org/pil/22.1.html).
    -- The date is counted from the current date of the game, so a past `time` shows a different date after a script changes the date. To keep a date, store `epochTime()` and use `formatEpochTime`.
    -- It is a slow function. Please try not to use it in every frame.
    -- @function [parent=#calendar] formatGameTime
    -- @param #string format format of date (optional)
    -- @param #number time game time to format (default value is current time)
    -- @return #string a formatted string representation of `time`.
    formatGameTime = formatGameTime,

    --- An equivalent of `os.time` for epoch time: game time counted from the first day of the calendar, so it gives the date.
    -- Unlike game time, it moves when a script writes the date.
    -- See [https://www.lua.org/pil/22.1.html](https://www.lua.org/pil/22.1.html).
    -- The table needs `year`, `month` and `day`; `hour`, `min` and `sec` are optional. Values out of range carry over, as in `os.time`.
    -- @function [parent=#calendar] epochTime
    -- @param #table date a table which describes a date (optional, default value is current time).
    -- @return #number epoch time in seconds.
    epochTime = epochTime,

    --- An equivalent of `os.date` for epoch time (see `epochTime`).
    -- See [https://www.lua.org/pil/22.1.html](https://www.lua.org/pil/22.1.html).
    -- It is a slow function. Please try not to use it in every frame.
    -- @function [parent=#calendar] formatEpochTime
    -- @param #string format format of date (optional)
    -- @param #number time epoch time to format (default value is current time)
    -- @return #string a formatted string representation of `time`.
    formatEpochTime = formatEpochTime,

    --- The number of months in a year
    -- @field [parent=#calendar] #number monthCount
    monthCount = #monthsDuration,

    --- The number of days in a year
    -- @field [parent=#calendar] #number daysInYear
    daysInYear = daysInYear,

    --- The number of days in a week
    -- @field [parent=#calendar] #number daysInWeek
    daysInWeek = conf.daysInWeek,

    --- The number of days in a month
    -- @function [parent=#calendar] daysInMonth
    -- @param monthIndex
    -- @return #number
    daysInMonth = function(m)
        return monthsDuration[(m-1) % #monthsDuration + 1]
    end,

    --- The name of a month
    -- @function [parent=#calendar] monthName
    -- @param monthIndex
    -- @return #string
    monthName = function(m)
        return l10n('month' .. ((m-1) % #monthsDuration + 1))
    end,

    --- The name of a month in genitive (for English is the same as `monthName`, but in some languages the form can differ).
    -- @function [parent=#calendar] monthNameInGenitive
    -- @param monthIndex
    -- @return #string
    monthNameInGenitive = function(m)
        return l10n('monthInGenitive' .. ((m-1) % #monthsDuration + 1))
    end,

    --- The name of a weekday
    -- @function [parent=#calendar] weekdayName
    -- @param dayIndex
    -- @return #string
    weekdayName = function(d)
        return l10n('weekday' .. ((d-1) % conf.daysInWeek + 1))
    end,
}

