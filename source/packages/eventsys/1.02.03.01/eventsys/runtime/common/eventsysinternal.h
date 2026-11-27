// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EventSys internals: the allocator EventSys allocates from, the EASTL allocator of its
/// containers, and vechashmap, the open-addressing hash map Hermes finds its port/message handler
/// lists in; the EventSys debugger link (Debug::IComms, Debug::Stream) at the end.
///
/// The inline functions sit on their original lines (the asserts report them), hence the gaps.

#ifndef EVENTSYS_RUNTIME_COMMON_EVENTSYSINTERNAL_H
#define EVENTSYS_RUNTIME_COMMON_EVENTSYSINTERNAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/eventsys.h"
#include "xcore/impl/assert.h"
#include "EASTL/algorithm.h"

#include <new>
















namespace EventSys {
namespace Internal {


/// The allocator EventSys::Init was given (InitParameters::allocator): the event queues, Hermes,
/// the sequencers and their containers allocate from it, each allocation named after its owner.
extern IAllocator *Allocator;




/// Allocates (frees) through Allocator, naming the allocation.
// 0x8371D9B8, 0x8371D9E0
inline void *Alloc(unsigned int bytes, const char *name) { return Allocator->Alloc(bytes, name); }

inline void Free(void *mem, unsigned int bytes, const char *name) { Allocator->Free(mem, bytes, name); }


















/**
  \brief The EASTL allocator of EventSys's containers (Hermes's handler lists and handler-key
  map, the sequencer's and the data resolvers' maps).

  Everything comes from Allocator, named "EventSequencer::stl"; alignment requests are not
  passed on.
*/
class eastl_alloc
{
public:




    // 0x8371DA08 get_name, 0x8371DA18 set_name, 0x8371DA20 / 0x8371DA28 constructors,
    // 0x8371DA30 / 0x8371DA50 allocate, 0x8371DA70 deallocate
    const char *get_name() const { return "EventSequencer::stl"; }
    void set_name(const char *) { }

    eastl_alloc(const char *pName) { }
    eastl_alloc(const eastl_alloc &x, const char *) { }

    eastl_alloc &operator=(const eastl_alloc &) { return *this; }





    void *allocate(unsigned int n, int /*flags*/ = 0) { return Alloc(n, get_name()); }
    void *allocate(unsigned int n, unsigned int /*alignment*/, unsigned int /*offset*/, int /*flags*/ = 0) { return Alloc(n, get_name()); }
    void deallocate(void *p, unsigned int n) { Free(p, n, get_name()); }
};















/// v rotated left by amount, cut to its low 32 bits (the hash policies' key index).
// 0x83721E70: RotateNTo32<unsigned __int64>
template <typename T>
inline unsigned int RotateNTo32(T v, unsigned int amount)
{
#if defined(SK8_PC)
    // Every caller passes amount 0: the right shift is then by the full width. PowerPC's srd
    // gives 0 for that (the result is the low 32 bits of v); in C++ it is undefined, and clang
    // folded the Hermes table's index computation (KeyIndex) into an always-full table.
    const unsigned int right = (unsigned int)(sizeof(T) * 8) - amount;
    const T high = right >= sizeof(T) * 8 ? (T)0 : (T)(v >> right);
    const T low = amount >= sizeof(T) * 8 ? (T)0 : (T)(v << amount);
    return (unsigned int)(high | low);
#else
    return (unsigned int)((v >> (sizeof(T) * 8 - amount)) | (v << amount));
#endif
}




/**
  \brief A hash map from KeyType to ValueType * by open addressing (linear probing) in a node
  table that the Policy allocates, sizes and hashes into.

  A lookup probes from the key's home node no further than MaxSearch of that node (how far the
  keys that hash there were placed); removing a key moves the last key of its chain into the gap.
  Adding to a full table, or making a chain longer than N, rebuilds the table
  (Policy::GrowRequest). An empty node points at itself, and its key reads as 0.

  The only instance: vechashmap64<Hermes::PortMessage, Hermes::System::TablePolicy, 64>, keyed by
  Hermes::System::CreateKey.
*/
template <typename KeyType, typename ValueType, typename Policy, int N>
class vechashmap_base
{
public:














    // 0x83725C38
    // 0x83725B20 (destructor)
    vechashmap_base(unsigned int reservationSize)
        : mTable(NULL), mTableSize(0), mNumEntries(0), mFixedAlloc(0), mWorstCollision(0)
    {
        if (reservationSize != 0)
            RebuildTable(reservationSize);
    }
    ~vechashmap_base() { Clear(); }

    // 0x83725B28 ValidIndex, 0x83725B60 GetPtrAtIndex, 0x83721960 Size

    bool ValidIndex(unsigned int index) const { return index < mTableSize && mTable[index].IsValid(); }
    KeyType GetKeyAtIndex(unsigned int) const;
    ValueType *GetPtrAtIndex(unsigned int index) const { XCORE_ASSERT_MSG(ValidIndex(index), "GetPtrAtIndex passed invalid index."); return mTable[index].Get(); }
    unsigned int Size() const { return mNumEntries; }
    unsigned int Capacity() const;
    // 0x83721970
    void Clear()
    {
        if (!mFixedAlloc)
        {
            Policy::Free(mTable, mTableSize * sizeof(Node));
            mTable = NULL;
            mTableSize = 0;
        }

        mNumEntries = 0;
        mWorstCollision = 0;
    }
    // 0x8372AA78
    bool Add(KeyType key, ValueType *ptr)
    {
        const bool added = InternalAdd(key, ptr);
        if (mWorstCollision > N)
        {
            XCORE_ASSERT_MSG(!mFixedAlloc, "Attempted to grow table with fixed allocation");
            RebuildTable(Policy::GrowRequest(mTableSize, true));
        }
        return added;
    }
    // 0x83728728
    ValueType *RemoveIndex(unsigned int actualIndex)
    {
        if (!ValidIndex(actualIndex))
            return NULL;

        // Empty the node, then close the gap: each UpdateSearchLength step moves a key into the
        // gap and returns the node that key left, or an index past the table when none moved.
        ValueType *ptr = mTable[actualIndex].Get();
        const KeyType key = mTable[actualIndex].Key();
        mTable[actualIndex].Invalidate();
        --mNumEntries;


        unsigned int nextIndex = UpdateSearchLength(Policy::KeyIndex(key, mTableSize, 0), actualIndex);
        while (nextIndex < mTableSize)
            nextIndex = UpdateSearchLength(nextIndex, nextIndex);

        return ptr;
    }

    // 0x8372AAF8
    ValueType *Remove(KeyType key)
    {

        unsigned int index = FindIndex(key);
        return RemoveIndex(index);
    }

    // 0x83725C88
    unsigned int FindIndex(KeyType key) const
    {
        if (mNumEntries == 0)
            return mTableSize;

        // Probe from the key's home node, no further than the keys that hash there were placed.
        // mTableSize: not in the table.
        unsigned int index = Policy::KeyIndex(key, mTableSize, 0);
        const unsigned int maxSearch = mTable[index].MaxSearch();
        for (unsigned int searched = 0; searched < maxSearch && mTable[index].Key() != key; ++searched)
        {
            XCORE_ASSERT_MSG(mTable[index].IsValid(), "Invalid node found during search; table invariant is broken");

            index = Policy::WrapIndex(index + 1, mTableSize, 0);
        }

        return (mTable[index].Key() == key) ? index : mTableSize;
    }
    // 0x83728680
    ValueType *Find(KeyType key) const
    {
        if (key == 0)       // the key of an empty node
            return NULL;

        unsigned int index = FindIndex(key);
        if (ValidIndex(index))
            return mTable[index].Get();

        return NULL;
    }
    // 0x83725BF8
    unsigned int GetNextValidIndex(unsigned int startPoint) const
    {
        // The first node in use after startPoint, or an index past the table. Iterating:
        //
        //     unsigned int i = 0;
        //     if (!map.ValidIndex(i))
        //         i = map.GetNextValidIndex(i);
        //     for (; map.ValidIndex(i); i = map.GetNextValidIndex(i))
        //         ... map.GetPtrAtIndex(i) ...
        //
        // (Hermes::System::Print walks the port/message map this way.)

        unsigned int index;
        for (index = startPoint + 1; index < mTableSize && !mTable[index].IsValid(); ++index) { }


        return index;
    }

    void Reserve(unsigned int);

    void SetTableBuffer(void *, unsigned int);

    unsigned int GetTableNodeSize() const;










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
      included, can be stored), and its key reads as 0, which therefore cannot be a key.
    */










    class Node
    {
    public:
        Node() { Invalidate(); mMax = 0; }                                              // 0x83721B10
        Node(KeyType key, ValueType *ptr) : mKey(key), mPtr(ptr) { }                    // 0x83721AC8
        const Node &operator=(const Node &);
        bool operator==(const Node &) const;
        bool operator==(KeyType) const;
        bool operator!=(const Node &) const;
        bool operator!=(KeyType) const;
        bool operator<(const Node &) const;
        bool operator<(KeyType) const;
        bool IsValid() const { return reinterpret_cast<const void *>(mPtr) != this; }      // 0x83721A98
        void Invalidate() { mPtr = reinterpret_cast<ValueType *>(this); mKey = 0; }       // 0x83721AD8
        ValueType *Get() const { return IsValid() ? mPtr : NULL; }                       // 0x83721AB0
        KeyType Key() const { return IsValid() ? mKey : 0; }                             // 0x83721AE8
        unsigned int MaxSearch() const { return mMax; }                                  // 0x83721B08
        void ResetSearchLength(unsigned int searchLen) { mMax = searchLen; }             // 0x83721B28

        // Only ever lengthens (adding); ResetSearchLength shortens after a removal.
        // 0x837260F0
        void SetSearchLength(unsigned int searchLen) { mMax = eastl::max_alt(mMax, searchLen); }
        // 0x83721B30
        void Move(Node &src) { mKey = src.mKey; mPtr = src.mPtr; src.Invalidate(); }
    private:
        Node(const Node &);
        KeyType mKey;
        ValueType *mPtr;
        unsigned int mMax;      ///< How far past this node the keys that hash to it lie.
    };
    // 0x83728838
    bool InternalAdd(KeyType key, ValueType *ptr)
    {
        if (mNumEntries == mTableSize)
        {
            XCORE_ASSERT_MSG(!mFixedAlloc, "Attempted to add to table with fixed allocation");
            RebuildTable(Policy::GrowRequest(mTableSize, false));
        }

        const unsigned int targetIndex = Policy::KeyIndex(key, mTableSize, 0);

        // Probe to the first empty node (a key already in the table is not added again); the
        // home node remembers how far the probe went.
        unsigned int searchLength = 0;
        unsigned int index = targetIndex;
        while (mTable[index].IsValid())
        {
            if (mTable[index].Key() == key)
                return false;
            index = Policy::WrapIndex(index + 1, mTableSize, 0);
            ++searchLength;
        }
        new (&mTable[index]) Node(key, ptr);

        mTable[targetIndex].SetSearchLength(searchLength);
        if (searchLength > mWorstCollision)
            mWorstCollision = searchLength;
        ++mNumEntries;
        return true;
    }
    // 0x83725D98
    unsigned int UpdateSearchLength(unsigned int targetIndex, unsigned int freeIndex)
    {
        if (targetIndex == freeIndex)
        {
            if (mTable[freeIndex].MaxSearch() > 0)
                targetIndex = freeIndex;
            else
            {
                // Find the chain running through the free node (none: nothing to close up).
                unsigned int searchLen = mWorstCollision;
                targetIndex = Policy::WrapIndex(mTableSize - searchLen + freeIndex, mTableSize, 0);
                for (; searchLen != 0 && mTable[targetIndex].MaxSearch() < searchLen; --searchLen)
                    targetIndex = Policy::WrapIndex(targetIndex + 1, mTableSize, 0);
                if (searchLen == 0)
                    return (unsigned int)-1;
            }
        }
        const unsigned int maxSearch = mTable[targetIndex].MaxSearch();
        XCORE_ASSERT_MSG(maxSearch <= mWorstCollision, "Error in table invariant.");

        // Move the last key of targetIndex's chain into the free node.
        const unsigned int lastIndex = Policy::WrapIndex(targetIndex + maxSearch, mTableSize, 0);
        XCORE_ASSERT_MSG(!mTable[lastIndex].IsValid() || Policy::KeyIndex(mTable[lastIndex].Key(), mTableSize, 0) == targetIndex, "Incorrect max search length found in table.");

        // (lastIndex == freeIndex: the free node was the chain's last.)
        XCORE_ASSERT_MSG(!mTable[freeIndex].IsValid(), "Free node is not invalid!");
        if (freeIndex != lastIndex)
            mTable[freeIndex].Move(mTable[lastIndex]);
        XCORE_ASSERT_MSG(!mTable[lastIndex].IsValid(), "Freed node is not invalid!");

        // The chain now ends at its last remaining key.
        unsigned int newMaxSearch = 0;
        for (unsigned int i = 1; i < maxSearch; ++i)
        {
            const unsigned int index = Policy::WrapIndex(targetIndex + i, mTableSize, 0);
            if (Policy::KeyIndex(mTable[index].Key(), mTableSize, 0) == targetIndex)
                newMaxSearch = i;
        }

        // (The moved key now lies nearer: newMaxSearch < maxSearch.)

        XCORE_ASSERT_MSG(newMaxSearch <= mWorstCollision, "Worst search got worse after making an improvement!");
        mTable[targetIndex].ResetSearchLength(newMaxSearch);
        // One of the longest chains got shorter: the longest may now be shorter (never longer).
        if (maxSearch == mWorstCollision && mTable[freeIndex].MaxSearch() < mWorstCollision && newMaxSearch < maxSearch)
        {
            const Node *node = mTable;
            const unsigned int oldWorstCollision = mWorstCollision;
            mWorstCollision = 0;
            for (unsigned int i = 0; i < mTableSize && mWorstCollision < oldWorstCollision; ++i, ++node)
                if (node->MaxSearch() > mWorstCollision)
                    mWorstCollision = node->MaxSearch();
        }
        return lastIndex;
    }
    // 0x837289B8
    void CopyFromOldTable(Node *oldTable, unsigned int oldSize, bool needFree)
    {
        for (unsigned int i = 0; i < mTableSize; ++i)
            new (&mTable[i]) Node();

        // Add the old table's keys again: their home nodes depend on the table size.
        if (oldTable != NULL)
        {
            for (unsigned int i = 0; i < oldSize; ++i)
                if (oldTable[i].IsValid())
                    InternalAdd(oldTable[i].Key(), oldTable[i].Get());

            if (needFree)
                Policy::Free(oldTable, oldSize * sizeof(Node));
        }
    }
    // 0x837219F8
    void RebuildTable(unsigned int requestedCount)
    {
        if (requestedCount == 0)
            return;

        // Rehash into a table of requestedCount nodes; while a chain is still longer than N,
        // rehash into a table one node larger (every key's home node moves with the size).
        unsigned int newTableSize = requestedCount - 1;
        do
        {
            ++newTableSize;

            Node *oldTable = mTable;
            const unsigned int oldTableSize = mTableSize;

            mNumEntries = 0;
            mWorstCollision = 0;
            mTableSize = Policy::TableSize(newTableSize);
            mTable = static_cast<Node *>(Policy::Alloc(mTableSize * sizeof(Node)));

            CopyFromOldTable(oldTable, oldTableSize, true);
        }
        while (mWorstCollision > N);
    }

    void ValidateTable() const;

    Node *mTable;
    unsigned int mTableSize;                ///< Number of nodes.
    unsigned int mNumEntries;               ///< Number of keys.
    unsigned int mFixedAlloc : 1;           ///< The table buffer is not the map's own: never freed or grown.
    unsigned int mWorstCollision : 31;      ///< The longest chain (largest MaxSearch).
};

/// vechashmap_base with 64-bit keys.
template <typename T, typename U, int N>
class vechashmap64 : public vechashmap_base<unsigned __int64, T, U, N>
{
public:
















    // 0x83728630
    vechashmap64(unsigned int reservationSize) : vechashmap_base<unsigned __int64, T, U, N>(reservationSize) { }

    // The destructor is the implicit one (compiler-generated in the binary).
};

} // namespace Internal

namespace Debug {

/// Debug::SetVerbosity flags: what EventSys reports.
enum eVerbosity
{
    VERBOSE_EVENTS = 1,
    VERBOSE_SEQUENCERS = 2,
    VERBOSE_MESSAGES = 4,
    VERBOSE_COMMS = 8,
    VERBOSE_ALL = 65535,
};

/// The eVerbosity flags that are on (SetVerbosity).
extern int Verbosity;












// 0x8371DA90
inline bool IsVerbose(eVerbosity type) { return (Verbosity & type) != 0; }

/// IComms: the link to the EventSys debugger (Debug::Init): it builds and sends messages (a channel
/// and key/content pairs) and reads the incoming ones. An interface the game provides.
struct IComms
{
    typedef void *Message;

    virtual void *BeginMessage(const char *) = 0;

    virtual void AddMessageContent(void *, const char *, const char *) = 0;

    virtual void CommitMessage(void *) = 0;

    virtual void AbortMessage(void *) = 0;

    virtual int GetMessageChannel(void *, char *, unsigned int) = 0;

    virtual int GetMessageKeyCount(void *) = 0;

    virtual int GetMessageKey(void *, int, char *, unsigned int) = 0;

    virtual int GetMessageContent(void *, int, char *, unsigned int) = 0;

protected:
    IComms();

    virtual ~IComms();
};

/// Stream: one outgoing debugger message, begun on a channel, filled with key/content pairs
/// (Append) and sent with Commit (nothing is sent without a debugger link). Its members are defined
/// in eventsysdebug.cpp.
class Stream
{
    void *mMessage;

public:
    Stream(void *);

    Stream(const char *channel);

    ~Stream();

    void Append(const char *key, const char *data);

    void Commit();
};

} // namespace Debug

namespace Internal {

/// One expression value: a float, an integer or a bool in a 32-bit word.
union ExprValType
{
    float f;
    unsigned int u;
    int i;
    bool b;
};

} // namespace Internal
} // namespace EventSys

namespace EventSys {
namespace Internal {

/// The default memory and growth policy of a vechashmap table: allocation, table sizes, growth
/// and index wrapping.
class DefaultTablePolicy
{
public:
    static void *Alloc(unsigned int);

    static void Free(void *, unsigned int);

    static unsigned int TableSize(unsigned int);

    static unsigned int GrowRequest(unsigned int, bool);

    static unsigned int WrapIndex(unsigned int, unsigned int, unsigned int);
};

} // namespace Internal
} // namespace EventSys

#endif // EVENTSYS_RUNTIME_COMMON_EVENTSYSINTERNAL_H
