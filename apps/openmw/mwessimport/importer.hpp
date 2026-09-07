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
        Importer(ToUTF8::Utf8Encoder* encoder);

        void run(
            const std::filesystem::path& essfile, const std::filesystem::path& outfile, Loading::Listener* listener);

        void compare(Loading::Listener* listener);

    private:
        ToUTF8::Utf8Encoder* mEncoder;
    };

}

#endif
