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
#include "stream.hpp"

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <utility>

#include <components/files/utils.hpp>

namespace Fg
{
    FileType Stream::readFileType()
    {
        constexpr std::array<std::pair<std::string_view, FileType>, 4> types{ {
            { "FRCTL001", FileType::Ctl },
            { "FREGM002", FileType::Egm },
            { "FREGT003", FileType::Egt },
            { "FRTRI003", FileType::Tri },
        } };

        std::array<char, 8> type{};
        Files::BinaryStream::readArray(std::span(type));
        const std::string_view typeStr(type.data(), type.size());

        for (auto it = types.begin(); it != types.end(); ++it)
        {
            if (it->first == typeStr)
                return it->second;
        }
        return FileType::Unknown;
    }

    std::string Stream::readString()
    {
        std::vector<char> chars;
        readArray(chars, read<std::uint32_t>());
        if (chars.empty())
            return {};
        if (chars.back() != '\0')
            throw std::runtime_error("Fg::Stream: string is not null terminated");
        return std::string(chars.data(), chars.size() - 1);
    }

    void Stream::skip(std::size_t length)
    {
        mStream->ignore(static_cast<std::streamsize>(length));
        if (static_cast<std::size_t>(mStream->gcount()) != length)
            throw std::runtime_error("Fg::Stream: unexpected end of file");
    }

    void Stream::checkRead(std::size_t length)
    {
        if (Files::getStreamSizeLeft(*mStream) < static_cast<std::streamsize>(length))
            throw std::runtime_error("Fg::Stream: count exceeds remaining size");
    }
}
