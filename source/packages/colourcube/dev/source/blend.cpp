// (c) Electronic Arts. All Rights Reserved.

/// \file
/// colourcube::Blender: copies or blends up to six source colour cubes into the destination cube.

#include "fastblend.h"
#include "detail/blend.inl"

namespace colourcube {

// The #line directives keep the lines of the original file, which the asserts pass (__LINE__).

/**
  \brief Writes the destination cube: copies the only source, or blends two to six sources with
         their factors.
*/
// 0x834A4798
void Blender::Execute()
#line 11
{
    EA_ASSERT_MSG(m_numSources > 0 && m_numSources < 7, "Invalid number of blend sources.");

    switch (m_numSources)
    {
        case 1:
            SetColour();
            break;
        case 2:
            Blend2Cubes();
            break;
        case 3:
            Blend3Cubes();
            break;
        case 4:
            Blend4Cubes();
            break;
        case 5:
            Blend5Cubes();
            break;
        case 6:
            Blend6Cubes();
            break;
    }
}

/**
  \brief Copies the only source cube into the destination, 16 pixels per VMXCopy, adding the alpha
         bytes.
*/
// 0x834A3EC0
void Blender::SetColour()
#line 27
{
    EA_ASSERT_MSG(m_size % 16 == 0, "Dimensions of ColourCube must to multiple of 16 pixels");

    const unsigned int blocksPerRow = m_size / 16;
    unsigned char *dstSlice = static_cast<unsigned char *>(m_dst);
    __vector4 *src = static_cast<__vector4 *>(m_src[0]);

    // The source is packed, the destination is laid out with the row and slice strides.
    for (unsigned int slice = 0; slice < m_size; ++slice)
    {
        unsigned char *dstRow = dstSlice;
        for (unsigned int row = 0; row < m_size; ++row)
        {
            __vector4 *dst = reinterpret_cast<__vector4 *>(dstRow);
            for (unsigned int block = 0; block < blocksPerRow; ++block)
            {
                VMXCopy(dst, src);
                src += 3;
                dst += 4;
            }
            dstRow += m_dstStride;
        }
        dstSlice += m_dstSliceStride;
    }
}

/**
  \brief Blends two source cubes into the destination, 16 pixels per VMXBlend2:
         dst = src0 * m_factor[0] + src1 * m_factor[1].
*/
// 0x834A4010
void Blender::Blend2Cubes()
#line 55
{
    EA_ASSERT_MSG(m_size % 16 == 0, "Dimensions of ColourCube must to multiple of 16 pixels");

    // The kernel takes each factor in all four lanes of a vector.
    __vector4 factor0 = { m_factor[0], m_factor[0], m_factor[0], m_factor[0] };
    __vector4 factor1 = { m_factor[1], m_factor[1], m_factor[1], m_factor[1] };

    const unsigned int blocksPerRow = m_size / 16;
    unsigned char *dstSlice = static_cast<unsigned char *>(m_dst);
    __vector4 *src0 = static_cast<__vector4 *>(m_src[0]);
    __vector4 *src1 = static_cast<__vector4 *>(m_src[1]);

    for (unsigned int slice = 0; slice < m_size; ++slice)
    {
        unsigned char *dstRow = dstSlice;
        for (unsigned int row = 0; row < m_size; ++row)
        {
            __vector4 *dst = reinterpret_cast<__vector4 *>(dstRow);
            for (unsigned int block = 0; block < blocksPerRow; ++block)
            {
                VMXBlend2(dst, src0, src1, factor0, factor1);
                src0 += 3;
                src1 += 3;
                dst += 4;
            }
            dstRow += m_dstStride;
        }
        dstSlice += m_dstSliceStride;
    }
}

/**
  \brief Blends three source cubes into the destination, 16 pixels per VMXBlend3:
         dst = src0 * m_factor[0] + src1 * m_factor[1] + src2 * m_factor[2].
*/
// 0x834A4140
void Blender::Blend3Cubes()
#line 93
{
    EA_ASSERT_MSG(m_size % 16 == 0, "Dimensions of ColourCube must to multiple of 16 pixels");

    // The kernel takes each factor in all four lanes of a vector.
    __vector4 factor0 = { m_factor[0], m_factor[0], m_factor[0], m_factor[0] };
    __vector4 factor1 = { m_factor[1], m_factor[1], m_factor[1], m_factor[1] };
    __vector4 factor2 = { m_factor[2], m_factor[2], m_factor[2], m_factor[2] };

    const unsigned int blocksPerRow = m_size / 16;
    unsigned char *dstSlice = static_cast<unsigned char *>(m_dst);
    __vector4 *src0 = static_cast<__vector4 *>(m_src[0]);
    __vector4 *src1 = static_cast<__vector4 *>(m_src[1]);
    __vector4 *src2 = static_cast<__vector4 *>(m_src[2]);

    for (unsigned int slice = 0; slice < m_size; ++slice)
    {
        unsigned char *dstRow = dstSlice;
        for (unsigned int row = 0; row < m_size; ++row)
        {
            __vector4 *dst = reinterpret_cast<__vector4 *>(dstRow);
            for (unsigned int block = 0; block < blocksPerRow; ++block)
            {
                VMXBlend3(dst, src0, src1, src2, factor0, factor1, factor2);
                src0 += 3;
                src1 += 3;
                src2 += 3;
                dst += 4;
            }
            dstRow += m_dstStride;
        }
        dstSlice += m_dstSliceStride;
    }
}

/**
  \brief Blends four source cubes into the destination, 16 pixels per VMXBlend4:
         dst = src0 * m_factor[0] + src1 * m_factor[1] + src2 * m_factor[2] + src3 * m_factor[3].
*/
// 0x834A4298
void Blender::Blend4Cubes()
#line 134
{
    EA_ASSERT_MSG(m_size % 16 == 0, "Dimensions of ColourCube must to multiple of 16 pixels");

    // The kernel takes each factor in all four lanes of a vector.
    __vector4 factor0 = { m_factor[0], m_factor[0], m_factor[0], m_factor[0] };
    __vector4 factor1 = { m_factor[1], m_factor[1], m_factor[1], m_factor[1] };
    __vector4 factor2 = { m_factor[2], m_factor[2], m_factor[2], m_factor[2] };
    __vector4 factor3 = { m_factor[3], m_factor[3], m_factor[3], m_factor[3] };

    const unsigned int blocksPerRow = m_size / 16;
    unsigned char *dstSlice = static_cast<unsigned char *>(m_dst);
    __vector4 *src0 = static_cast<__vector4 *>(m_src[0]);
    __vector4 *src1 = static_cast<__vector4 *>(m_src[1]);
    __vector4 *src2 = static_cast<__vector4 *>(m_src[2]);
    __vector4 *src3 = static_cast<__vector4 *>(m_src[3]);

    for (unsigned int slice = 0; slice < m_size; ++slice)
    {
        unsigned char *dstRow = dstSlice;
        for (unsigned int row = 0; row < m_size; ++row)
        {
            __vector4 *dst = reinterpret_cast<__vector4 *>(dstRow);
            for (unsigned int block = 0; block < blocksPerRow; ++block)
            {
                VMXBlend4(dst, src0, src1, src2, src3, factor0, factor1, factor2, factor3);
                src0 += 3;
                src1 += 3;
                src2 += 3;
                src3 += 3;
                dst += 4;
            }
            dstRow += m_dstStride;
        }
        dstSlice += m_dstSliceStride;
    }
}

/**
  \brief Blends five source cubes into the destination, 16 pixels per VMXBlend5:
         dst = src0 * m_factor[0] + src1 * m_factor[1] + src2 * m_factor[2] + src3 * m_factor[3] + src4 * m_factor[4].
*/
// 0x834A4418
void Blender::Blend5Cubes()
#line 178
{
    EA_ASSERT_MSG(m_size % 16 == 0, "Dimensions of ColourCube must to multiple of 16 pixels");

    // The kernel takes each factor in all four lanes of a vector.
    __vector4 factor0 = { m_factor[0], m_factor[0], m_factor[0], m_factor[0] };
    __vector4 factor1 = { m_factor[1], m_factor[1], m_factor[1], m_factor[1] };
    __vector4 factor2 = { m_factor[2], m_factor[2], m_factor[2], m_factor[2] };
    __vector4 factor3 = { m_factor[3], m_factor[3], m_factor[3], m_factor[3] };
    __vector4 factor4 = { m_factor[4], m_factor[4], m_factor[4], m_factor[4] };

    const unsigned int blocksPerRow = m_size / 16;
    unsigned char *dstSlice = static_cast<unsigned char *>(m_dst);
    __vector4 *src0 = static_cast<__vector4 *>(m_src[0]);
    __vector4 *src1 = static_cast<__vector4 *>(m_src[1]);
    __vector4 *src2 = static_cast<__vector4 *>(m_src[2]);
    __vector4 *src3 = static_cast<__vector4 *>(m_src[3]);
    __vector4 *src4 = static_cast<__vector4 *>(m_src[4]);

    for (unsigned int slice = 0; slice < m_size; ++slice)
    {
        unsigned char *dstRow = dstSlice;
        for (unsigned int row = 0; row < m_size; ++row)
        {
            __vector4 *dst = reinterpret_cast<__vector4 *>(dstRow);
            for (unsigned int block = 0; block < blocksPerRow; ++block)
            {
                VMXBlend5(dst, src0, src1, src2, src3, src4, factor0, factor1, factor2, factor3, factor4);
                src0 += 3;
                src1 += 3;
                src2 += 3;
                src3 += 3;
                src4 += 3;
                dst += 4;
            }
            dstRow += m_dstStride;
        }
        dstSlice += m_dstSliceStride;
    }
}

/**
  \brief Blends six source cubes into the destination, 16 pixels per VMXBlend6:
         dst = src0 * m_factor[0] + src1 * m_factor[1] + src2 * m_factor[2] + src3 * m_factor[3] + src4 * m_factor[4] + src5 * m_factor[5].
*/
// 0x834A45C0
void Blender::Blend6Cubes()
#line 225
{
    EA_ASSERT_MSG(m_size % 16 == 0, "Dimensions of ColourCube must to multiple of 16 pixels");

    // The kernel takes each factor in all four lanes of a vector.
    __vector4 factor0 = { m_factor[0], m_factor[0], m_factor[0], m_factor[0] };
    __vector4 factor1 = { m_factor[1], m_factor[1], m_factor[1], m_factor[1] };
    __vector4 factor2 = { m_factor[2], m_factor[2], m_factor[2], m_factor[2] };
    __vector4 factor3 = { m_factor[3], m_factor[3], m_factor[3], m_factor[3] };
    __vector4 factor4 = { m_factor[4], m_factor[4], m_factor[4], m_factor[4] };
    __vector4 factor5 = { m_factor[5], m_factor[5], m_factor[5], m_factor[5] };

    const unsigned int blocksPerRow = m_size / 16;
    unsigned char *dstSlice = static_cast<unsigned char *>(m_dst);
    __vector4 *src0 = static_cast<__vector4 *>(m_src[0]);
    __vector4 *src1 = static_cast<__vector4 *>(m_src[1]);
    __vector4 *src2 = static_cast<__vector4 *>(m_src[2]);
    __vector4 *src3 = static_cast<__vector4 *>(m_src[3]);
    __vector4 *src4 = static_cast<__vector4 *>(m_src[4]);
    __vector4 *src5 = static_cast<__vector4 *>(m_src[5]);

    for (unsigned int slice = 0; slice < m_size; ++slice)
    {
        unsigned char *dstRow = dstSlice;
        for (unsigned int row = 0; row < m_size; ++row)
        {
            __vector4 *dst = reinterpret_cast<__vector4 *>(dstRow);
            for (unsigned int block = 0; block < blocksPerRow; ++block)
            {
                VMXBlend6(dst, src0, src1, src2, src3, src4, src5, factor0, factor1, factor2, factor3, factor4, factor5);
                src0 += 3;
                src1 += 3;
                src2 += 3;
                src3 += 3;
                src4 += 3;
                src5 += 3;
                dst += 4;
            }
            dstRow += m_dstStride;
        }
        dstSlice += m_dstSliceStride;
    }
}

} // namespace colourcube
