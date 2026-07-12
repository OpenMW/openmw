#ifndef OPENMW_MWESSIMPORT_CONVERTCNTC_H
#define OPENMW_MWESSIMPORT_CONVERTCNTC_H

#include "importcntc.hpp"

#include <components/esm3/containerstate.hpp>

namespace MWESSImport
{

    void convertCNTC(const CNTC& cntc, ESM::ContainerState& state);

}

#endif
