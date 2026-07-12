#ifndef OPENMW_MWESSIMPORT_CONVERTCREC_H
#define OPENMW_MWESSIMPORT_CONVERTCREC_H

#include "importcrec.hpp"

#include <components/esm3/creaturestate.hpp>

namespace MWESSImport
{

    void convertCREC(const CREC& crec, ESM::CreatureState& state);

}

#endif
