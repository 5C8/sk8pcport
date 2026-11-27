// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xbox 360 vertex iterators: VertexIteratorBaseClass writes vertex data word by word into a vertex
/// buffer, VertexIterator<T> writes whole elements of a vertex element type T (VertexTypeFloat1..4 for
/// float, Vector2, Vector3 and Vector4 values).

#ifndef RENDERENGINE_DRVVERTEXITERATOR_H
#define RENDERENGINE_DRVVERTEXITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"

namespace renderengine {

// The vertex element types (defined in device.h).
class VertexTypeFloat1;
class VertexTypeFloat2;
class VertexTypeFloat3;
class VertexTypeFloat4;

/// Writes vertex data into a buffer. m_dest always points at the last 32-bit word written, so each
/// write first steps past it.
class VertexIteratorBaseClass
{
protected:
    void *m_dest;

public:
    // 0x82EE3710
    void SetBuffer(void *const m_buf)
    {
        // Start one word before the buffer: the first write steps onto its start.
        m_dest = static_cast<unsigned int *>(m_buf) - 1;
    }

protected:
    void WriteUInt8(unsigned char, unsigned char, unsigned char, unsigned char);

    void WriteUInt16(unsigned short, unsigned short);

    void WriteUInt32(const unsigned int);

    // 0x82EE3720
    void WriteReal32(const float val)
    {
        // Step onto the next word, then write it.
        m_dest = static_cast<float *>(m_dest) + 1;
        *static_cast<float *>(m_dest) = val;
    }

    void ReadUInt8(unsigned char &, unsigned char &, unsigned char &, unsigned char &);

    void ReadUInt16(unsigned short &, unsigned short &);

    void ReadUInt32(unsigned int &);

    void ReadReal32(float &);
};

/// Writes vertices whose elements are of the vertex element type T (one of the VertexType* classes,
/// each as big as its element).
template <typename T>
class VertexIterator : public VertexIteratorBaseClass
{
public:
    static unsigned int GetStride();

    template <typename U>
    void Write(const U &val);
};

/**
  \brief Writes one value as it is (generic version: raw words such as VertexIterator<unsigned int>).
*/
// 0x82EEE408: VertexIterator<unsigned int>::Write<unsigned int>
template <typename T>
template <typename U>
inline void VertexIterator<T>::Write(const U &val)
{
    static_cast<U *>(m_dest)[1] = val;
    m_dest = static_cast<U *>(m_dest) + 1;
}

/**
  \brief The size of one vertex element, which is the size of its element type.
*/
// 0x82EEF070: VertexIterator<VertexTypeFloat4>
template <typename T>
inline unsigned int VertexIterator<T>::GetStride()
{
    return sizeof(T);
}

/**
  \brief Writes a one-float element.
*/
// 0x82EE3740
template <>
template <>
inline void VertexIterator<VertexTypeFloat1>::Write(const float &val)
{
    WriteReal32(val);
}

/**
  \brief Writes a two-float element straight from the vector register.
*/
// 0x82EE3760
template <>
template <>
inline void VertexIterator<VertexTypeFloat2>::Write(const rw::math::vpu::Vector2 &val)
{
    // stvewx stores the element its address selects, so each element is splatted across the vector
    // first. The splats read val before any store (as XMStoreVector3 does): the stores could alias
    // val, so the compiler keeps the later splats ahead of the first store.
    const __vector4 x = __vspltw(val.mV, 0);
    const __vector4 y = __vspltw(val.mV, 1);

    __stvewx(x, static_cast<float *>(m_dest) + 1, 0);
    __stvewx(y, static_cast<float *>(m_dest) + 2, 0);
    m_dest = static_cast<char *>(m_dest) + 8;
}

/**
  \brief Writes a three-float element straight from the vector register.
*/
// 0x82EE37A8
template <>
template <>
inline void VertexIterator<VertexTypeFloat3>::Write(const rw::math::vpu::Vector3 &val)
{
    const __vector4 x = __vspltw(val.mV, 0);
    const __vector4 y = __vspltw(val.mV, 1);
    const __vector4 z = __vspltw(val.mV, 2);

    __stvewx(x, static_cast<float *>(m_dest) + 1, 0);
    __stvewx(y, static_cast<float *>(m_dest) + 2, 0);
    __stvewx(z, static_cast<float *>(m_dest) + 3, 0);
    m_dest = static_cast<char *>(m_dest) + 12;
}

/**
  \brief Writes a four-float element from anything with the Vector4 element accessors (a colour,
  for example), element by element.
*/
// 0x82F02738: VertexIterator<VertexTypeFloat4>::Write<xcore::tRGBA>
template <>
template <typename U>
inline void VertexIterator<VertexTypeFloat4>::Write(const U &val)
{
    WriteReal32(val.X());
    WriteReal32(val.Y());
    WriteReal32(val.Z());
    WriteReal32(val.W());
}

/**
  \brief Writes a four-float element straight from the vector register.
*/
// 0x82EE3800
template <>
template <>
inline void VertexIterator<VertexTypeFloat4>::Write(const rw::math::vpu::Vector4 &val)
{
    const __vector4 x = __vspltw(val.mV, 0);
    const __vector4 y = __vspltw(val.mV, 1);
    const __vector4 z = __vspltw(val.mV, 2);
    const __vector4 w = __vspltw(val.mV, 3);

    __stvewx(x, static_cast<float *>(m_dest) + 1, 0);
    __stvewx(y, static_cast<float *>(m_dest) + 2, 0);
    __stvewx(z, static_cast<float *>(m_dest) + 3, 0);
    __stvewx(w, static_cast<float *>(m_dest) + 4, 0);
    m_dest = static_cast<char *>(m_dest) + 16;
}

} // namespace renderengine

#endif // RENDERENGINE_DRVVERTEXITERATOR_H
