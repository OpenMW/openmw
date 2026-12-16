local ui = require('openmw.ui')
local util = require('openmw.util')

-- Match the cursors defined in mygui/openmw_pointer.xml.
local cursors = {
    { 
        name = "arrow",
        path = "textures/tx_cursor.dds",
        hotspot = util.vector2(7, 0),
        size = util.vector2(32, 32)
    },
    { 
        name = "hresize",
        path = "textures/tx_cursormove.dds",
        hotspot = util.vector2(16, 14),
        size = util.vector2(32, 32)
    },
    { 
        name = "vresize",
        path = "textures/tx_cursormove.dds",
        hotspot = util.vector2(17, 16),
        rotation = -math.pi / 2,
        size = util.vector2(32, 32)
    },
    { 
        name = "dresize",
        path = "textures/tx_cursormove.dds",
        hotspot = util.vector2(17, 15),
        rotation = math.pi / 4,
        size = util.vector2(32, 32)
    },
    { 
        name = "dresize2",
        path = "textures/tx_cursormove.dds",
        hotspot = util.vector2(15, 15),
        rotation = -math.pi / 4,
        size = util.vector2(32, 32)
    },
    { 
        name = "drop_ground",
        path = "textures/cursor_drop_ground.dds",
        hotspot = util.vector2(0, 24),
        size = util.vector2(32, 32)
    },
}

for _, cursor in ipairs(cursors) do
    ui.cursor(cursor)
end
