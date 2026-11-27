// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EventSys utilities: search in a sorted table stored as an implicit binary tree.

#ifndef EVENTSYS_RUNTIME_EVENTSYSUTIL_H
#define EVENTSYS_RUNTIME_EVENTSYSUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EventSys {
namespace BTree {

/**
  \brief Finds key in a table laid out as a binary search tree in breadth-first order: the
         children of entry i are entries 2i+1 (smaller values) and 2i+2 (larger values).
  \param count  Number of entries in the table.
  \param table  The tree.
  \param key    The value to find.
  \return       The index of key in the table, or an index >= count when the table lacks it.
*/
// 0x827A6C58: Search<const unsigned int, unsigned int>
// 0x83721D68: Search<const EventSys::Data::QueryDesc, unsigned int> (compares QueryDesc::mInputName)
template <typename T, typename Key>
inline unsigned int Search(unsigned int count, T *table, Key key)
{
    unsigned int index = 0;

    while (index < count)
    {
        const T &value = table[index];
        if (value == key)
            break;

        // Descend to the left child, or to the right one when the entry is below the key.
        index = 2 * index + 1 + (value < key);
    }

    return index;
}

} // namespace BTree
} // namespace EventSys

#endif // EVENTSYS_RUNTIME_EVENTSYSUTIL_H
