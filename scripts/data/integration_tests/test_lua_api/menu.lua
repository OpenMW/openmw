local testing = require('testing_util')
local core = require('openmw.core')
local matchers = require('matchers')
local core = require('openmw.core')
local menu = require('openmw.menu')
local storage = require('openmw.storage')
local ui = require('openmw.ui')
local util = require('openmw.util')

testing.registerMenuTest('named cursors', function()
    local options = {
        name = 'test_lua_api_cursor',
        path = 'textures/omw_mouse_emulation_cursor.dds',
        size = util.vector2(32, 32),
        hotspot = util.vector2(0, 0),
    }
    local original = ui.cursor(options)
    testing.expectEqual(original.name, options.name)
    testing.expectEqual(pcall(function() original.name = 'changed' end), false)

    ui.setCursor(original)
    coroutine.yield()
    testing.expectEqual(ui.getCursor(), original)

    options.hotspot = util.vector2(7, 0)
    local replacement = ui.cursor(options)
    testing.expectEqual(replacement, original)
    coroutine.yield()
    testing.expectEqual(ui.getCursor().hotspot, options.hotspot)

    -- Old handles still refer to the latest registration of their name.
    ui.setCursor(original)
    coroutine.yield()
    testing.expectEqual(ui.getCursor().hotspot, replacement.hotspot)

    options.name = 'test_lua_api_other_cursor'
    testing.expectEqual(ui.cursor(options) == original, false)
    options.name = nil
    local anonymous = ui.cursor(options)
    testing.expectEqual(anonymous == ui.cursor(options), false)
    testing.expectEqual(type(anonymous.name), 'string')

    ui.setCursor(nil)
    coroutine.yield()

    local previousMode = ui.getCursorMode()
    local previousPosition = ui.getCursorPosition()
    local element = ui.create {
        type = ui.TYPE.Widget,
        layer = 'Debug',
        props = { size = util.vector2(100, 100), pointer = original.name },
        content = ui.content {
            { type = ui.TYPE.Widget, props = { size = util.vector2(100, 100) } },
        },
    }
    ui.setCursorMode(ui.CursorMode.FREE)
    ui.setCursorPosition(util.vector2(20, 20))
    coroutine.yield()
    testing.expectEqual(ui.getCursor(), replacement)

    -- The cursor resource property takes precedence over the string property
    element.layout.props.cursor = anonymous
    element:update()
    coroutine.yield()
    testing.expectEqual(ui.getCursor(), anonymous)

    -- MyGUI must also remember the new cursor when focus moves to a widget with the previous cursor.
    local otherElement = ui.create {
        type = ui.TYPE.Widget,
        layer = 'Debug',
        props = {
            position = util.vector2(150, 0),
            size = util.vector2(100, 100),
            pointer = original.name,
        },
    }
    ui.setCursorPosition(util.vector2(170, 20))
    coroutine.yield()
    testing.expectEqual(ui.getCursor(), replacement)

    otherElement:destroy()
    element:destroy()
    ui.setCursorPosition(previousPosition)
    ui.setCursorMode(previousMode)
    coroutine.yield()
end)

testing.registerMenuTest('setCursor should reject a record', function()
    testing.expectEqual(pcall(ui.setCursor, core.magic.effects.records.fortifyhealth), false)
end)

testing.setSetupGlobalTest(function()
    menu.newGame({bypass = true})
    coroutine.yield()
end)

testing.registerMenuTest('save and load', function()
    menu.newGame()
    coroutine.yield()
    menu.saveGame('save and load')
    coroutine.yield()

    local directorySaves = {}
    directorySaves['save_and_load.omwsave'] = {
        playerName = '',
        playerLevel = 1,
        timePlayed = 0,
        description = 'save and load',
        contentFiles = {
            'builtin.omwscripts',
            'template.omwgame',
            'landracer.omwaddon',
            'the_hub.omwaddon',
            'mwscript.omwaddon',
            'test_lua_api.omwscripts',
        },
        creationTime = matchers.isAny(),
    }
    local expectedAllSaves = {}
    expectedAllSaves[' - 1'] = directorySaves

    testing.expectThat(menu.getAllSaves(), matchers.equalTo(expectedAllSaves))

    menu.loadGame(' - 1', 'save_and_load.omwsave')
    coroutine.yield()

    menu.deleteGame(' - 1', 'save_and_load.omwsave')
    testing.expectThat(menu.getAllSaves(), matchers.equalTo({}))
end)

testing.registerMenuTest('weather pointers remain valid in a new game', function()
    menu.newGame({ bypass = true })
    coroutine.yield()
    local record = core.weather.records[1]
    local name = record.name
    local stringRep = tostring(record)
    coroutine.yield()
    menu.newGame({ bypass = true })
    coroutine.yield()
    testing.expectEqual(record.name, name)
    testing.expectEqual(tostring(record), stringRep)
end)

testing.registerMenuTest('load while teleporting', function()
    menu.newGame()
    coroutine.yield()

    testing.runGlobalTest('load while teleporting - init player')

    menu.saveGame('load while teleporting')
    coroutine.yield()

    testing.runGlobalTest('load while teleporting - teleport')

    menu.loadGame(' - 1', 'load_while_teleporting.omwsave')
    coroutine.yield()

    menu.deleteGame(' - 1', 'load_while_teleporting.omwsave')
end)

testing.registerMenuTest('dynamic record held by menu', function()
    menu.newGame({bypass = true})
    coroutine.yield()

    testing.runGlobalTest('dynamic record held by menu - create spell')
    local spellId = storage.globalSection('TestDynamicRecord'):get('spellId')
    local spell = core.magic.spells.records[spellId]
    testing.expectEqual(spell.name, 'Spell held by a menu script')

    menu.newGame({bypass = true})
    coroutine.yield()

    testing.expectEqual(core.magic.spells.records[spellId], nil)
    testing.expectEqual(tostring(spell), 'expired record')
    testing.expectEqual(pcall(function() return spell.name end), false)
end)

return {
    engineHandlers = {
        onFrame = testing.makeUpdateMenu(),
    },
    eventHandlers = testing.menuEventHandlers,
}
