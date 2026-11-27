// (c) Electronic Arts. All Rights Reserved.

/// \file
/// colourcube::Cube: a colour cube (3D colour lookup table) as a pixel data pointer and a size.

#ifndef DETAIL_CUBE_INL
#define DETAIL_CUBE_INL

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h> // NULL

namespace colourcube {

/// A colour cube: a pointer to its pixel data (owned by the caller) and its size; ColourCubeManager
/// keeps two of them (s_cubes).
class Cube
{
protected:
    void *m_data;
    unsigned int m_size;

public:
    // 0x82EE1AA0
    Cube()
    : m_data(NULL),
          m_size(0)
    {
    }

    unsigned int GetCubeSize() const;

    unsigned int GetDataSize() const;

    // 0x82EE1AB8
    void *GetPixelData() const
    {
        return m_data;
    }

    // 0x82EE1AC8
    void SetData(void *pixelData, unsigned int cubeSize)
    {
        m_data = pixelData;
        m_size = cubeSize;
    }
};

} // namespace colourcube

#endif // DETAIL_CUBE_INL
