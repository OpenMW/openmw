-- Reads calendar.yaml for the engine and openmw_aux.calendar.
local content = require('openmw.content')
local markup = require('openmw.markup')

local function isWhole(value)
    return type(value) == 'number' and value % 1 == 0
end

-- What _setCalendar does not check: it rounds the months, and only openmw_aux.calendar uses the weeks and the eras.
local function checkCalendar(calendar)
    for i, days in ipairs(calendar.months or {}) do
        if not isWhole(days) then
            error('Month ' .. i .. ' in calendar.yaml must have a whole number of days')
        end
    end

    local daysInWeek, firstWeekday = calendar.daysInWeek, calendar.firstWeekday
    if not isWhole(daysInWeek) or daysInWeek < 1 then
        error('daysInWeek in calendar.yaml must be a whole number, at least 1')
    end
    if not isWhole(firstWeekday) or firstWeekday < 1 or firstWeekday > daysInWeek then
        error('firstWeekday in calendar.yaml must be a whole number from 1 to daysInWeek')
    end

    local eras = calendar.eras or {}
    local hasCurrentEra = false
    for i, era in ipairs(eras) do
        local years = era.years or {}
        local first, last = years[1], years[2]
        if not era.name then
            error('Era ' .. i .. ' in calendar.yaml must have a name')
        end
        if not isWhole(first) and not (i == 1 and first == math.huge) then
            error('The first year of era ' .. era.name .. ' in calendar.yaml must be whole, or .inf in the first era')
        end
        if not isWhole(last) and not (i == #eras and last == math.huge) then
            error('The last year of era ' .. era.name .. ' in calendar.yaml must be whole, or .inf in the last era')
        end
        if era.name == calendar.currentEra and isWhole(first) and first <= last then
            hasCurrentEra = true
        end
    end
    if not hasCurrentEra and (#eras > 0 or calendar.currentEra) then
        error('currentEra in calendar.yaml must be the name of an era that counts up')
    end
end

return {
    engineHandlers = {
        onContentFilesLoaded = function()
            local calendar = markup.loadYaml('calendar.yaml')
            checkCalendar(calendar)
            content._setCalendar(calendar)
        end,
    },
}
