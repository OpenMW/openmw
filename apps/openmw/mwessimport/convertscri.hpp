#ifndef OPENMW_MWESSIMPORT_CONVERTSCRI_H
#define OPENMW_MWESSIMPORT_CONVERTSCRI_H

#include "importscri.hpp"

#include <components/esm3/locals.hpp>

namespace MWESSImport
{

    /// Convert script variable assignments
    void convertSCRI(const SCRI& scri, ESM::Locals& locals);

}

#endif
