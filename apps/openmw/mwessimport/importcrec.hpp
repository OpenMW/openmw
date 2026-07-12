#ifndef OPENMW_MWESSIMPORT_CREC_H
#define OPENMW_MWESSIMPORT_CREC_H

#include "importinventory.hpp"
#include <components/esm3/aipackage.hpp>
#include <cstdint>

namespace ESM
{
    class ESMReader;
}

namespace MWESSImport
{

    /// Creature changes
    struct CREC
    {
        int32_t mIndex;

        Inventory mInventory;
        ESM::AIPackageList mAiPackages;

        void load(ESM::ESMReader& esm);
    };

}

#endif
