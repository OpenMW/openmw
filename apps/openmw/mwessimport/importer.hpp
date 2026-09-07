#ifndef OPENMW_MWESSIMPORT_IMPORTER_H
#define OPENMW_MWESSIMPORT_IMPORTER_H

#include <filesystem>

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

        static void run(ESM::ESMReader& esm, const std::filesystem::path& outfile, Loading::Listener* listener);
    };

}

#endif
