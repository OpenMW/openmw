#ifndef OPENMW_MWESSIMPORT_CONVERTNPCC_H
#define OPENMW_MWESSIMPORT_CONVERTNPCC_H

#include "importnpcc.hpp"

#include <components/esm3/npcstate.hpp>

namespace MWESSImport
{

    void convertNPCC(const NPCC& npcc, ESM::NpcState& npcState);

}

#endif
