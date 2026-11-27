// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's raw bit writer (RAW_BUFFER): bits are gathered most significant first in a 32-bit word that is
/// written out big-endian whenever it fills (the frame header's raw part and the Huffman token partition).
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names are
/// Skate 2's).

#include "vp6/type_aliases.h"

#include "../../decode/cmn/rawbuffer.h"

/// Bits in the word being assembled.
#define RAW_WORD_BITS       32

/**
  \brief Writes the assembled word to the buffer, most significant byte first.
  \param buf  The bit buffer.
*/
// 0x83CF3C68 (map: inline)
inline void WriteLongToBuffer(RAW_BUFFER *buf)
{
    buf->Buffer[buf->pos++] = (UINT8)(buf->DataBlock >> 24);
    buf->Buffer[buf->pos++] = (UINT8)((buf->DataBlock >> 16) & 0xFF);
    buf->Buffer[buf->pos++] = (UINT8)((buf->DataBlock >> 8) & 0xFF);
    buf->Buffer[buf->pos++] = (UINT8)buf->DataBlock;
}

/**
  \brief Starts writing bits at the start of a buffer.
  \param buf     The bit buffer.
  \param Buffer  The memory to write to.
*/
// 0x83CF3CD0
void InitAddRawBitsToBuffer(RAW_BUFFER *buf, unsigned char *Buffer)
{
    buf->Buffer = Buffer;
    buf->DataBlock = 0;
    buf->byte_bit_offset = RAW_WORD_BITS;
    buf->pos = 0;
}

/**
  \brief Adds the low bits of a value, most significant first.
  \param buf   The bit buffer.
  \param data  The value (no bits above the low bits may be set).
  \param bits  How many bits to add (1 .. 32).
*/
// 0x83CF3CF0
void AddRawBitsToBuffer(RAW_BUFFER *buf, UINT32 data, UINT32 bits)
{
    buf->byte_bit_offset -= bits;
    if (buf->byte_bit_offset < 0)
    {
        // The word is full: the bits that fit end it, the rest start the next one
        buf->DataBlock |= data >> -buf->byte_bit_offset;
        WriteLongToBuffer(buf);
        buf->DataBlock = 0;
        buf->byte_bit_offset += RAW_WORD_BITS;
    }

    buf->DataBlock |= data << buf->byte_bit_offset;
}

/**
  \brief Ends the bits: writes the bytes of the word that hold bits (the last one padded with zeros) and starts a
         new word.
  \param buf  The bit buffer.
*/
// 0x83CF3DA8
void EndAddRawBitsToBuffer(RAW_BUFFER *buf)
{
    UINT8 shift;

    for (shift = 24; buf->byte_bit_offset < RAW_WORD_BITS; shift -= 8)
    {
        buf->Buffer[buf->pos++] = (UINT8)(buf->DataBlock >> shift);
        buf->byte_bit_offset += 8;
    }

    buf->byte_bit_offset = RAW_WORD_BITS;
    buf->DataBlock = 0;
}
