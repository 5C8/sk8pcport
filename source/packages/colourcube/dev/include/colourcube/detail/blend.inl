// (c) Electronic Arts. All Rights Reserved.

/// \file
/// colourcube::Blender: blends up to six colour cubes (3D colour lookup tables) into one.

#ifndef DETAIL_BLEND_INL
#define DETAIL_BLEND_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "eaassert/eaassert.h"

namespace colourcube {

/// Blends up to six source colour cubes, each weighted by its own factor, into a destination cube
/// (Execute picks SetColour or Blend2Cubes..Blend6Cubes by the source count). ColourCubeManager
/// runs it as a job; the object is 128-byte aligned, so it is 256 bytes with the padding.
class __declspec(align(128)) Blender
{
protected:
    unsigned int m_size;
    unsigned int m_numSources;
    unsigned int m_dstStride;
    unsigned int m_dstSliceStride;
    void *m_dst;
    void *m_src[6];
    float m_factor[6];
    unsigned char m_pad[68];

public:
    // 0x82EE1AD8
    Blender()
    : m_size(0),
          m_numSources(0),
          m_dstStride(0),
          m_dstSliceStride(0),
          m_dst(NULL)
    {
        // The loop clears seven entries, as many as SetSourcePointer accepts, but the arrays hold
        // six: the last pass writes m_src[6] (which is m_factor[0]) and m_factor[6] (the first
        // padding bytes).
        for (int i = 0; i < 7; ++i)
        {
            m_src[i] = NULL;
            m_factor[i] = 0.0f;
        }
    }

    // 0x82EE1B30
    void SetCubeSize(unsigned int size)
    {
        m_size = size;
    }

    // 0x82EE1B40
    void SetNumSources(unsigned int numSources)
    {
        m_numSources = numSources;
    }

    // 0x82EE1B50
    void SetDestinationStride(unsigned int rowStride, unsigned int sliceStride)
    {
        m_dstStride = rowStride;
        m_dstSliceStride = sliceStride;
    }

    // 0x82EE1B60
    void SetDestinationPointer(void *dst)
    {
        m_dst = dst;
    }

    /**
      \brief Sets one source cube and the factor it is blended with.
      \param src          The source cube's pixel data.
      \param index        Which source; the assert allows 0..6 although only six slots exist.
      \param blendFactor  The source's weight in the blend.
    */
    // 0x82EF2F78
    void SetSourcePointer(void *src, unsigned int index, float blendFactor)
#line 52
    {
        EA_ASSERT(index < 7);
        m_src[index] = src;
        m_factor[index] = blendFactor;
    }

    void Execute();

protected:
    void SetColour();

    void Blend2Cubes();

    void Blend3Cubes();

    void Blend4Cubes();

    void Blend5Cubes();

    void Blend6Cubes();
};

} // namespace colourcube

#endif // DETAIL_BLEND_INL
