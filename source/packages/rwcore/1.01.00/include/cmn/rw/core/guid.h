// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A type used as a unique identifier, globally unique identifier.
///
/// Holds what the generator put in source\core\rwguid.h (hp3, pre-final header placement): the rwcore bulk unit lists
/// include\cmn\rw\core\guid.h next to rwguid.cpp and no rwguid.h, and both RenderWare references declare RwGUID in
/// rw/core/guid.h (Burnout's ps3 rw/core/guid.h, rwcore 1.04.02 include\cmn\rw\core\guid.h).

#ifndef RWCORE_CORE_GUID_H
#define RWCORE_CORE_GUID_H

#if defined _MSC_VER
    #pragma once
#endif

/**
128 bit globally unique identifier, built from 16 raw bytes or parsed from text, and written by
ToString in the "{data1-data2-data3-data4}" hexadecimal form.
\member m_data1 Used internally to store the first 4 bytes of the GUID.
\member m_data2 Used internally to store the next 2 bytes of the GUID.
\member m_data3 Used internally to store the next 2 bytes of the GUID.
\member m_data4 Used internally to store the last 8 bytes of the GUID.
*/
class RwGUID
{
    unsigned int m_data1;
    unsigned short m_data2;
    unsigned short m_data3;
    unsigned char m_data4[8];

public:
    RwGUID(const unsigned char *ptr);

    RwGUID(const char *str);

    RwGUID();

    void Zero();

    void EndianSwap();

    unsigned int operator==(const RwGUID &guid) const;

    unsigned int operator<(const RwGUID &guid) const;

    RwGUID &operator++();

    void ToString(char *buffer) const;
};

#endif // RWCORE_CORE_GUID_H
