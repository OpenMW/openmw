#ifndef OPENMW_MWESSIMPORT_IMPORTDIAL_H
#define OPENMW_MWESSIMPORT_IMPORTDIAL_H

#include <cstdint>

namespace ESM
{
    class ESMReader;
}

namespace MWESSImport
{

    struct DIAL
    {
        int32_t mIndex; // Journal index

        void load(ESM::ESMReader& esm);
    };

}

#endif
