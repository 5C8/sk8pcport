// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::RIFFUtils: reads RIFF chunk headers and four character codes from a memory buffer.

#ifndef RWMOVIE_UTILS_RIFFUTILS_H
#define RWMOVIE_UTILS_RIFFUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace movie {

/// Static helpers to read the little-endian values of a RIFF file (the base class of AVIUtils) from a memory
/// buffer. Both take the read cursor and the bytes left in the buffer by reference and advance them; they return
/// false, leaving both unchanged, when fewer bytes than the value needs are left.
class RIFFUtils
{
public:
    /// Header of a RIFF chunk: the four character code, readable as characters or as one number (the same four
    /// bytes, so the characters are reversed once ReadRIFFChunkHeader has swapped them), and the size of the
    /// chunk's data in bytes.
    struct RIFFChunkHeader
    {
        union
        {
            char fourCCstr[4];
            unsigned int fourCC;
        };
        unsigned int size;
    };

    // Reads a four character code: 4 bytes, byte-swapped.
    static bool ReadFOURCC(void *&buffer, unsigned int &bytesLeft, unsigned int &fourCC);

    // Reads the 8 bytes of a chunk header; fourCC and size are byte-swapped.
    static bool ReadRIFFChunkHeader(void *&buffer, unsigned int &bytesLeft, RIFFUtils::RIFFChunkHeader &header);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_UTILS_RIFFUTILS_H
