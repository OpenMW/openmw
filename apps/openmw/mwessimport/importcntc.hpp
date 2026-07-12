#ifndef OPENMW_MWESSIMPORT_IMPORTCNTC_H
#define OPENMW_MWESSIMPORT_IMPORTCNTC_H

#include "importinventory.hpp"

namespace ESM
{
    class ESMReader;
}

namespace MWESSImport
{

    /// Changed container contents
    struct CNTC
    {
        int32_t mIndex;

        Inventory mInventory;

        void load(ESM::ESMReader& esm);
    };

}
#endif
