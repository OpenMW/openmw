#include "dynamicrecords.hpp"

#include <components/esm3/loadacti.hpp>
#include <components/esm3/loadalch.hpp>
#include <components/esm3/loadappa.hpp>
#include <components/esm3/loadarmo.hpp>
#include <components/esm3/loadbook.hpp>
#include <components/esm3/loadclas.hpp>
#include <components/esm3/loadclot.hpp>
#include <components/esm3/loadcont.hpp>
#include <components/esm3/loadcrea.hpp>
#include <components/esm3/loaddoor.hpp>
#include <components/esm3/loadench.hpp>
#include <components/esm3/loadingr.hpp>
#include <components/esm3/loadlevlist.hpp>
#include <components/esm3/loadligh.hpp>
#include <components/esm3/loadlock.hpp>
#include <components/esm3/loadmisc.hpp>
#include <components/esm3/loadnpc.hpp>
#include <components/esm3/loadprob.hpp>
#include <components/esm3/loadrepa.hpp>
#include <components/esm3/loadspel.hpp>
#include <components/esm3/loadstat.hpp>
#include <components/esm3/loadweap.hpp>

#include "../mwbase/environment.hpp"
#include "../mwworld/esmstore.hpp"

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

        template <class T>
        bool isDynamic(const T& record)
        {
            const MWWorld::Store<T>& store = MWBase::Environment::get().getESMStore()->get<T>();
            // A dynamic record can override a static one with the same id; the static one stays valid.
            return store.isDynamic(record.mId) && store.search(record.mId) == &record;
        }
    }

    template <class T>
    int pushRecord(lua_State* state, const T* record)
    {
        sol::stack::push<sol::detail::as_pointer_tag<const T>>(state, record);
        if (record == nullptr || !isDynamic(*record))
            return 1;
        pushRegistryTableOrCreate(state, sDynamicRecordsKey, pushNewWeakKeyedTable);
        lua_pushvalue(state, -2);
        lua_pushboolean(state, 1);
        lua_rawset(state, -3);
        lua_pop(state, 1);
        return 1;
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

    template int pushRecord(lua_State*, const ESM::Activator*);
    template int pushRecord(lua_State*, const ESM::Apparatus*);
    template int pushRecord(lua_State*, const ESM::Armor*);
    template int pushRecord(lua_State*, const ESM::Book*);
    template int pushRecord(lua_State*, const ESM::Class*);
    template int pushRecord(lua_State*, const ESM::Clothing*);
    template int pushRecord(lua_State*, const ESM::Container*);
    template int pushRecord(lua_State*, const ESM::Creature*);
    template int pushRecord(lua_State*, const ESM::CreatureLevList*);
    template int pushRecord(lua_State*, const ESM::Door*);
    template int pushRecord(lua_State*, const ESM::Enchantment*);
    template int pushRecord(lua_State*, const ESM::Ingredient*);
    template int pushRecord(lua_State*, const ESM::ItemLevList*);
    template int pushRecord(lua_State*, const ESM::Light*);
    template int pushRecord(lua_State*, const ESM::Lockpick*);
    template int pushRecord(lua_State*, const ESM::Miscellaneous*);
    template int pushRecord(lua_State*, const ESM::NPC*);
    template int pushRecord(lua_State*, const ESM::Potion*);
    template int pushRecord(lua_State*, const ESM::Probe*);
    template int pushRecord(lua_State*, const ESM::Repair*);
    template int pushRecord(lua_State*, const ESM::Spell*);
    template int pushRecord(lua_State*, const ESM::Static*);
    template int pushRecord(lua_State*, const ESM::Weapon*);
}
