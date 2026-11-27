// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 Huffman token coding types: the code tree nodes, the DC unpacking table entries and the bit reader of the
/// Huffman-coded partition.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (28 vp6
/// modules include it; the case is Skate It's), the types are Skate 2's (vp6 2.02.01). Which of these types sat here
/// rather than in pbdll.h is UNPROVEN; the declarations are those of Huffman.c (parameter names Skate 2's).

#ifndef VP6_HUFFMAN_H
#define VP6_HUFFMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

/// A child of a Huffman tree node (bit-fields): a token value or the index of another node.
struct _tokenorptr
{
    unsigned int value : 7;
    unsigned int selector : 1;
};

/// A Huffman tree node (12 bytes): its two children and the frequency it was built from.
struct _huffnode
{
    union
    {
        char l;
        _tokenorptr left;
    } leftunion;
    union
    {
        char r;
        _tokenorptr right;
    } rightunion;
    unsigned char freq;
};

/// An entry of the DC token unpacking table (4 bytes of bit-fields): the coefficient, the bits it consumes, and the run
/// length and end-of-block state it leaves.
struct _DcUnpackLut
{
    unsigned short Coeff : 16;
    unsigned short NumBitsToConsume : 6;
    unsigned short Prec : 2;
    unsigned short CurrentDcRunLen : 7;
    unsigned short DctEobToken : 1;
};

/// Bit reader of the Huffman-coded partition (12 bytes): the unread bits of the current word and the next byte.
struct _BITREADER
{
    int bitsinremainder;
    unsigned int remainder;
    const unsigned char *position;
};

void VP6_BuildHuffTree(_huffnode *hn, unsigned int *counts, int values);
void VP6_BuildHuffLookupTable(_huffnode *HuffTreeRoot, unsigned short *HuffTable);
void VP6_BuildDCUnpackLookupTable(_huffnode *HuffTreeRoot, _DcUnpackLut DcUnpackTable[]);
void VP6_CreateCodeArray(_huffnode *hn, int node, unsigned int *codearray, unsigned char *lengtharray, int codevalue,
                         int codelength);
int VP6_DecodeValue(struct BOOL_CODER *br, _huffnode *hn);

#endif // VP6_HUFFMAN_H
