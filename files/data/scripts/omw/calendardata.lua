-- Reads calendar.yaml for the engine and openmw_aux.calendar.
local content = require('openmw.content')
local markup = require('openmw.markup')

return {
    engineHandlers = {
        onContentFilesLoaded = function()
            content._setCalendar(markup.loadYaml('calendar.yaml'))
        end,
    },
}
