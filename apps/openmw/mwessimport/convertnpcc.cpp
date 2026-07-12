#include "convertnpcc.hpp"

#include "convertinventory.hpp"

namespace MWESSImport
{

    void convertNPCC(const NPCC& npcc, ESM::NpcState& npcState)
    {
        npcState.mNpcStats.mDisposition = npcc.mNPDT.mDisposition;
        npcState.mNpcStats.mReputation = npcc.mNPDT.mReputation;

        convertInventory(npcc.mInventory, npcState.mInventory);
    }
}
