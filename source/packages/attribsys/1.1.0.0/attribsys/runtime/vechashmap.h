// (c) Electronic Arts. All Rights Reserved.

/// \file
/// VecHashMap, the open-addressing hash map from 64-bit keys to object pointers that the attribute
/// system keeps its classes (Attrib::ClassTable) and each class's collections
/// (Attrib::ClassPrivate::CollectionHashMap) in.
///
/// The binary has no source file for it (an attribsys library internal, only instantiated); the
/// template is written from its two instances. The address comments name the instance:
///   <Collection>  VecHashMap<unsigned __int64,Attrib::Collection,Attrib::Class::TablePolicy,1,96>
///   <Class>       VecHashMap<unsigned __int64,Attrib::Class,Attrib::Class::TablePolicy,0,16>

#ifndef ATTRIBSYS_RUNTIME_VECHASHMAP_H
#define ATTRIBSYS_RUNTIME_VECHASHMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include <new>

namespace Attrib {

/// The number of nodes a hash table made for count entries gets (the TableSize of the table
/// policies, Attrib::Class::TablePolicy and Attrib::HashMapTablePolicy); this build returns count
/// unchanged (0x830E3F68 is a bare return).
unsigned int AdjustHashTableSize(unsigned int count);

} // namespace Attrib

/**
  \brief Rotates a value left and cuts it to its low 32 bits: the key index of the table policies
  (Attrib::Class::TablePolicy::KeyIndex).
  \param v       The value (a 64-bit key).
  \param amount  Bits to rotate by.
  \return        The low 32 bits of v rotated left by amount.
*/
// 0x830E4998: RotateNTo32<unsigned __int64>
template <typename T>
inline unsigned int RotateNTo32(T v, unsigned int amount)
{
#if defined(SK8_PC)
    // amount 0 (or the full width) makes one of the shifts as wide as the type: PowerPC's
    // srd / sld give 0 for that, C++ leaves it undefined (clang then folds the tables' index
    // computation into garbage). The console's results, defined.
    const unsigned int right = (unsigned int)(sizeof(T) * 8) - amount;
    const T high = right >= sizeof(T) * 8 ? (T)0 : (T)(v >> right);
    const T low = amount >= sizeof(T) * 8 ? (T)0 : (T)(v << amount);
    return (unsigned int)(high | low);
#else
    return (unsigned int)((v >> (sizeof(T) * 8 - amount)) | (v << amount));
#endif
}

/**
  \brief A hash map from KeyType to T * by open addressing (linear probing) in a node table that
  TablePolicy allocates, sizes and hashes into.

  A lookup probes from the key's home node no further than MaxSearch of that node (how far the
  keys that hash there were placed); removing a key moves the last key of its chain into the gap.
  Adding to a full table, or making a chain longer than kMaxCollision, rebuilds the table in the
  size TablePolicy::GrowRequest asks for. An empty node points at itself, and its key reads as 0,
  which therefore cannot be a key.

  \param KeyType        The key type.
  \param T              The value type; the map stores T pointers.
  \param TablePolicy    Static Alloc, Free, TableSize, GrowRequest, KeyIndex and WrapIndex of the table.
  \param kOwnsValues    Clear deletes the values still in the map.
  \param kMaxCollision  The longest chain allowed before the table grows.
*/
template <typename KeyType, typename T, typename TablePolicy, bool kOwnsValues, int kMaxCollision>
class VecHashMap
{
public:
    /**
      \brief Makes an empty map.
      \param reservationSize  Number of keys to make room for (0: no table yet).
    */
    // 0x830E7EA0: <Collection>
    // 0x830E5DA8: <Class>
    VecHashMap(unsigned int reservationSize)
        : mTable(NULL), mTableSize(0), mNumEntries(0), mFixedAlloc(0), mWorstCollision(0)
    {
        if (reservationSize != 0)
            RebuildTable(reservationSize);
    }

    // 0x830E70A0: <Collection>
    // 0x830E70A8: <Class>
    ~VecHashMap() { Clear(); }

    /// \return  Whether index is a node of the table that holds a key.
    // 0x830EAFB0: <Collection>
    // 0x830E5DF8: <Class>
    bool ValidIndex(unsigned int index) const { return index < mTableSize && mTable[index].IsValid(); }

    /// \return  The key in the node at index (0 for an empty node).
    // 0x830EAE60: <Collection>
    // 0x830E4A80: <Class>
    KeyType GetKeyAtIndex(unsigned int index) const { return mTable[index].Key(); }

    T *GetPtrAtIndex(unsigned int index) const;

    /// \return  Number of keys in the map.
    // 0x830EAE10: <Collection>
    // 0x830E47E8: <Class>
    unsigned int Size() const { return mNumEntries; }

    unsigned int Capacity() const;

    /**
      \brief Empties the map (deleting the values when the map owns them) and frees its table,
      unless the table is a buffer given to SetTableBuffer.
    */
    // 0x830E5FA8: <Collection>
    // 0x830E60A0: <Class>
    void Clear()
    {
        if (kOwnsValues)
        {
            for (unsigned int i = 0; i < mTableSize && mNumEntries != 0; ++i)
            {
                if (mTable[i].IsValid())
                {
                    delete mTable[i].Get();
                    --mNumEntries;
                }
            }
        }

        if (!mFixedAlloc)
        {
            if (mTable != NULL)
                TablePolicy::Free(mTable, mTableSize * sizeof(Node));
            mTable = NULL;
            mTableSize = 0;
        }

        mNumEntries = 0;
        mWorstCollision = 0;
    }

    /**
      \brief Adds a key and its value; then rebuilds the table bigger if a chain got longer than
      kMaxCollision.
      \param key  The key (not 0).
      \param ptr  Its value.
      \return     false if the key was already in the map (its value is left as it was).
    */
    // 0x830EB778: <Collection>
    // 0x830E70B0: <Class>
    bool Add(KeyType key, T *ptr)
    {
        const bool added = InternalAdd(key, ptr);
        if (mWorstCollision > kMaxCollision)
            RebuildTable(TablePolicy::GrowRequest(mTableSize, true));
        return added;
    }

    /**
      \brief Removes the key in the node at actualIndex from the map.
      \param actualIndex  The node (FindIndex).
      \return             The key's value, or NULL if the node holds no key.
    */
    // 0x830EB8A0: <Collection>
    // 0x830E7200: <Class>
    T *RemoveIndex(unsigned int actualIndex)
    {
        if (!ValidIndex(actualIndex))
            return NULL;

        // Empty the node, then close the gap: each UpdateSearchLength step moves a key into the
        // gap and returns the node that key left, or an index past the table when none moved.
        T *ptr = mTable[actualIndex].Get();
        const KeyType key = mTable[actualIndex].Key();
        mTable[actualIndex].Invalidate();
        --mNumEntries;

        unsigned int nextIndex = UpdateSearchLength(TablePolicy::KeyIndex(key, mTableSize, 0), actualIndex);
        while (nextIndex < mTableSize)
            nextIndex = UpdateSearchLength(nextIndex, nextIndex);

        return ptr;
    }

    /**
      \brief Removes a key from the map.
      \return  The key's value, or NULL if the key is not in the map.
    */
    // 0x830EBB80: <Collection>
    // 0x830E7EF0: <Class>
    T *Remove(KeyType key) { return RemoveIndex(FindIndex(key)); }

    void DeleteIndex(unsigned int actualIndex);

    void Delete(KeyType key);

    /**
      \brief Finds the node of a key.
      \return  The node's index, or the table size if the key is not in the map.
    */
    // 0x830EAFE8: <Collection>
    // 0x830E5E30: <Class>
    unsigned int FindIndex(KeyType key) const
    {
        if (mNumEntries == 0)
            return mTableSize;

        // Probe from the key's home node, no further than the keys that hash there were placed.
        unsigned int index = TablePolicy::KeyIndex(key, mTableSize, 0);
        const unsigned int maxSearch = mTable[index].MaxSearch();
        for (unsigned int searched = 0; searched < maxSearch && mTable[index].Key() != key; ++searched)
            index = TablePolicy::WrapIndex(index + 1, mTableSize, 0);

        return (mTable[index].Key() == key) ? index : mTableSize;
    }

    /// \return  The value of key, or NULL if the key is not in the map.
    // 0x830EB0B0: <Collection>
    // 0x830E5EF8: <Class>
    T *Find(KeyType key) const
    {
        if (key == 0)       // the key of an empty node
            return NULL;

        const unsigned int index = FindIndex(key);
        if (ValidIndex(index))
            return mTable[index].Get();

        return NULL;
    }

    /**
      \brief The first node after startPoint that holds a key. Iterating (Attrib::ScanForValidKey):
      index = GetNextValidIndex(index), while ValidIndex(index).
      \return  Its index, or an index past the table when there is none (the table size when the
               map has no table).
    */
    // 0x830EAE88: <Collection>
    // 0x830E4AA8: <Class>
    unsigned int GetNextValidIndex(unsigned int startPoint) const
    {
        if (mTable != NULL)
        {
            unsigned int index;
            for (index = startPoint + 1; index < mTableSize && !mTable[index].IsValid(); ++index) { }

            return index;
        }

        return mTableSize;
    }

    /// Rebuilds the table to hold count keys; 0 frees the table of an empty map.
    // 0x830EB7F8: <Collection>
    // 0x830E5FA0: <Class>
    void Reserve(unsigned int count) { RebuildTable(count); }

    /**
      \brief Moves the keys into a table in buffer, which the map then neither frees nor grows; or,
      with no buffer, into a table of its own of the same number of nodes.
      \param buffer  Memory for the table, or NULL.
      \param bytes   Size of the table in bytes (GetTableNodeSize() per node).
    */
    // 0x830EB800: <Collection>
    void SetTableBuffer(void *buffer, unsigned int bytes)
    {
        const unsigned int tableSize = bytes / sizeof(Node);
        Node *oldTable = mTable;
        const bool needFree = !mFixedAlloc;
        const unsigned int oldTableSize = mTableSize;

        mNumEntries = 0;
        mWorstCollision = 0;
        if (buffer == NULL)
        {
            mFixedAlloc = 0;
            mTableSize = (unsigned short)tableSize;
            if (mTableSize != 0)
                mTable = static_cast<Node *>(TablePolicy::Alloc(mTableSize * sizeof(Node)));
            else
                mTable = NULL;
        }
        else
        {
            mFixedAlloc = 1;
            mTableSize = (unsigned short)tableSize;
            mTable = static_cast<Node *>(buffer);
        }

        CopyFromOldTable(oldTable, oldTableSize, needFree);
    }

    /// \return  Size of a table node in bytes.
    // 0x830EAE18: <Collection>
    unsigned int GetTableNodeSize() const { return sizeof(Node); }

private:
    /**
      \brief A table node: a key and its value, or empty, and MaxSearch for the keys whose home
      node this is.

      The table keeps one invariant: every key lies at most MaxSearch nodes past its home node
      (wrapping around the end of the table), and MaxSearch is exactly the distance of the
      farthest of them. A lookup therefore stops after MaxSearch nodes; adding a key raises its
      home node's MaxSearch to the distance the key landed at (SetSearchLength); removing one
      moves the last key of the chain into the gap and lowers MaxSearch to the new last key
      (UpdateSearchLength, ResetSearchLength). mWorstCollision is the largest MaxSearch.

      An empty node stores a pointer to itself in place of the value (so any value, NULL
      included, can be stored), and its key reads as 0.
    */
    class Node
    {
    public:
        // 0x830E5740: <Collection>
        // 0x830E4958: <Class>
        Node() { Invalidate(); mMax = 0; }

        // 0x830E5778: <Collection>
        // 0x830E4918: <Class>
        Node(KeyType key, T *ptr) : mKey(key), mPtr(ptr) { }

        const Node &operator=(const Node &);

        bool operator==(const Node &) const;

        bool operator==(KeyType) const;

        bool operator!=(const Node &) const;

        bool operator!=(KeyType) const;

        bool operator<(const Node &) const;

        bool operator<(KeyType) const;

        // 0x830E5710: <Collection>
        // 0x830E48C0: <Class>
        bool IsValid() const { return reinterpret_cast<const void *>(mPtr) != this; }

        // 0x830EAE28: <Collection>
        // 0x830E4928: <Class>
        void Invalidate() { mKey = 0; mPtr = reinterpret_cast<T *>(this); }

        // 0x830E5728: <Collection>
        // 0x830E48D8: <Class>
        T *Get() const { return IsValid() ? mPtr : NULL; }

        // 0x830E5758: <Collection>
        // 0x830E48F0: <Class>
        KeyType Key() const { return IsValid() ? mKey : 0; }

        // 0x830EAE20: <Collection>
        // 0x830E4910: <Class>
        unsigned int MaxSearch() const { return mMax; }

        // 0x830EAE38: <Collection>
        // 0x830E4970: <Class>
        void ResetSearchLength(unsigned int searchLen) { mMax = searchLen; }

        // Only ever lengthens (adding); ResetSearchLength shortens after a removal.
        // 0x830E5788: <Collection>
        // 0x830E4938: <Class>
        void SetSearchLength(unsigned int searchLen) { mMax = (mMax > searchLen) ? mMax : searchLen; }

        // 0x830EAE40: <Collection>
        // 0x830E4978: <Class>
        void Move(Node &src) { mKey = src.mKey; mPtr = src.mPtr; src.Invalidate(); }

    private:
        Node(const Node &);

        KeyType mKey;
        T *mPtr;
        unsigned int mMax;      ///< How far past this node the keys that hash to it lie.
    };

    /**
      \brief Adds a key and its value to the table (rebuilding it bigger first when it is full).
      \return  false if the key was already in the table.
    */
    // 0x830E7318: <Collection>
    // 0x830E6110: <Class>
    bool InternalAdd(KeyType key, T *ptr)
    {
        if (mNumEntries == mTableSize)
            RebuildTable(TablePolicy::GrowRequest(mTableSize, false));

        const unsigned int targetIndex = TablePolicy::KeyIndex(key, mTableSize, 0);

        // Probe to the first empty node (a key already in the table is not added again); the
        // home node remembers how far the probe went.
        unsigned int searchLength = 0;
        unsigned int index = targetIndex;
        while (mTable[index].IsValid())
        {
            if (mTable[index].Key() == key)
                return false;
            index = TablePolicy::WrapIndex(index + 1, mTableSize, 0);
            ++searchLength;
        }
        new (&mTable[index]) Node(key, ptr);

        mTable[targetIndex].SetSearchLength(searchLength);
        if (searchLength > mWorstCollision)
            mWorstCollision = (unsigned short)searchLength;
        ++mNumEntries;
        return true;
    }

    /**
      \brief One step of closing the gap a removal left at freeIndex: moves the last key of the
      chain of targetIndex (the chain running through freeIndex when the two are equal) into the
      gap and shortens that chain's MaxSearch.
      \param targetIndex  Home node of the chain to take the key from.
      \param freeIndex    The empty node.
      \return             The node the moved key left (the next gap), or an index past the table
                          when no chain runs through the gap.
    */
    // 0x830EB158: <Collection>
    // 0x830E6330: <Class>
    unsigned int UpdateSearchLength(unsigned int targetIndex, unsigned int freeIndex)
    {
        if (targetIndex == freeIndex)
        {
            if (mTable[freeIndex].MaxSearch() > 0)
                targetIndex = freeIndex;
            else
            {
                // Find the chain running through the free node: the first home node at most
                // mWorstCollision nodes back whose chain reaches it (none: nothing to close up).
                targetIndex = TablePolicy::WrapIndex(mTableSize - mWorstCollision + freeIndex, mTableSize, 0);
                unsigned int searchLen = mWorstCollision;
                while (mTable[targetIndex].MaxSearch() < searchLen && searchLen != 0)
                {
                    targetIndex = TablePolicy::WrapIndex(targetIndex + 1, mTableSize, 0);
                    --searchLen;
                }
                if (searchLen == 0)
                    return (unsigned int)-1;
            }
        }

        // Move the last key of targetIndex's chain into the free node (lastIndex == freeIndex:
        // the free node was the chain's last).
        const unsigned int maxSearch = mTable[targetIndex].MaxSearch();
        const unsigned int lastIndex = TablePolicy::WrapIndex(targetIndex + maxSearch, mTableSize, 0);
        if (freeIndex != lastIndex)
            mTable[freeIndex].Move(mTable[lastIndex]);

        // The chain now ends at its last remaining key.
        unsigned int newMaxSearch = 0;
        for (unsigned int i = 1; i < maxSearch; ++i)
        {
            const unsigned int index = TablePolicy::WrapIndex(targetIndex + i, mTableSize, 0);
            if (TablePolicy::KeyIndex(mTable[index].Key(), mTableSize, 0) == targetIndex)
                newMaxSearch = i;
        }
        mTable[targetIndex].ResetSearchLength(newMaxSearch);

        // One of the longest chains got shorter: the longest may now be shorter (never longer).
        if (maxSearch == mWorstCollision && mTable[freeIndex].MaxSearch() < mWorstCollision && newMaxSearch < maxSearch)
        {
            const Node *node = mTable;
            const unsigned int oldWorstCollision = mWorstCollision;
            mWorstCollision = 0;
            for (unsigned int i = 0; i < mTableSize && mWorstCollision < oldWorstCollision; ++i, ++node)
            {
                if (node->MaxSearch() > mWorstCollision)
                    mWorstCollision = (unsigned short)node->MaxSearch();
            }
        }
        return lastIndex;
    }

    /**
      \brief Fills the new table with empty nodes and adds the keys of the old one again (their
      home nodes depend on the table size).
      \param oldTable      The previous table (may be NULL).
      \param oldTableSize  Its number of nodes.
      \param needFree      Free the old table afterwards (it was not a SetTableBuffer buffer).
    */
    // 0x830E6260: <Collection>
    // 0x830E6530: <Class>
    void CopyFromOldTable(Node *oldTable, unsigned int oldTableSize, bool needFree)
    {
        for (unsigned int i = 0; i < mTableSize; ++i)
            new (&mTable[i]) Node();

        if (oldTable != NULL)
        {
            for (unsigned int i = 0; i < oldTableSize; ++i)
            {
                if (oldTable[i].IsValid())
                    InternalAdd(oldTable[i].Key(), oldTable[i].Get());
            }

            if (needFree)
                TablePolicy::Free(oldTable, oldTableSize * sizeof(Node));
        }
    }

    /**
      \brief Rehashes the keys into a new table for requestedCount keys; while a chain is still
      longer than kMaxCollision, into a table one key bigger (every home node moves with the size).
      requestedCount 0 only frees the table of an empty map.
    */
    // 0x830E7130: <Collection>
    // 0x830E47F0: <Class>
    void RebuildTable(unsigned int requestedCount)
    {
        if (requestedCount == 0)
        {
            // (mTableSize is kept; GetNextValidIndex checks for the missing table.)
            if (!mFixedAlloc && mNumEntries == 0 && mTable != NULL)
            {
                TablePolicy::Free(mTable, mTableSize * sizeof(Node));
                mTable = NULL;
            }
            return;
        }

        unsigned int newTableSize = requestedCount - 1;
        do
        {
            ++newTableSize;
            const unsigned int tableSize = TablePolicy::TableSize(newTableSize);

            Node *oldTable = mTable;
            const unsigned int oldTableSize = mTableSize;

            mNumEntries = 0;
            mWorstCollision = 0;
            mTableSize = (unsigned short)tableSize;
            mTable = static_cast<Node *>(TablePolicy::Alloc(mTableSize * sizeof(Node)));

            CopyFromOldTable(oldTable, oldTableSize, true);
        }
        while (mWorstCollision > kMaxCollision);
    }

    void ValidateTable() const;

    Node *mTable;
    unsigned short mTableSize;          ///< Number of nodes.
    unsigned short mNumEntries;         ///< Number of keys.
    unsigned short mFixedAlloc;         ///< The table is a SetTableBuffer buffer: never freed or grown.
    unsigned short mWorstCollision;     ///< The longest chain (largest MaxSearch).
};

#endif // ATTRIBSYS_RUNTIME_VECHASHMAP_H
