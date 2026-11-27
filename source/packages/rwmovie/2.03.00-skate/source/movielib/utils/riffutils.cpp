// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::RIFFUtils: reads RIFF chunk headers and four character codes (little-endian) from a memory buffer.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (Skate 2, rwmovie
/// 3.01.01, has the same file).

#include "rwmovie/utils/riffutils.h"

#include <string.h>

#if defined(EA_PLATFORM_XENON)
#include "endian/big/endian.h"
#else
#include "endian/endian.h"      // the host's byte order (big/ or little/endian.h)
#endif

namespace rw {
namespace movie {

/**
  \brief Reads the 8-byte header of a RIFF chunk and converts its code and size from little-endian.
  \param buffer       Read cursor; advanced past the header.
  \param bufferSize   Bytes left at the cursor; reduced by the header's size.
  \param riffHeader   Receives the header.
  \return             False, reading nothing, when fewer than 8 bytes are left.
*/
// 0x83CF3E10
bool RIFFUtils::ReadRIFFChunkHeader(void *&buffer, unsigned int &bufferSize, RIFFUtils::RIFFChunkHeader &riffHeader)
{
    if (bufferSize >= sizeof(RIFFUtils::RIFFChunkHeader))
    {
        memcpy(&riffHeader, buffer, sizeof(RIFFUtils::RIFFChunkHeader));
        buffer = static_cast<unsigned char *>(buffer) + sizeof(RIFFUtils::RIFFChunkHeader);
        bufferSize -= sizeof(RIFFUtils::RIFFChunkHeader);

        riffHeader.fourCC = EA::Endian::little_endian(riffHeader.fourCC);
        riffHeader.size = EA::Endian::little_endian(riffHeader.size);
        return true;
    }
    return false;
}


/**
  \brief Reads a four character code and converts it from little-endian.
  \param buffer       Read cursor; advanced past the code.
  \param bufferSize   Bytes left at the cursor; reduced by 4.
  \param fourCC       Receives the code.
  \return             False, reading nothing, when fewer than 4 bytes are left.
*/
// 0x83CF3EB8
bool RIFFUtils::ReadFOURCC(void *&buffer, unsigned int &bufferSize, unsigned int &fourCC)
{
    if (bufferSize >= sizeof(unsigned int))
    {
        memcpy(&fourCC, buffer, sizeof(unsigned int));
        buffer = static_cast<unsigned char *>(buffer) + sizeof(unsigned int);
        bufferSize -= sizeof(unsigned int);

        fourCC = EA::Endian::little_endian(fourCC);
        return true;
    }
    return false;
}

} // namespace movie
} // namespace rw
