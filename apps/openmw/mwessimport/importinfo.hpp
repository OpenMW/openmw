#ifndef OPENMW_MWESSIMPORT_IMPORTINFO_H
#define OPENMW_MWESSIMPORT_IMPORTINFO_H

#include <string>

#include <components/esm/refid.hpp>

namespace ESM
{
    class ESMReader;
}

namespace MWESSImport
{

    struct INFO
    {
        ESM::RefId mInfo;
        std::string mActorRefId;

        void load(ESM::ESMReader& esm);
    };

}

#endif
