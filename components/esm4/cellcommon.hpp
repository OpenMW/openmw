#ifndef ESM4_CELLCOMMON_H
#define ESM4_CELLCOMMON_H

#include <cstdint>

namespace ESM4
{
    enum MusicType : std::uint32_t
    {
        MusicType_Default = 0,
        MusicType_Public = 1,
        MusicType_Dungeon = 2,
        MusicType_Unknown = 3,
    };
}

#endif // ESM4_CELLCOMMON_H
