/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

  Copyright (C) 2019, 2020 cc9cii

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.

  cc9cii cc9c@iinet.net.au
*/
#ifndef OPENMW_COMPONENTS_FG_STREAM_H
#define OPENMW_COMPONENTS_FG_STREAM_H

#include <algorithm>
#include <cstddef>
#include <span>
#include <string>
#include <type_traits>
#include <vector>

#include <components/files/binarystream.hpp>

namespace Fg
{
    enum class FileType
    {
        Unknown,
        Ctl,
        Egm,
        Egt,
        Tri
    };

    class Stream : public Files::BinaryStream
    {
    public:
        using Files::BinaryStream::BinaryStream;
        using Files::BinaryStream::read;

        // The 8 character magic number at the start of every file, e.g. "FRTRI003"
        FileType readFileType();

        std::string readString();

        template <typename T>
        T read()
        {
            T value;
            read(value);
            return value;
        }

        template <typename T>
        void readArray(std::vector<T>& values, std::size_t count)
        {
            while (count > 0)
            {
                const std::size_t chunk = std::min<std::size_t>(count, 65536);
                const std::size_t start = values.size();
                values.resize(start + chunk);
                Files::BinaryStream::readArray(std::span(values.data() + start, chunk));
                count -= chunk;
            }
        }

        void skip(std::size_t length);

        void checkRead(std::size_t length);
    };
}

#endif
