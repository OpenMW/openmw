#include "convertcntc.hpp"

#include "convertinventory.hpp"

namespace MWESSImport
{

    void convertCNTC(const CNTC& cntc, ESM::ContainerState& state)
    {
        convertInventory(cntc.mInventory, state.mInventory);
    }

}
