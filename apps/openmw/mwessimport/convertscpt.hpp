#ifndef OPENMW_MWESSIMPORT_CONVERTSCPT_H
#define OPENMW_MWESSIMPORT_CONVERTSCPT_H

#include <components/esm3/globalscript.hpp>

#include "importscpt.hpp"

namespace MWESSImport
{

    void convertSCPT(const SCPT& scpt, ESM::GlobalScript& out);

}

#endif
