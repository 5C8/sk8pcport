// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vertex iterators for vertices of two to five elements: VertexIterator2..5 write a whole vertex at
/// once, each element with the VertexIterator<T> of its vertex element type.

#ifndef RENDERENGINE_VERTEXITERATOR_H
#define RENDERENGINE_VERTEXITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/device.h"

namespace renderengine {

// The element writes below go through VertexIterator<T> of each element type. VertexIterator<T> adds
// no members to VertexIteratorBaseClass, so it can work on this iterator's m_dest directly; each
// write steps m_dest on by its element, so the elements land one after the other.

/// Writes vertices of two elements, of the vertex element types T1 and T2 (VertexType* classes).
template <typename T1, typename T2>
class VertexIterator2 : public VertexIteratorBaseClass
{
public:
    /**
      \brief Writes one vertex.
      \param val1  The first element (a value its element type's VertexIterator<T>::Write takes).
      \param val2  The second element.
    */
    // 0x82EEDD80: VertexIterator2<VertexTypeFloat4, VertexTypeFloat4>::Write<Vector4, Vector4>
    // 0x82EEDF50: VertexIterator2<VertexTypeFloat4, VertexTypeFloat2>::Write<Vector4, Vector2>
    // 0x82EEEC10: VertexIterator2<VertexTypeFloat3, VertexTypeFloat2>::Write<Vector3, Vector2>
    // 0x82F12190: VertexIterator2<VertexTypeFloat4, VertexTypeFloat4>::Write<Vector4, xcore::tRGBA>
    template <typename U1, typename U2>
    void Write(const U1 &val1, const U2 &val2)
    {
        reinterpret_cast<VertexIterator<T1> *>(this)->Write(val1);
        reinterpret_cast<VertexIterator<T2> *>(this)->Write(val2);
    }

    /**
      \brief The size of one vertex.
      \return The sum of the element sizes.
    */
    // 0x82EEF1A0: VertexIterator2<VertexTypeFloat3, VertexTypeFloat2>
    // 0x82EEF290: VertexIterator2<VertexTypeFloat4, VertexTypeFloat4>
    // 0x82EEF2B0: VertexIterator2<VertexTypeFloat4, VertexTypeFloat2>
    static unsigned int GetStride()
    {
        return VertexIterator<T1>::GetStride() + VertexIterator<T2>::GetStride();
    }
};

/// Writes vertices of three elements, of the vertex element types T1, T2 and T3.
template <typename T1, typename T2, typename T3>
class VertexIterator3 : public VertexIteratorBaseClass
{
public:
    /**
      \brief Writes one vertex.
      \param val1  The first element (a value its element type's VertexIterator<T>::Write takes).
      \param val2  The second element.
      \param val3  The third element.
    */
    // 0x82EEE200: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>::Write<Vector4, Vector4, Vector2>
    // 0x82F12288: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat4>::Write<Vector4, Vector4, xcore::tRGBA>
    // 0x82F123E0: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>::Write<Vector4, xcore::tRGBA, Vector2>
    template <typename U1, typename U2, typename U3>
    void Write(const U1 &val1, const U2 &val2, const U3 &val3)
    {
        reinterpret_cast<VertexIterator<T1> *>(this)->Write(val1);
        reinterpret_cast<VertexIterator<T2> *>(this)->Write(val2);
        reinterpret_cast<VertexIterator<T3> *>(this)->Write(val3);
    }

    /**
      \brief The size of one vertex.
      \return The sum of the element sizes.
    */
    // 0x82EEF2A0: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat4>
    // 0x82EEF2C0: VertexIterator3<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>
    static unsigned int GetStride()
    {
        return VertexIterator<T1>::GetStride() + VertexIterator<T2>::GetStride() +
               VertexIterator<T3>::GetStride();
    }
};

/// Writes vertices of four elements, of the vertex element types T1 to T4.
template <typename T1, typename T2, typename T3, typename T4>
class VertexIterator4 : public VertexIteratorBaseClass
{
public:
    /**
      \brief Writes one vertex.
      \param val1  The first element (a value its element type's VertexIterator<T>::Write takes).
      \param val2  The second element.
      \param val3  The third element.
      \param val4  The fourth element.
    */
    // 0x82F12510: VertexIterator4<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>::Write<Vector4, Vector4, xcore::tRGBA, Vector2>
    template <typename U1, typename U2, typename U3, typename U4>
    void Write(const U1 &val1, const U2 &val2, const U3 &val3, const U4 &val4)
    {
        reinterpret_cast<VertexIterator<T1> *>(this)->Write(val1);
        reinterpret_cast<VertexIterator<T2> *>(this)->Write(val2);
        reinterpret_cast<VertexIterator<T3> *>(this)->Write(val3);
        reinterpret_cast<VertexIterator<T4> *>(this)->Write(val4);
    }

    /**
      \brief The size of one vertex.
      \return The sum of the element sizes.
    */
    // 0x82EEF2D0: VertexIterator4<VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat4, VertexTypeFloat2>
    static unsigned int GetStride()
    {
        return VertexIterator<T1>::GetStride() + VertexIterator<T2>::GetStride() +
               VertexIterator<T3>::GetStride() + VertexIterator<T4>::GetStride();
    }
};

/// Writes vertices of five elements, of the vertex element types T1 to T5.
template <typename T1, typename T2, typename T3, typename T4, typename T5>
class VertexIterator5 : public VertexIteratorBaseClass
{
public:
    /**
      \brief Writes one vertex.
      \param val1  The first element (a value its element type's VertexIterator<T>::Write takes).
      \param val2  The second element.
      \param val3  The third element.
      \param val4  The fourth element.
      \param val5  The fifth element.
    */
    // 0x82EF0C30: VertexIterator5<VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1>::Write<float, float, float, float, float>
    template <typename U1, typename U2, typename U3, typename U4, typename U5>
    void Write(const U1 &val1, const U2 &val2, const U3 &val3, const U4 &val4, const U5 &val5)
    {
        reinterpret_cast<VertexIterator<T1> *>(this)->Write(val1);
        reinterpret_cast<VertexIterator<T2> *>(this)->Write(val2);
        reinterpret_cast<VertexIterator<T3> *>(this)->Write(val3);
        reinterpret_cast<VertexIterator<T4> *>(this)->Write(val4);
        reinterpret_cast<VertexIterator<T5> *>(this)->Write(val5);
    }

    /**
      \brief The size of one vertex.
      \return The sum of the element sizes.
    */
    // 0x82EF1560: VertexIterator5<VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1, VertexTypeFloat1>
    static unsigned int GetStride()
    {
        return VertexIterator<T1>::GetStride() + VertexIterator<T2>::GetStride() +
               VertexIterator<T3>::GetStride() + VertexIterator<T4>::GetStride() +
               VertexIterator<T5>::GetStride();
    }
};

} // namespace renderengine

#endif // RENDERENGINE_VERTEXITERATOR_H
