---
-- `openmw_aux.calendar` defines utility functions for formatting game time.
-- Implementation can be found in `resources/vfs/openmw_aux/calendar.lua`.
-- @module calendar
-- @context global|menu|local
-- @usage local calendar = require('openmw_aux.calendar')

local core = require('openmw.core')
local time = require('openmw_aux.time')
local l10n = core.l10n('Calendar')

-- calendar.yaml
local calendarData = core._calendar
local monthsDuration = calendarData.months
local daysInWeek = calendarData.daysInWeek
local firstWeekday = calendarData.firstWeekday
local daysInYear = 0
for _, d in ipairs(monthsDuration) do daysInYear = daysInYear + d end

-- eraStarts[i] is the first year of era i as the Year global variable counts it. Year counts in the current era, so
-- that era starts at its own first year; the others follow from the lengths of the eras in between.
local eras = calendarData.eras or {}
local eraStarts = {}

if #eras > 0 then
    local current
    for i, era in ipairs(eras) do
        if era.name == calendarData.currentEra then current = i end
    end
    eraStarts[current] = eras[current].years[1]
    for i = current + 1, #eras do
        eraStarts[i] = eraStarts[i - 1] + math.abs(eras[i - 1].years[2] - eras[i - 1].years[1]) + 1
    end
    for i = current - 1, 1, -1 do
        eraStarts[i] = eraStarts[i + 1] - math.abs(eras[i].years[2] - eras[i].years[1]) - 1
    end
end

-- A copy, so that a script that changes calendar.eras does not change core._calendar, which all scripts share.
local erasCopy = {}
for i, era in ipairs(eras) do
    erasCopy[i] = { name = era.name, years = { era.years[1], era.years[2] } }
end

local function getEra(year)
    local era = 1
    for i = 2, #eras do
        if eraStarts[i] <= year then era = i end
    end
    return era
end

local function getEraYear(era, year)
    local first, last = eras[era].years[1], eras[era].years[2]
    if first <= last then
        return first + (year - eraStarts[era])
    elseif first == math.huge then
        -- No first year to count from: count back from the last one, the year before the next era.
        return last + (eraStarts[era + 1] - 1 - year)
    else
        return first - (year - eraStarts[era])
    end
end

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

local function eraName(era)
    return era and l10n('era' .. era) or ''
end

local function defaultDateFormat(t)
    return l10n('dateFormat', {
        day = t.day,
        month = l10n('month' .. t.month),
        monthInGenitive = l10n('monthInGenitive' .. t.month),
        year = t.year,
        era = eraName(t.era),
        eraYear = t.eraYear,
    })
end

local function eraYearFormat(t)
    if not t.era then return t.eraYear end
    return l10n('eraYearFormat', { era = eraName(t.era), year = t.eraYear })
end

local function formatEpochTime(formatStr, timestamp)
    timestamp = timestamp or epochTime()

    local t = {}
    local day = math.floor(timestamp / time.day)
    t.year = math.floor(day / daysInYear)
    t.yday = day % daysInYear + 1
    t.wday = (day + firstWeekday - 1) % daysInWeek + 1
    t.eraYear = t.year
    if #eras > 0 then
        local era = getEra(t.year)
        t.era = eras[era].name
        t.eraYear = getEraYear(era, t.year)
    end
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
        if tag == '%EC' then return eraName(t.era) end
        if tag == '%Ey' then return t.eraYear end
        if tag == '%EY' then return eraYearFormat(t) end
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

    local res, _ = string.gsub(formatStr or '%c', '%%E?.', replFn)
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
    -- Era tags are named as in `strftime`: `%EC` is the era name, `%Ey` the year in the era and `%EY` both; `*t` also has `era` (see `eraName`) and `eraYear`. Show the player `eraYear` or `%EY`: `year` counts as the Year global variable does.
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
    -- Supports the era tags of `formatGameTime`.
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
    daysInWeek = daysInWeek,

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
        return l10n('weekday' .. ((d-1) % daysInWeek + 1))
    end,

    --- The name of an era to show to the player
    -- @function [parent=#calendar] eraName
    -- @param #string era the name of the era in calendar.yaml, as in `era` of `formatGameTime('*t')`
    -- @return #string
    eraName = eraName,

    --- Eras of the calendar in order, empty if it has none. Each era is a table with `name` (see `eraName`) and `years`, its first and last years by the era's own numbering; `math.huge` marks an open end, and an era whose first year is larger than the last one counts down.
    -- @field [parent=#calendar] #list<#table> eras
    eras = erasCopy,

    --- The name of the era in which the Year global variable counts (nil if the calendar has no eras)
    -- @field [parent=#calendar] #string currentEra
    currentEra = calendarData.currentEra,
}

