#ifndef OPENMW_TEST_SUITE_FG_WRITER_H
#define OPENMW_TEST_SUITE_FG_WRITER_H

#include <cstdint>
#include <memory>
#include <sstream>
#include <string>

#include <components/files/istreamptr.hpp>

namespace Fg
{
    struct Writer
    {
        std::string mData;

        template <class T>
        void write(T value)
        {
            mData.append(reinterpret_cast<const char*>(&value), sizeof(T));
        }

        void writeString(const std::string& str)
        {
            if (str.empty())
            {
                write<std::uint32_t>(0);
                return;
            }
            write<std::uint32_t>(static_cast<std::uint32_t>(str.size() + 1));
            mData.append(str);
            mData.push_back('\0');
        }

        Files::IStreamPtr makeStream() const { return std::make_unique<std::istringstream>(mData); }
    };
}

#endif
