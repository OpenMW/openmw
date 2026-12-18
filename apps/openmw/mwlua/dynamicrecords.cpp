#include "dynamicrecords.hpp"

namespace MWLua
{
    namespace
    {
        // Registry keys: addresses, so they can't collide with anything else in the registry.
        const char sDynamicRecordsKey = 0;
        const char sExpiredRecordMetatableKey = 0;

        void* registryKey(const char& key)
        {
            return const_cast<char*>(&key);
        }

        void pushRegistryValue(lua_State* state, const char& key)
        {
            lua_pushlightuserdata(state, registryKey(key));
            lua_rawget(state, LUA_REGISTRYINDEX);
        }

        void copyTopToRegistry(lua_State* state, const char& key)
        {
            lua_pushlightuserdata(state, registryKey(key));
            lua_pushvalue(state, -2);
            lua_rawset(state, LUA_REGISTRYINDEX);
        }

        void pushRegistryTableOrCreate(lua_State* state, const char& key, void (*pushNewTable)(lua_State*))
        {
            pushRegistryValue(state, key);
            if (lua_istable(state, -1))
                return;
            lua_pop(state, 1);
            pushNewTable(state);
            copyTopToRegistry(state, key);
        }

        // Weak keys: a record no script holds any more drops out of the set on its own.
        void pushNewWeakKeyedTable(lua_State* state)
        {
            lua_newtable(state);
            lua_newtable(state);
            lua_pushstring(state, "k");
            lua_setfield(state, -2, "__mode");
            lua_setmetatable(state, -2);
        }

        int raiseExpiredRecordError(lua_State* state)
        {
            return luaL_error(state, "Record no longer exists: it was created in a game that has ended");
        }

        int expiredRecordToString(lua_State* state)
        {
            lua_pushstring(state, "expired record");
            return 1;
        }

        void pushNewExpiredRecordMetatable(lua_State* state)
        {
            lua_newtable(state);
            lua_pushcfunction(state, raiseExpiredRecordError);
            lua_setfield(state, -2, "__index");
            lua_pushcfunction(state, raiseExpiredRecordError);
            lua_setfield(state, -2, "__newindex");
            lua_pushcfunction(state, expiredRecordToString);
            lua_setfield(state, -2, "__tostring");
        }
    }

    void expireWhenGameEnds(lua_State* state, int recordIndex)
    {
        lua_pushvalue(state, recordIndex);
        pushRegistryTableOrCreate(state, sDynamicRecordsKey, pushNewWeakKeyedTable);
        lua_insert(state, -2);
        lua_pushboolean(state, 1);
        lua_rawset(state, -3);
        lua_pop(state, 1);
    }

    void expireDynamicRecords(lua_State* state)
    {
        pushRegistryValue(state, sDynamicRecordsKey);
        if (!lua_istable(state, -1))
        {
            lua_pop(state, 1);
            return;
        }
        pushRegistryTableOrCreate(state, sExpiredRecordMetatableKey, pushNewExpiredRecordMetatable);
        lua_pushnil(state);
        while (lua_next(state, -3) != 0)
        {
            lua_pop(state, 1);
            // Code that reads the pointer without a type check gets null instead of freed memory.
            *static_cast<void**>(sol::detail::align_usertype_pointer(lua_touserdata(state, -1))) = nullptr;
            lua_pushvalue(state, -2);
            lua_setmetatable(state, -2);
        }
        lua_pop(state, 2);

        lua_pushlightuserdata(state, registryKey(sDynamicRecordsKey));
        lua_pushnil(state);
        lua_rawset(state, LUA_REGISTRYINDEX);
    }
}
