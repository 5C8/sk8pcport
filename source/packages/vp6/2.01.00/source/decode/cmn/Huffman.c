// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Huffman coding of VP6 tokens: building a Huffman tree from token frequencies, the lookup tables that decode the
/// Huffman-coded partition 6 (AC, zero runs) or 8 (DC) bits at a time, the code and length arrays of a tree, and
/// decoding a value with a tree of boolean probabilities.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it Huffman.c; parameter and local names are Skate 2's and Skate It's; the asserts sit on the lines the binary
/// passes, 254, 312, 398 and 400).

#include "vp6/type_aliases.h"

#include <assert.h>

#include "pbdll.h"

/*
    Representation of the Huffman trees (Huffman.h).

    A tree of N tokens has N - 1 nodes (_huffnode), node 0 being the root. Each node has two children,
    leftunion.left for a 0 bit and rightunion.right for a 1 bit; a child (_tokenorptr) is either a token
    (selector 1, value = the token) or another node (selector 0, value = its index). freq is the probability,
    out of 256, of the 0 branch: VP6_BuildHuffTree derives it from the token counts, and the boolean-coded trees
    (VP6_DecodeValue) use the same nodes with the probabilities the stream sends.

    The decoder reads the Huffman-coded partition (br3) with lookup tables instead of walking the tree bit by bit:
        VP6_BuildHuffLookupTable        64 entries indexed by the next 6 bits (AC tokens, zero runs)
        VP6_BuildDCUnpackLookupTable    256 entries indexed by the next 8 bits (DC tokens with their extra bits)
    VP6_CreateCodeArray gives the encoder the code and length of every token.
*/

/// A node of the frequency-sorted list VP6_BuildHuffTree merges into a tree (12 bytes): the next node (-1 ends the
/// list), the frequency, and the token or tree node it stands for.
struct _sortnode
{
    int next;
    int freq;
    _tokenorptr value;
};

/**
  \brief Inserts a node into the list sorted by ascending frequency, before the first node of at least its frequency.
  \param sn         The list nodes.
  \param node       Index of the node to insert.
  \param startnode  Index of the first node of the list; updated when the node becomes the first.
*/
// 0x83CDE6B8
static void InsertSorted(_sortnode *sn, int node, int *startnode)
{
    int which = *startnode;
    int prior = *startnode;

    while (which != -1 && sn[node].freq > sn[which].freq)
    {
        prior = which;
        which = sn[which].next;
    }

    if (which == *startnode)
    {
        *startnode = node;
        sn[node].next = which;
    }
    else
    {
        sn[prior].next = node;
        sn[node].next = which;
    }
}

/**
  \brief Builds a Huffman tree of the tokens from their frequencies: repeatedly joins the two least frequent nodes
         into a new tree node, whose freq becomes the probability (out of 256) of its left (0) branch. The root is
         node 0; zero frequencies count as 1.
  \param hn      The tree (values - 1 nodes).
  \param counts  The frequency of each token (zeros are replaced by 1).
  \param values  Number of tokens (at most 64).
*/
// 0x83CDE748
void VP6_BuildHuffTree(_huffnode *hn, unsigned int *counts, int values)
{
    int i;
    _sortnode sn[64];
    int sncount;
    int startnode = 0;
    int huffptr;
    int sumfreq;

    // One leaf per token.
    for (i = 0; i < values; i++)
    {
        sn[i].value.selector = 1;
        sn[i].value.value = i;
        if (counts[i] == 0)
            counts[i] = 1;
        sn[i].next = -1;
        sn[i].freq = counts[i];
    }

    for (i = 1; i < values; i++)
        InsertSorted(sn, i, &startnode);

    // Tree nodes are filled from the last one down to the root.
    sncount = values;
    huffptr = values - 1;
    while (sn[startnode].next != -1)
    {
        huffptr--;

        // The two least frequent nodes become the children of a new tree node.
        hn[huffptr].leftunion.left = sn[startnode].value;
        hn[huffptr].rightunion.right = sn[sn[startnode].next].value;
        sumfreq = sn[startnode].freq + sn[sn[startnode].next].freq;
        hn[huffptr].freq = (unsigned char)((sn[startnode].freq << 8) / sumfreq);

        // A list node for the new tree node takes their place.
        sn[sncount].value.selector = 0;
        sn[sncount].value.value = huffptr;
        sn[sncount].next = -1;
        sn[sncount].freq = sumfreq;
        startnode = sn[sn[startnode].next].next;
        InsertSorted(sn, sncount, &startnode);
        sncount++;
    }
}

/**
  \brief Builds the lookup table that decodes a token from the next 6 bits of the Huffman-coded partition: for
         every 6-bit value, the token (or, when its code is longer, the tree node to continue from) and the number of
         bits used.
  \param HuffTreeRoot  The tree.
  \param HuffTable     The 64 entries: bits used << 12 | token or node << 1 | 1 for a token.
*/
// 0x83CDE900
void VP6_BuildHuffLookupTable(_huffnode *HuffTreeRoot, unsigned short *HuffTable)
{
    int i;
    int j;
    int length;
    _tokenorptr torp;

    for (i = 0; i < 64; i++)
    {
        length = 0;
        torp.selector = 0;
        torp.value = 0;

        j = 6;
        do
        {
            j--;
            length++;
            if ((i >> j) & 1)
                torp = HuffTreeRoot[torp.value].rightunion.right;
            else
                torp = HuffTreeRoot[torp.value].leftunion.left;
        } while (!torp.selector && j > 0);

        HuffTable[i] = (unsigned short)((length << 12) | (torp.value << 1) | torp.selector);
    }
}

/*
    DC tokens and the bits that follow them in the Huffman-coded partition:

        token                   value           extra bits      sign
        ZERO_TOKEN              0               zero run        no
        ONE_TOKEN               1               0               yes
        TWO_TOKEN               2               0               yes
        THREE_TOKEN             3               0               yes
        FOUR_TOKEN              4               0               yes
        DCT_VAL_CATEGORY1       5 .. 6          1               yes
        DCT_VAL_CATEGORY2       7 .. 10         2               yes
        DCT_VAL_CATEGORY3       11 .. 18        3               yes
        DCT_VAL_CATEGORY4       19 .. 34        4               yes
        DCT_VAL_CATEGORY5       35 .. 66        5               yes
        DCT_VAL_CATEGORY6       67 .. 2114      11              yes
        DCT_EOB_TOKEN           -               0               no

    VP6_HuffTokenMinVal (criticalpath.c) holds the smallest value of each token. A zero token's run counts the
    blocks of the plane that start with a zero DC token (CurrentDcRunLen); the decoder skips them without reading
    tokens. Prec is the class of the token for the context of the next coefficient: 0 after a zero, 1 after a
    one, 2 after anything larger.
*/




















/**
  \brief Builds the lookup table that decodes a DC token from the next 8 bits of the Huffman-coded partition,
         including the bits that follow the token: for every 8-bit value, the coefficient (token value, extra bits
         and sign), the bits used, the class of the token for the next context (Prec), and for a zero token its run
         length (CurrentDcRunLen, minus 1) or for an end-of-block token the EOB flag. Entries whose token and extra
         bits do not fit in 8 bits use no bits (NumBitsToConsume 0): the decoder then reads them bit by bit.
  \param HuffTreeRoot   The DC tree.
  \param DcUnpackTable  The 256 entries.
*/
// 0x83CDE990
void VP6_BuildDCUnpackLookupTable(_huffnode *HuffTreeRoot, _DcUnpackLut DcUnpackTable[])
{
    int i;
    int j;
    int length;
    int token;
    int value;
    int sign;
    UINT32 runlen;
    int valid;
    _tokenorptr torp;

    for (i = 0; i < 256; i++)
    {
        DcUnpackTable[i].Coeff = 0;
        DcUnpackTable[i].NumBitsToConsume = 0;
        DcUnpackTable[i].Prec = 0;
        DcUnpackTable[i].CurrentDcRunLen = 0;
        DcUnpackTable[i].DctEobToken = 0;
        valid = 0;

        // Walk the tree with the bits of i, most significant first.
        length = 0;
        torp.selector = 0;
        torp.value = 0;
        j = 8;
        do
        {
            j--;
            length++;
            if ((i >> j) & 1)
                torp = HuffTreeRoot[torp.value].rightunion.right;
            else
                torp = HuffTreeRoot[torp.value].leftunion.left;
        } while (!torp.selector && j > 0);

        if (torp.selector)
        {
            token = torp.value;
            assert(token <= 11);

            if (token == DCT_EOB_TOKEN)
            {
                DcUnpackTable[i].NumBitsToConsume = length;
                DcUnpackTable[i].DctEobToken = 1;
                valid = 1;
            }
            else if (token == ZERO_TOKEN)
            {
                // A zero token is followed by the run length of zero blocks it starts (at least 1), coded in up to
                // 9 more bits; the table entry covers it only when the token and all of its run bits fit in the
                // 8 bits of the index.
                //   00, 01        1 or 2
                //   10 xx         3 .. 6
                //   11 0 xx       7 .. 10
                //   11 1 xxxxxx   11 .. 74
                // The run bits read here follow the token bits; length counts both.
                // Runs longer than the 8-bit index allows are left to the bit-by-bit decoder.










                if ((8-length) >= 2)
                {
                    length += 2;
                    runlen = ((i >> (8-length)) & 3) + 1;
                    if (runlen == 3)
                    {
                        if ((8-length) >= 2)
                        {
                            length += 2;
                            runlen = ((i >> (8-length)) & 3) + 3;
                            valid = 1;
                        }
                    }
                    else if (runlen == 4)
                    {
                        if ((8-length) >= 3)
                        {
                            length++;
                            if ((i >> (8-length)) & 1)
                            {
                                if ((8-length) >= 6)
                                {
                                    length += 6;
                                    runlen = ((i >> (8-length)) & 0x3F) + 11;
                                    valid = 1;
                                }
                            }
                            else
                            {
                                assert((8-length) >= 2);
                                length += 2;
                                runlen = ((i >> (8-length)) & 3) + 7;
                                valid = 1;
                            }
                        }
                    }
                    else
                    {
                        valid = 1;
                    }

                    if (valid)
                    {
                        DcUnpackTable[i].CurrentDcRunLen = runlen - 1;
                        DcUnpackTable[i].Prec = 0;
                        DcUnpackTable[i].NumBitsToConsume = length;
                    }
                }
            }
            else
            {
                // The sign bit makes the coefficient negative; value is at least 1 here, so Prec is 1 for a one
                // and 2 for anything larger.




                // ONE_TOKEN .. DCT_VAL_CATEGORY6: the token's smallest value, plus its extra bits for the
                // categories (1 .. 5 bits for categories 1 .. 5, 11 for category 6), then the sign bit.
                value = VP6_HuffTokenMinVal[token];
                valid = 1;
                if (token > FOUR_TOKEN)
                {
                    if (token <= DCT_VAL_CATEGORY5)
                    {
                        if ((8-length) >= (token - 4))
                        {
                            length += token - 4;
                            value += (i >> (8-length)) & ((1 << (token - 4)) - 1);
                        }
                        else
                        {
                            valid = 0;
                        }
                    }
                    else
                    {
                        if ((8-length) >= 11)
                        {
                            length += 11;
                            value += (i >> (8-length)) & 0x7FF;
                        }
                        else
                        {
                            valid = 0;
                        }
                    }
                }

                if (valid && (8-length) >= 1)
                {
                    length++;
                    sign = (i >> (8-length)) & 1;
                    DcUnpackTable[i].Coeff = (value ^ -sign) + sign;
                    DcUnpackTable[i].Prec = (value > 1) ? 2 : 1;
                    DcUnpackTable[i].NumBitsToConsume = length;
                }
                else
                {
                    valid = 0;
                }
            }
        }
        else
        {
            // The token's code is longer than 8 bits.
            DcUnpackTable[i].Coeff = 0;
            DcUnpackTable[i].NumBitsToConsume = 0;
            DcUnpackTable[i].Prec = 0;
            DcUnpackTable[i].CurrentDcRunLen = 0;
            DcUnpackTable[i].DctEobToken = 0;
        }

        // An entry that does not fit in 8 bits uses no bits; every other entry uses some.
        if (!valid && DcUnpackTable[i].NumBitsToConsume != 0)
            assert(DcUnpackTable[i].NumBitsToConsume == 0);
        else if (valid && DcUnpackTable[i].NumBitsToConsume == 0)
            assert(DcUnpackTable[i].NumBitsToConsume > 0);
    }
}

/**
  \brief Builds the code and the code length of every token of a Huffman tree (recursively, from a node down).
  \param hn           The tree.
  \param node         The node to start from (0: the root).
  \param codearray    The code of each token.
  \param lengtharray  The code length of each token.
  \param codevalue    The code of the path to node.
  \param codelength   The length of that path.
*/
// 0x83CDEC90
void VP6_CreateCodeArray(_huffnode *hn, int node, unsigned int *codearray, unsigned char *lengtharray, int codevalue,
                         int codelength)
{
    // Left: the code continues with a 0 bit.
    if (hn[node].leftunion.left.selector)
    {
        codearray[hn[node].leftunion.left.value] = codevalue << 1;
        lengtharray[hn[node].leftunion.left.value] = codelength + 1;
    }
    else
    {
        VP6_CreateCodeArray(hn, hn[node].leftunion.left.value, codearray, lengtharray, codevalue << 1, codelength + 1);
    }

    // Right: a 1 bit.
    if (hn[node].rightunion.right.selector)
    {
        codearray[hn[node].rightunion.right.value] = (codevalue << 1) + 1;
        lengtharray[hn[node].rightunion.right.value] = codelength + 1;
    }
    else
    {
        VP6_CreateCodeArray(hn, hn[node].rightunion.right.value, codearray, lengtharray, (codevalue << 1) + 1,
                            codelength + 1);
    }
}

/**
  \brief Decodes a value with a tree whose nodes hold the probability of their left branch (freq) instead of a
         frequency: one boolean decode per node from the root to a leaf.
  \param br  The boolean decoder.
  \param hn  The tree.
  \return    The value of the leaf.
*/
// 0x83CDED78
int VP6_DecodeValue(BOOL_CODER *br, _huffnode *hn)
{
    _tokenorptr torp;

    torp.selector = 0;
    torp.value = 0;
    do
    {
        if (VP6_DecodeBool(br, hn[torp.value].freq))
            torp = hn[torp.value].rightunion.right;
        else
            torp = hn[torp.value].leftunion.left;
    } while (!torp.selector);

    return torp.value;
}
