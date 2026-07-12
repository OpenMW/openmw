#include "importcntc.hpp"

#include <components/esm3/esmreader.hpp>
#include <cstdint>

namespace MWESSImport
{

    void CNTC::load(ESM::ESMReader& esm)
    {
        mIndex = 0;
        esm.getHNT(mIndex, "INDX");

        mInventory.load(esm);
    }

}
