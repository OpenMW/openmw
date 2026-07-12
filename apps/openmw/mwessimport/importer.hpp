#ifndef OPENMW_MWESSIMPORT_IMPORTER_H
#define OPENMW_MWESSIMPORT_IMPORTER_H

#include <filesystem>

#include <components/loadinglistener/loadinglistener.hpp>

#include <components/toutf8/toutf8.hpp>

namespace MWESSImport
{

    class Importer
    {
    public:
        Importer(
            const std::filesystem::path& essfile, const std::filesystem::path& outfile, ToUTF8::Utf8Encoder* encoder);

        void run(Loading::Listener* listener);

        void compare(Loading::Listener* listener);

    private:
        std::filesystem::path mEssFile;
        std::filesystem::path mOutFile;
        ToUTF8::Utf8Encoder* mEncoder;
    };

}

#endif
