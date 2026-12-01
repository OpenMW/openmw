#ifndef OPENMW_LUAUI_RESOURCES
#define OPENMW_LUAUI_RESOURCES

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <osg/Vec2f>

#include <components/misc/strings/algorithm.hpp>
#include <components/vfs/pathutil.hpp>

namespace VFS
{
    class Manager;
}

namespace LuaUi
{
    struct TextureData
    {
        VFS::Path::Normalized mPath;
        osg::Vec2f mOffset;
        osg::Vec2f mSize;
    };

    // will have more/different data when automated atlasing is supported
    using TextureResource = TextureData;

    struct CursorData
    {
        VFS::Path::Normalized mPath;
        osg::Vec2f mSize;
        osg::Vec2f mHotspot;
        double mRotation = 0;
        std::string mName;
        bool mPersistent = false;

        bool operator==(const CursorData& other) const
        {
            return mName == other.mName && mPersistent == other.mPersistent;
        }

        static std::string resourceName(std::string_view name, bool menu)
        {
            // MyGUI and SDL share a namespace, whereas Lua cursor names belong to MENU or PLAYER.
            return std::string(menu ? "lua_menu_cursor_" : "lua_game_cursor_") + std::string(name);
        }

        std::string resourceName() const { return resourceName(mName, mPersistent); }
    };

    using CursorResource = CursorData;

    class ResourceManager
    {
    public:
        std::shared_ptr<TextureResource> registerTexture(TextureData data)
        {
            TextureResources& list = mTextures[data.mPath];
            list.push_back(std::make_shared<TextureResource>(std::move(data)));
            return list.back();
        }

        std::shared_ptr<CursorResource> registerCursor(CursorData data)
        {
            if (data.mName.empty())
            {
                do
                    data.mName = "lua_cursor_" + std::to_string(++mNextCursorId);
                while (findCursor(data.mName, false));
            }
            auto cursor = std::make_shared<CursorResource>(std::move(data));
            mCursors.insert_or_assign(cursor->resourceName(), cursor);
            return cursor;
        }

        std::vector<std::string> cursorNames() const
        {
            std::vector<std::string> result;
            result.reserve(mCursors.size());
            for (const auto& [_, cursor] : mCursors)
                result.push_back(cursor->resourceName());
            return result;
        }

        std::vector<std::string> gameCursorNames() const
        {
            std::vector<std::string> result;
            for (const auto& [_, cursor] : mCursors)
            {
                if (!cursor->mPersistent)
                    result.push_back(cursor->resourceName());
            }
            return result;
        }

        std::shared_ptr<CursorResource> findCursor(std::string_view name) const
        {
            if (auto it = mCursors.find(name); it != mCursors.end())
                return it->second;
            return nullptr;
        }

        std::shared_ptr<CursorResource> findCursor(std::string_view name, bool menu) const
        {
            if (!menu)
            {
                if (auto cursor = findCursor(CursorResource::resourceName(name, false)))
                    return cursor;
            }
            return findCursor(CursorResource::resourceName(name, true));
        }

        void clear()
        {
            mTextures.clear();
            mCursors.clear();
        }

        void clearGameResources()
        {
            mTextures.clear();
            std::erase_if(mCursors, [](const auto& entry) { return !entry.second->mPersistent; });
        }

    private:
        using TextureResources = std::vector<std::shared_ptr<TextureResource>>;
        using CursorResources = std::unordered_map<std::string, std::shared_ptr<CursorResource>,
            Misc::StringUtils::StringHash, std::equal_to<>>;
        std::unordered_map<VFS::Path::Normalized, TextureResources, VFS::Path::Hash> mTextures;
        CursorResources mCursors;
        std::size_t mNextCursorId = 0;
    };
}

#endif // OPENMW_LUAUI_LAYERS
