// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fixed-capacity circular buffers of the audio code: Buffer and its SmallBuffer/LargeBuffer storage.

#ifndef AUDIO_BUFFERUTIL_HPP
#define AUDIO_BUFFERUTIL_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Audio {

/// Circular buffer of T with a fixed capacity: Add writes the next slot and wraps around to the first
/// once the buffer is full, Find looks an item up (both in bufferutil.cpp). The storage is the derived
/// class's array, reached through GetItem/SetItem.
template <typename T>
class Buffer
{
    int mIndex;
    int mSize;

    Buffer();

public:
    Buffer(int size);

    virtual ~Buffer();

    int Add(const T &item);

    virtual const T &GetItem(int index) const = 0;

    // Overload pairs in source order (PDB lines 29/30 and 35/41): the compiler puts the last-declared
    // overload first in the vtable, which gives the binary's slots (SetItem(T &) 2, SetItem(const T &) 3,
    // operator[] const 5, operator[] 6).
    virtual void SetItem(int index, const T &item);

    virtual void SetItem(int index, T &item);

    virtual const T &Find(const T &item) const;

    virtual T &operator[](int index);

    virtual const T &operator[](int index) const;

    int Capacity() const;
};

/// Buffer with room for 30 items (the pedestrian state manager's PedIdPair buffer).
template <typename T>
class LargeBuffer : public Buffer<T>
{
    T mArray[30];

public:
    LargeBuffer();

    virtual ~LargeBuffer();

    virtual const T &GetItem(int index) const;

    virtual void SetItem(int index, const T &item);

    virtual void SetItem(int index, T &item);
};

/// Buffer with room for 15 items (Sk8SpeechSystem's PedestrianSpeechIdent buffers).
template <typename T>
class SmallBuffer : public Buffer<T>
{
    T mArray[15];

public:
    SmallBuffer();

    virtual ~SmallBuffer();

    virtual const T &GetItem(int index) const;

    virtual void SetItem(int index, const T &item);

    virtual void SetItem(int index, T &item);
};

/**
  \brief Creates an empty buffer.
  \param size  Capacity: the number of items of the derived class's array.
*/
// 0x828C96C8: Buffer<PedestrianSpeechIdent>
// 0x82959988: Buffer<PedIdPair>
template <typename T>
inline Buffer<T>::Buffer(int size)
: mIndex(0),
  mSize(size)
{
}

// 0x828C9450: Buffer<PedestrianSpeechIdent>
// 0x829597A0: Buffer<PedIdPair>
template <typename T>
inline Buffer<T>::~Buffer()
{
}

/// The base class has no storage: SetItem does nothing.
// 0x828C9488: Buffer<PedestrianSpeechIdent>
// 0x829597D8: Buffer<PedIdPair>
template <typename T>
inline void Buffer<T>::SetItem(int index, const T &item)
{
}

// 0x828C9490: Buffer<PedestrianSpeechIdent>
// 0x829597E0: Buffer<PedIdPair>
template <typename T>
inline void Buffer<T>::SetItem(int index, T &item)
{
}

/**
  \brief Returns the item in slot index (asserted to be in range).
  \param index  Slot, 0 to Capacity() - 1.
  \return       The item, through the derived class's GetItem.
*/
// The asserts report the original header's lines 36 and 42 (#line).
// 0x828C9498: Buffer<PedestrianSpeechIdent>
// 0x829597E8: Buffer<PedIdPair>
#line 33
template <typename T>
inline T &Buffer<T>::operator[](int index)
{
    XCORE_ASSERT(index < mSize && index > -1);
    return const_cast<T &>(GetItem(index));
}

// 0x828C9538: Buffer<PedestrianSpeechIdent>
// 0x82959888: Buffer<PedIdPair>
#line 39
template <typename T>
inline const T &Buffer<T>::operator[](int index) const
{
    XCORE_ASSERT(index < mSize && index > -1);
    return GetItem(index);
}

// Buffer<T>::Add and Find are defined in bufferutil.cpp (out of line, as the binary has them).















// 0x828C95D8: Buffer<PedestrianSpeechIdent>
template <typename T>
inline int Buffer<T>::Capacity() const
{
    return mSize;
}

// 0x828D3450: SmallBuffer<PedestrianSpeechIdent>
template <typename T>
inline SmallBuffer<T>::SmallBuffer()
: Buffer<T>(15)
{
}

// 0x828D3548: SmallBuffer<PedestrianSpeechIdent>
template <typename T>
inline SmallBuffer<T>::~SmallBuffer()
{
}

// 0x828D34B0: SmallBuffer<PedestrianSpeechIdent>
template <typename T>
inline const T &SmallBuffer<T>::GetItem(int index) const
{
    return mArray[index];
}

// 0x828D34C8: SmallBuffer<PedestrianSpeechIdent>
template <typename T>
inline void SmallBuffer<T>::SetItem(int index, const T &item)
{
    mArray[index] = item;
}

// 0x828D3508: SmallBuffer<PedestrianSpeechIdent>
template <typename T>
inline void SmallBuffer<T>::SetItem(int index, T &item)
{
    mArray[index] = item;
}

// 0x8295C3E8: LargeBuffer<PedIdPair>
template <typename T>
inline LargeBuffer<T>::LargeBuffer()
: Buffer<T>(30)
{
}

// 0x8295C4C0: LargeBuffer<PedIdPair>
template <typename T>
inline LargeBuffer<T>::~LargeBuffer()
{
}

// 0x8295C438: LargeBuffer<PedIdPair>
template <typename T>
inline const T &LargeBuffer<T>::GetItem(int index) const
{
    return mArray[index];
}

// 0x8295C450: LargeBuffer<PedIdPair>
template <typename T>
inline void LargeBuffer<T>::SetItem(int index, const T &item)
{
    mArray[index] = item;
}

// 0x8295C488: LargeBuffer<PedIdPair>
template <typename T>
inline void LargeBuffer<T>::SetItem(int index, T &item)
{
    mArray[index] = item;
}

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_BUFFERUTIL_HPP
