// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Definition of RwGUID, the 128 bit globally unique identifier.

// ***********************************************************************************************************
// Includes
#include <stdio.h>
#include "eabase/eabase.h"
#include "rw/core/base/endianswap.h"
#include "rw/core/string.h"
#include "rw/core/guid.h"

// ***********************************************************************************************************
//                                                RwGUID CLASS
// ***********************************************************************************************************

/**
  \brief Default constructor. The GUID is left uninitialized.
*/
// 0x833BAF98
#line 45
RwGUID::RwGUID()
{
}

/**
  \brief Constructs an RwGUID from an array of 16 bytes.
  \param ptr  Pointer to an array of 16 bytes, in the order of the members.
*/
// 0x833C07D8
#line 55
RwGUID::RwGUID(const unsigned char *ptr)
{
    // m_data1, m_data2 and m_data3 are read in the host's byte order.

    rwASSERT(ptr);

    m_data1 = *(reinterpret_cast<const unsigned int *>(&ptr[0]));
    m_data2 = *(reinterpret_cast<const unsigned short *>(&ptr[4]));
    m_data3 = *(reinterpret_cast<const unsigned short *>(&ptr[6]));

    RwMemcpy(&m_data4[0], &ptr[8], 8);
}

/**
  \brief Constructs a GUID from a string. The following formats are supported:
  {18337D35-3702-406C-A3A6-B8BD6BB76E4E}
  {18337D353702406CA3A6B8BD6BB76E4E}
  18337D35-3702-406C-A3A6-B8BD6BB76E4E
  18337D353702406CA3A6B8BD6BB76E4E

  The string must hold the 32 hexadecimal digits: dashes are skipped, nothing else is checked.
  \param str  The string containing the GUID.
*/
// 0x833BAFA0
#line 81
RwGUID::RwGUID(const char *str)
{
    // The dashes are skipped and the digits converted in chunks: 8 for m_data1, 4 each for m_data2
    // and m_data3, then 2 for each byte of m_data4.
    char part[9];
    int i = 0;
    int p = 0;
    unsigned int tempInt;

    if (str[p] == '{')
    {
        p++;
    }

    i = 0;
    part[8] = '\0';
    // Read the first data member (32 bits).
    while (i != 8)
    {
        if (str[p] != '-')
        {
            part[i++] = str[p];
        }
        ++p;
    }
    sscanf(part, "%x", &m_data1);

    i = 0;
    part[4] = '\0';
    // Read the second data member (16 bits).
    while (i != 4)
    {
        if (str[p] != '-')
        {
            part[i++] = str[p];
        }
        ++p;
    }
    sscanf(part, "%x", &tempInt);
    m_data2 = static_cast<unsigned short>(tempInt);

    i = 0;
    part[4] = '\0';
    // Read the third data member (16 bits).
    while (i != 4)
    {
        if (str[p] != '-')
        {
            part[i++] = str[p];
        }
        ++p;
    }
    sscanf(part, "%x", &tempInt);
    m_data3 = static_cast<unsigned short>(tempInt);

    i = 0;
    part[2] = '\0';
    // Read the 8 bytes of the last data member, two digits each.
    while (i != 8)
    {
        if (str[p] != '-')
        {
            part[0] = str[p++];
            part[1] = str[p];
            sscanf(part, "%x", &tempInt);
            m_data4[i] = static_cast<unsigned char>(tempInt);
            ++i;
        }
        ++p;
    }
}

/**
  \brief Sets the GUID to 0.
*/
// 0x833BB0F8
#line 164
void
RwGUID::Zero()
{
    m_data1 = 0;
    m_data2 = 0;
    m_data3 = 0;
    m_data4[0] = 0;
    m_data4[1] = 0;
    m_data4[2] = 0;
    m_data4[3] = 0;
    m_data4[4] = 0;
    m_data4[5] = 0;
    m_data4[6] = 0;
    m_data4[7] = 0;
}

/**
  \brief Endian swaps the GUID in place. Host and target byte order are the same here, so the
         macros are empty and nothing is swapped.
*/
// 0x833BB130
#line 186
void
RwGUID::EndianSwap()
{
    RWENDIANSWAP32(m_data1);
    RWENDIANSWAP16(m_data2);
    RWENDIANSWAP16(m_data3);
}

/**
  \brief Equality operator.
  \param guid  The GUID to compare with.
  \return      TRUE if both GUIDs are equal, otherwise FALSE.
*/
// 0x833BB138
#line 203
unsigned int
RwGUID::operator==(const RwGUID &guid) const
{
    // Compared as four 32 bit words.
    const unsigned int *srcData1 = reinterpret_cast<const unsigned int *>(this);
    const unsigned int *srcData2 = reinterpret_cast<const unsigned int *>(&guid);

    return (unsigned int)((srcData1[0] == srcData2[0])
          && (srcData1[1] == srcData2[1])
          && (srcData1[2] == srcData2[2])
          && (srcData1[3] == srcData2[3]));
}

/**
  \brief Less than operator: orders GUIDs by their four 32 bit words, first word first.
  \param guid  The GUID to compare with.
  \return      TRUE if this GUID is considered less than guid, otherwise FALSE.
*/
// 0x833BB188
#line 222
unsigned int
RwGUID::operator<(const RwGUID &guid) const
{
    const unsigned int *srcData1 = reinterpret_cast<const unsigned int *>(this);
    const unsigned int *srcData2 = reinterpret_cast<const unsigned int *>(&guid);

    if (srcData1[0] != srcData2[0])
    {
        return (unsigned int)(srcData1[0] < srcData2[0]);
    }
    else
    {
        if (srcData1[1] != srcData2[1])
        {
            return (unsigned int)(srcData1[1] < srcData2[1]);
        }
        else
        {
            if (srcData1[2] != srcData2[2])
            {
                return (unsigned int)(srcData1[2] < srcData2[2]);
            }
            else
            {
                return (unsigned int)(srcData1[3] < srcData2[3]);
            }
        }
    }
}

/**
  \brief Prefix increment, useful when making up a GUID. This in no way ensures that the GUID is
         unique.
  \return  This GUID.
*/
// 0x833BB1D0
#line 257
RwGUID &
RwGUID::operator++()
{
    // The GUID is incremented as a 128 bit number made of four 32 bit words, last word lowest.
    unsigned int *srcData = reinterpret_cast<unsigned int *>(this);

    srcData[3] += 1;

    if (srcData[3] == 0)
    {
        srcData[2] += 1;

        if (srcData[2] == 0)
        {
            srcData[1] += 1;

            if (srcData[1] == 0)
            {
                srcData[0] += 1;
            }
        }
    }

    return *this;
}

/**
  \brief Writes the GUID as a string of the format {DC3C1D5B-D860-4F3F-845E-BE626C123195}.
         The digits are not zero padded, except for the 0 before the first byte of m_data4.
  \param buffer  The buffer the string is written to.
*/
// 0x833BB210
#line 287
void
RwGUID::ToString(char *buffer) const
{
    sprintf(buffer, "{%x-%x-%x-0%x%x-%x%x%x%x%x%x}", m_data1, m_data2, m_data3, m_data4[0], m_data4[1],
        m_data4[2], m_data4[3], m_data4[4], m_data4[5], m_data4[6], m_data4[7]);
}
