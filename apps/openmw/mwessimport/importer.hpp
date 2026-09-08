#ifndef OPENMW_MWESSIMPORT_IMPORTER_H
#define OPENMW_MWESSIMPORT_IMPORTER_H

#include <istream>
#include <memory>

#include <components/esm3/esmreader.hpp>
#include <components/esm3/savedgame.hpp>

#include <components/loadinglistener/loadinglistener.hpp>

#include <components/toutf8/toutf8.hpp>

namespace MWESSImport
{

    class Importer
    {
    public:
        static ESM::SavedGame getProfile(ESM::ESMReader& esm);

        static std::unique_ptr<std::istream> run(ESM::ESMReader& esm, Loading::Listener& listener);
    };

}

#endif
