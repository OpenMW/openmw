#include <gtest/gtest.h>

#include <components/lua_ui/resources.hpp>

namespace
{
    LuaUi::CursorData cursor(std::string name, bool menu = false)
    {
        LuaUi::CursorData data;
        data.mName = std::move(name);
        data.mPersistent = menu;
        data.mPath = VFS::Path::Normalized("textures/cursor.dds");
        data.mSize = osg::Vec2f(32, 32);
        data.mHotspot = osg::Vec2f(0, 0);
        return data;
    }

    TEST(LuaUiResources, NamedCursorReplacesPreviousRegistration)
    {
        LuaUi::ResourceManager manager;
        auto first = manager.registerCursor(cursor("hand"));
        auto data = cursor("hand");
        data.mPath = VFS::Path::Normalized("textures/replacement.dds");
        data.mHotspot = osg::Vec2f(7, 0);
        auto replacement = manager.registerCursor(data);

        EXPECT_EQ(*first, *replacement);
        EXPECT_EQ(manager.findCursor(first->resourceName()), replacement);
        EXPECT_EQ(replacement->mPath, data.mPath);
        EXPECT_EQ(replacement->mHotspot, data.mHotspot);
        EXPECT_EQ(manager.cursorNames().size(), 1);
    }

    TEST(LuaUiResources, CursorNamesAreScopedToContext)
    {
        LuaUi::ResourceManager manager;
        auto menu = manager.registerCursor(cursor("hand", true));
        auto game = manager.registerCursor(cursor("hand"));

        EXPECT_NE(*menu, *game);
        EXPECT_NE(menu->resourceName(), game->resourceName());
        EXPECT_EQ(manager.findCursor(menu->resourceName()), menu);
        EXPECT_EQ(manager.findCursor(game->resourceName()), game);
        EXPECT_EQ(manager.gameCursorNames(), std::vector<std::string>{ game->resourceName() });

        manager.clearGameResources();
        EXPECT_EQ(manager.findCursor(menu->resourceName()), menu);
        EXPECT_EQ(manager.findCursor(game->resourceName()), nullptr);
    }

    TEST(LuaUiResources, DifferentNamesDoNotDeduplicateIdenticalTextures)
    {
        LuaUi::ResourceManager manager;
        auto first = manager.registerCursor(cursor("first"));
        auto second = manager.registerCursor(cursor("second"));
        EXPECT_NE(*first, *second);
        EXPECT_EQ(manager.cursorNames().size(), 2);
    }

    TEST(LuaUiResources, PlayerFallsBackToMenuCursor)
    {
        LuaUi::ResourceManager manager;
        auto menu = manager.registerCursor(cursor("hand", true));
        EXPECT_EQ(manager.findCursor("hand", false), menu);
        EXPECT_EQ(manager.findCursor("hand", true), menu);
        EXPECT_EQ(manager.findCursor("unregistered", false), nullptr);
    }

    TEST(LuaUiResources, PlayerOverridePreservesMenuCursorAcrossGameCleanup)
    {
        LuaUi::ResourceManager manager;
        auto menu = manager.registerCursor(cursor("hand", true));
        auto game = manager.registerCursor(cursor("hand"));
        EXPECT_EQ(manager.findCursor("hand", false), game);
        EXPECT_EQ(manager.findCursor("hand", true), menu);

        auto replacement = cursor("hand", true);
        replacement.mHotspot = osg::Vec2f(7, 0);
        menu = manager.registerCursor(replacement);
        EXPECT_EQ(manager.findCursor("hand", false), game);
        EXPECT_EQ(manager.findCursor("hand", true), menu);

        // Starting or loading another game removes PLAYER registrations only.
        manager.clearGameResources();
        EXPECT_EQ(manager.findCursor("hand", false), menu);
        EXPECT_EQ(manager.findCursor("hand", true), menu);
        EXPECT_TRUE(manager.gameCursorNames().empty());

        manager.clearGameResources();
        EXPECT_EQ(manager.findCursor("hand", false), menu);

        // A full Lua reload clears MENU registrations as well.
        manager.clear();
        EXPECT_EQ(manager.findCursor("hand", false), nullptr);
        EXPECT_EQ(manager.findCursor("hand", true), nullptr);
    }

    TEST(LuaUiResources, GeneratedPlayerNamesAvoidMenuRegistrations)
    {
        LuaUi::ResourceManager manager;
        auto menu = manager.registerCursor(cursor("lua_cursor_1", true));
        auto game = manager.registerCursor(cursor(""));
        EXPECT_NE(menu->mName, game->mName);
        EXPECT_EQ(manager.findCursor(menu->mName, false), menu);
    }

    TEST(LuaUiResources, GeneratedNamesAvoidRegisteredNames)
    {
        LuaUi::ResourceManager manager;
        auto named = manager.registerCursor(cursor("lua_cursor_1"));
        auto first = manager.registerCursor(cursor(""));
        auto second = manager.registerCursor(cursor(""));
        EXPECT_FALSE(first->mName.empty());
        EXPECT_NE(*named, *first);
        EXPECT_NE(*first, *second);
        EXPECT_EQ(manager.cursorNames().size(), 3);
    }
}
