/*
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

  This version was altered from the original source for OpenMW and OSG.
*/
#include "stream.hpp"

#include <cstdint>
#include <stdexcept>

namespace Fg
{
    std::string Stream::readFileType()
    {
        std::string fileType(8, '\0');
        Files::BinaryStream::readArray(std::span(fileType.data(), fileType.size()));
        return fileType;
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
}
