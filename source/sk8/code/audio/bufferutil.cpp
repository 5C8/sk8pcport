// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Buffer's out-of-line members: adding to and searching the circular buffer.

#include "bufferutil.hpp"

namespace Sk8 {
namespace Audio {

/**
  \brief Stores an item in the next slot, wrapping around to the first slot once the buffer is full
         (the oldest item is overwritten).
  \param item  Item to store.
  \return      1.
*/
// 0x828C9C18: Buffer<PedestrianSpeechIdent>
// 0x829599B0: Buffer<PedIdPair>
template <typename T>
int Buffer<T>::Add(const T &item)
{
    if (mIndex >= mSize)
        mIndex = 0;
    SetItem(mIndex, item);
    ++mIndex;
    return 1;
}

/**
  \brief Looks for a stored item equal to item (T::operator==).
  \param item  Item to look for.
  \return      The stored item, or item itself when none is equal.
*/
// 0x828C9CA0: Buffer<PedestrianSpeechIdent>
// 0x82959A38: Buffer<PedIdPair>
template <typename T>
const T &Buffer<T>::Find(const T &item) const
{
    for (int index = 0; index < mSize; ++index)
    {
        if (item == GetItem(index))
            return GetItem(index);
    }

    return item;
}

} // namespace Audio
} // namespace Sk8
