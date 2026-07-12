#ifndef OPENMW_MWESSIMPORT_IMPORTSCRI_H
#define OPENMW_MWESSIMPORT_IMPORTSCRI_H

#include <components/esm3/variant.hpp>

#include <cstdint>
#include <vector>

namespace ESM
{
    class ESMReader;
}

namespace MWESSImport
{

    /// Local variable assignments for a running script
    struct SCRI
    {
        std::string mScript;

        std::vector<short> mShorts;
        std::vector<int> mLongs;
        std::vector<float> mFloats;

        void load(ESM::ESMReader& esm);
    };

}

#endif
