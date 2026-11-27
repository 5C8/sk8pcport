// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::CCUtils: builders of the four and two character codes of RIFF/AVI files.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (class from the
/// Skate 2 PDB; the out-of-line copies are in aviutils.obj and movieencoder_avi.obj; parameter names are
/// reconstructions).

#ifndef RWMOVIE_UTILS_CCUTILS_H
#define RWMOVIE_UTILS_CCUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace movie {

/// Four character codes as they are stored in a RIFF file: the first character in the low byte, so a code compares
/// with the little-endian word read from the file. A "movi" chunk code holds a two character stream number
/// ("00", "01") in its low half and a two character stream ID ("dc", "wb") in its high half.
class CCUtils
{
public:
    // 0x839D8C30
    static unsigned int MakeFOURCC(unsigned char char0, unsigned char char1, unsigned char char2, unsigned char char3)
    {
        return char0 | (char1 << 8) | (char2 << 16) | (char3 << 24);
    }

    // 0x839D8C48
    static unsigned short MakeTWOCC(unsigned char char0, unsigned char char1)
    {
        return static_cast<unsigned short>((char1 << 8) | char0);
    }

    // 0x839D9AC0
    static unsigned int MakeStreamFOURCC(unsigned char number0, unsigned char number1, unsigned short streamID)
    {
        return number0 | (number1 << 8) | (streamID << 16);
    }

    // Not in this binary (declared as in Skate 2).
    static unsigned short GetStreamNumber(unsigned int);

    // 0x839D8C58
    static unsigned short GetStreamID(unsigned int fourCC)
    {
        return static_cast<unsigned short>(fourCC >> 16);
    }
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_UTILS_CCUTILS_H
