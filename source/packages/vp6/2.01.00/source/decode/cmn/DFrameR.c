// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Reading of the VP6 frame header: the raw header bits (frame type, quantizer, partitioning), the key frame's
/// version, profile and picture size, and the start of the boolean decoder of the first partition.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's; the asserts sit on the lines whose numbers the binary passes, 138 and 154).

#include "vp6/type_aliases.h"

#include <assert.h>

#include "pbdll.h"

/**
  \brief Starts reading a frame header: loads its first 32 bits, most significant first.
  \param Header  The header reader.
  \param Buffer  The frame data.
*/
// 0x83CD3C08
void InitHeaderBuffer(FRAME_HEADER *Header, unsigned char *Buffer)
{
    Header->buffer = Buffer;
    Header->value = (((((Buffer[0] << 8) + Buffer[1]) << 8) + Buffer[2]) << 8) + Buffer[3];
    Header->bits_available = 32;
    Header->pos = 4;
}

/**
  \brief Reads bits from the frame header, most significant first.
  \param Header        The header reader.
  \param BitsRequired  How many bits (1 .. 32).
  \return              The bits.
*/
// 0x83CD3C50
UINT32 ReadHeaderBits(FRAME_HEADER *Header, UINT32 BitsRequired)
{
    UINT32 pos = Header->pos;
    UINT32 available = Header->bits_available;
    UINT32 value = Header->value;
    UINT8 *Buffer = &Header->buffer[pos];
    UINT32 RetVal = 0;

    if (available < BitsRequired)
    {
        // Take the remaining bits, then reload the next 32.
        BitsRequired -= available;
        RetVal = (value >> (32 - available)) << BitsRequired;
        value = (((((Buffer[0] << 8) + Buffer[1]) << 8) + Buffer[2]) << 8) + Buffer[3];
        available = 32;
        pos += 4;
    }

    RetVal |= value >> (32 - BitsRequired);

    Header->pos = pos;
    Header->bits_available = available - BitsRequired;
    Header->value = value << BitsRequired;
    return RetVal;
}

/*
    Layout of a VP6 frame header as read here.

    Raw bits (ReadHeaderBits), most significant first:
        1   frame type (0: key frame)
        6   quantizer index (DctQMask)
        1   two partitions (MultiStream)
    Key frame only:
        5   version (7)
        2   profile (0)
        1   interlaced
    Then, in both frame types:
        16  offset of the second partition (Buff2Offset)

    So the boolean-coded part starts at byte 4 of a key frame and at byte 3 of an inter frame. It continues
    (VP6_bitread / VP6_DecodeBool on the first partition):
    Key frame:
        8   coded height in macroblocks
        8   coded width in macroblocks
        8   displayed height in macroblocks (not used)
        8   displayed width in macroblocks (not used)
        2   scaling mode (not used)
    Inter frame:
        1   refresh the golden frame (probability 128)
    Both:
        1   tokens are Huffman coded (UseHuffman, probability 128)

    The mode, motion vector and token probability updates follow (decodembs.c VP6_DecodeFrameMbs).

    What the header sets in the decoder instance:
        FrameType           the frame type bit
        MultiStream         the partitions bit
        br                  started on the first partition (VP6_StartDecode)
        Header              advanced past the raw bits
        Buff2Offset         the second partition's offset
        Configuration       Interlaced, and the picture size when the key frame's size differs from the
                            current fragment counts (VP6_InitFrameDetails then rebuilds the frame geometry)
        RefreshGoldenFrame  inter frames only
        UseHuffman          both frame types
        quantizer           FrameQIndex = DctQMask and ThisFrameQuantizerValue = VP6_QThreshTable[DctQMask],
                            then VP6_UpdateQ rebuilds the dequantization tables

    A key frame's version must be 7 and its profile 0 (asserts). The frame size check compares fragment counts,
    so a change of the displayed size alone does not reinitialize the decoder. The partition offset is read for
    both frame types, also when the frame has a single partition.
    Nothing in this function depends on the version or the profile beyond the asserts.


*/

/**
  \brief Reads the frame header: frame type, quantizer index and partitioning; for a key frame also the version
         (7), profile (0), interlacing and picture size (reinitializing the frame geometry when it changed); for an
         inter frame the golden frame refresh flag. Starts the first partition's boolean decoder and reads the token
         coding (Huffman or boolean) and sets the quantizer.
  \param pbi  The decoder instance.
  \return     1.
*/
// 0x83CD3CE0
static BOOL LoadFrameHeader(PB_INSTANCE *pbi)
{
    UINT8 DctQMask;
    FRAME_HEADER *Header = &pbi->Header;
    UINT32 HFragments;
    UINT32 VFragments;
    UINT8 versionNo;
    UINT8 profile;

    pbi->FrameType = (UINT8)ReadHeaderBits(Header, 1);
    DctQMask = (UINT8)ReadHeaderBits(Header, 6);
    pbi->MultiStream = (UINT8)ReadHeaderBits(Header, 1);

    if (pbi->FrameType == 0)
    {
        // Key frame: version and profile of the stream.
        versionNo = (UINT8)ReadHeaderBits(Header, 5);
        assert(versionNo == 7);

        // Only the simple profile (0) is decoded: the advanced profile (3) adds header fields (loop and prediction
        // filter settings) this version of the decoder does not read.











        profile = (UINT8)ReadHeaderBits(Header, 2);
        assert(profile == 0);

        pbi->Configuration.Interlaced = (UINT8)ReadHeaderBits(Header, 1);

        // The boolean-coded header starts after the 4 bytes of raw bits.
        VP6_StartDecode(&pbi->br, Header->buffer + 4);
        pbi->Buff2Offset = ReadHeaderBits(Header, 16);

        // Coded size in macroblocks (rows, then columns), as 8x8 fragments; the display size and scaling mode that
        // follow are not used.
        VFragments = 2 * (UINT8)VP6_bitread(&pbi->br, 8);
        HFragments = 2 * (UINT8)VP6_bitread(&pbi->br, 8);
        VP6_bitread(&pbi->br, 8);
        VP6_bitread(&pbi->br, 8);
        VP6_bitread(&pbi->br, 2);

        if (VFragments != pbi->VFragments || HFragments != pbi->HFragments)
        {
            pbi->Configuration.VideoFrameWidth = HFragments * 8;
            pbi->Configuration.VideoFrameHeight = VFragments * 8;
            VP6_InitFrameDetails(pbi);
        }
    }
    else
    {
        // Inter frame: the boolean-coded header starts after the 3 bytes of raw bits and the partition offset.
        VP6_StartDecode(&pbi->br, Header->buffer + 3);
        pbi->Buff2Offset = ReadHeaderBits(Header, 16);
        pbi->RefreshGoldenFrame = VP6_DecodeBool(&pbi->br, 128);
    }

    pbi->UseHuffman = VP6_DecodeBool(&pbi->br, 128);

    pbi->quantizer->FrameQIndex = DctQMask;
    pbi->quantizer->ThisFrameQuantizerValue = VP6_QThreshTable[DctQMask];
    VP6_UpdateQ(pbi->quantizer);

    return 1;
}

/**
  \brief Reads the header of the frame the decoder was given.
  \param pbi  The decoder instance.
  \return     Nonzero when the header was read.
*/
// 0x83CD3F20
int VP6_LoadFrame(PB_INSTANCE *pbi)
{
    int RetVal = 1;

    if (!LoadFrameHeader(pbi))
        RetVal = 0;

    return RetVal;
}

/**
  \brief Sets the frame type.
  \param pbi     The decoder instance.
  \param FrType  0 for a key frame.
*/
// 0x83CD3F60
void VP6_SetFrameType(PB_INSTANCE *pbi, UINT8 FrType)
{
    pbi->FrameType = FrType;
}

/**
  \brief Returns the frame type.
  \param pbi  The decoder instance.
  \return     0 for a key frame.
*/
// 0x83CD3F68
UINT8 VP6_GetFrameType(PB_INSTANCE *pbi)
{
    return pbi->FrameType;
}
