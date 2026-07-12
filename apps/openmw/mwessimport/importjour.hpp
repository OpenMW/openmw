#ifndef OPENMW_MWESSIMPORT_IMPORTJOUR_H
#define OPENMW_MWESSIMPORT_IMPORTJOUR_H

#include <string>

namespace ESM
{
    class ESMReader;
}

namespace MWESSImport
{

    /// Journal
    struct JOUR
    {
        // The entire journal, in HTML
        std::string mText;

        void load(ESM::ESMReader& esm);
    };

}

#endif
