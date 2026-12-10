#ifndef MWLUA_DYNAMICRECORDS_H
#define MWLUA_DYNAMICRECORDS_H

#include <sol/sol.hpp>

namespace ESM
{
    struct Activator;
    struct Apparatus;
    struct Armor;
    struct Book;
    struct Class;
    struct Clothing;
    struct Container;
    struct Creature;
    struct CreatureLevList;
    struct Door;
    struct Enchantment;
    struct Ingredient;
    struct ItemLevList;
    struct Light;
    struct Lockpick;
    struct Miscellaneous;
    struct NPC;
    struct Potion;
    struct Probe;
    struct Repair;
    struct Spell;
    struct Static;
    struct Weapon;
}

namespace MWLua
{
    // Dynamic records (created by scripts, spellmaking, alchemy, or loaded from a save) are freed when the game
    // ends, but menu scripts outlive the game and may still hold them.
    template <class T>
    int pushRecord(lua_State* state, const T* record);

    // Makes every record pushed with pushRecord that is no longer in the store raise a Lua error when used.
    void expireDynamicRecords(lua_State* state);

    template <class T>
    struct RecordPusher
    {
        static int push(lua_State* state, const T* record) { return pushRecord(state, record); }
    };
}

namespace sol::stack
{
    template <>
    struct unqualified_pusher<const ESM::Activator*> : MWLua::RecordPusher<ESM::Activator>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Apparatus*> : MWLua::RecordPusher<ESM::Apparatus>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Armor*> : MWLua::RecordPusher<ESM::Armor>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Book*> : MWLua::RecordPusher<ESM::Book>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Class*> : MWLua::RecordPusher<ESM::Class>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Clothing*> : MWLua::RecordPusher<ESM::Clothing>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Container*> : MWLua::RecordPusher<ESM::Container>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Creature*> : MWLua::RecordPusher<ESM::Creature>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::CreatureLevList*> : MWLua::RecordPusher<ESM::CreatureLevList>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Door*> : MWLua::RecordPusher<ESM::Door>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Enchantment*> : MWLua::RecordPusher<ESM::Enchantment>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Ingredient*> : MWLua::RecordPusher<ESM::Ingredient>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::ItemLevList*> : MWLua::RecordPusher<ESM::ItemLevList>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Light*> : MWLua::RecordPusher<ESM::Light>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Lockpick*> : MWLua::RecordPusher<ESM::Lockpick>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Miscellaneous*> : MWLua::RecordPusher<ESM::Miscellaneous>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::NPC*> : MWLua::RecordPusher<ESM::NPC>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Potion*> : MWLua::RecordPusher<ESM::Potion>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Probe*> : MWLua::RecordPusher<ESM::Probe>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Repair*> : MWLua::RecordPusher<ESM::Repair>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Spell*> : MWLua::RecordPusher<ESM::Spell>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Static*> : MWLua::RecordPusher<ESM::Static>
    {
    };
    template <>
    struct unqualified_pusher<const ESM::Weapon*> : MWLua::RecordPusher<ESM::Weapon>
    {
    };
}

#endif // MWLUA_DYNAMICRECORDS_H
