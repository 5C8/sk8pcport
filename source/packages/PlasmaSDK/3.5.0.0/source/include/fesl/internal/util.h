// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Utilities (string copies, flags, address conversion) and the containers PlasmaSDK keeps
/// on its heap: HeapString, HeapArray, SortedArray (with QuickSort), HeapList and HeapLinkedList.

#ifndef FESL_INTERNAL_UTIL_H
#define FESL_INTERNAL_UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "allocimpl.h"
#include "fesl/debug.h"
#include "fesl/callback.h"
#include <exception>
#include <new>
#include <string.h>

struct DirtyAddrT;

namespace Fesl {

class Address;
class HeapListBlock;

/// Static helpers: checked string copies, heap string copies, flags, checksums, address conversion.
class Utilities
{
public:
    static __int64 GenerateCheckSum(void *passedInData, unsigned int dataSize);
    // 0x83255CC0
    static void StringCopy(char *dst, unsigned int dstSize, const char *src)
    {
        if (src == NULL)
        {
            dst[0] = '\0';
            return;
        }
        strncpy(dst, src, dstSize);

        // Truncated: dst holds the first dstSize characters, without a terminating zero.
        if (strlen(src) >= dstSize)
        {
            FESL_VERIFY(strlen(src) < dstSize && "Warning: StringCopy truncating string!");
            Debug::Instance()->Logf(1024, "Utilities::StringCopy Warning: string truncated!  Tried to copy \"%s\" (length: %d) into buffer sized %d.  \"%s\" is copied...\n\n", src, strlen(src), dstSize, dst);
        }
    }
    // 0x83259CF0
    static void StringNCopy(char *dst, unsigned int dstSize, const char *src, unsigned int amount)
    {
        if (src == NULL)
        {
            dst[0] = '\0';
            return;
        }
        FESL_VERIFY(amount < dstSize && "Warning: StringNCopy truncating string!");
        strncpy(dst, src, (dstSize < amount) ? dstSize : amount);
    }

    /**
      \brief Copies src onto the Plasma heap.
      \param src  The string to copy (may be NULL).
      \return     The copy, NULL when src is NULL.
    */
    // 0x8326A3D0
    static char *StringDup(const char *src)
    {
        if (src == NULL)
        {
            return NULL;
        }

        char *dst = (char *)AllocatorImpl::InternalInstance()->Alloc(strlen(src) + 1, ALLOCATION_TYPE_DEFAULT);
        strcpy(dst, src);
        return dst;
    }

    static void SetFlags(int *v, int flags);

    /**
      \brief Tests flags in v.
      \param v      Value to test.
      \param flags  Flags to test for.
      \return       True when all of flags are set in v.
    */
    // 0x83267FA8
    static bool CheckFlags(int v, int flags)
    {
        v &= flags;
        return v == flags;
    }

    static void ClearFlags(int *v, int flags);

    static bool FeslAddressToDirtySockAddress(Address *fesl, DirtyAddrT *dirty);

    static unsigned int SafeStringAllocSize(const char *str);

    static unsigned int SafeStringAllocSize(const wchar_t *str);

    static void BuildDelimitedString(const __int64 iDs[], unsigned int arrayCount, char *buffer, unsigned int bufferSize, char del);

    static void BuildDelimitedGameString(const char *persistentIds[], unsigned int numIds, char *buffer, unsigned int bufferSize, char del);

    static __int64 GetCurrentSeconds();
};

/// A string kept on the Plasma heap: Set copies it into the buffer (reallocated when it is too
/// small), the destructor frees the buffer.
class HeapString
{
public:
    HeapString();

    ~HeapString();

    /**
      \brief Returns the string (NULL before the first Set).
    */
    // 0x83395448
    operator const char *() const
    {
        return mBuffer;
    }

    void Set(const char *str);

    /**
      \brief Returns the string (NULL before the first Set).
    */
    // 0x8325FA78
    const char *Get() const
    {
        return mBuffer;
    }

private:
    char *mBuffer;
    unsigned int mLength;
};

/// An array of T on the Plasma heap: Allocate constructs numElements elements in place, Clear
/// destroys and frees them.
/// Destroys one HeapArray element. VC8 accepted `a[i].~T()` for an array element type (HeapArray<char [255]>);
/// standard C++ has no pseudo-destructor for arrays, so arrays are destroyed element by element.
template <typename T>
inline void HeapArrayDestroyElement(T &element)
{
    element.~T();
}

template <typename T, size_t N>
inline void HeapArrayDestroyElement(T (&element)[N])
{
    for (size_t i = 0; i < N; i++)
    {
        HeapArrayDestroyElement(element[i]);
    }
}

template <typename T>
class HeapArray
{
public:
    /**
      \brief Creates an empty array.
    */
    // 0x832CDBC8: HeapArray<GameBrowserPlayerImpl> (and 5 others)
    HeapArray()
        : mArray(NULL)
        , mNumElements(0)
    {
    }

    /**
      \brief Destroys and frees the elements (Clear).
    */
    // 0x832CDC10: HeapArray<GameBrowserPlayerImpl> (and 5 others)
    ~HeapArray()
    {
        Clear();
    }

    /**
      \brief Returns the number of elements.
    */
    // 0x832CDC38: HeapArray<GameBrowserPlayerImpl> (and 5 others)
    int NumElements() const
    {
        return mNumElements;
    }

    /**
      \brief Replaces the contents with numElements default-constructed elements.
      \param numElements  Number of elements.
    */
    // 0x832CDC68: HeapArray<GameBrowserPlayerImpl> (and 5 others)
    void Allocate(int numElements)
    {
        Clear();
        mArray = (T *)AllocatorImpl::InternalInstance()->Alloc(sizeof(T) * numElements, ALLOCATION_TYPE_DEFAULT);
        for (int i = 0; i < numElements; i++)
        {
            new (&mArray[i]) T;
        }
        mNumElements = numElements;
    }

    /**
      \brief Resizes the array to newSize elements (Allocate when it is empty).

      As shipped, the first newSize elements are copied bytewise even when the array grows (reading
      past its end), and the elements added when growing are constructed in the old array, which
      is then freed: the new tail of the array is left unconstructed.
      \param newSize  Number of elements.
    */
    // 0x833983F8: HeapArray<__int64>
    void Reallocate(int newSize)
    {
        if (newSize == mNumElements)
        {
            return;
        }

        if (mNumElements == 0)
        {
            Allocate(newSize);
            return;
        }

        T *newArray = (T *)AllocatorImpl::InternalInstance()->Alloc(sizeof(T) * newSize, ALLOCATION_TYPE_DEFAULT);
        memcpy(newArray, mArray, sizeof(T) * newSize);

        if (newSize < mNumElements)
        {
            for (int i = newSize; i < mNumElements; i++)
            {
                HeapArrayDestroyElement(mArray[i]);
            }
        }
        else
        {
            for (int i = mNumElements; i < newSize; i++)
            {
                new (&mArray[i]) T;
            }
        }

        AllocatorImpl::InternalInstance()->Free(mArray, ALLOCATION_TYPE_DEFAULT);
        mArray = newArray;
        mNumElements = newSize;
    }

    /**
      \brief Returns the element at index, NULL when index is past the end.
      \param index  Element index.
    */
    // 0x8339B118: HeapArray<char [255]> (and 2 others)
    T *ElementAt(int index) const
    {
        return (index >= mNumElements) ? NULL : &mArray[index];
    }

    /**
      \brief Returns the elements.
    */
    // 0x83398598: HeapArray<__int64>
    T *Array() const
    {
        return mArray;
    }

    /**
      \brief Destroys the elements and frees the array.
    */
    // 0x832CDD60: HeapArray<GameBrowserPlayerImpl> (and 5 others)
    void Clear()
    {
        if (mArray != NULL)
        {
            for (int i = 0; i < mNumElements; i++)
            {
                HeapArrayDestroyElement(mArray[i]);
            }
            AllocatorImpl::InternalInstance()->Free(mArray, ALLOCATION_TYPE_DEFAULT);
            mArray = NULL;
        }
        mNumElements = 0;
    }

    /**
      \brief Returns the element at index, which must be in range (see ElementAt).
      \param index  Element index.
    */
    // 0x83397FE0: HeapArray<char [255]> (and 2 others)
    T &operator[](int index) const
    {
        return *ElementAt(index);
    }

protected:
    T *mArray;
    int mNumElements;
};

/**
  \brief Sorts array[left..right] in place (quicksort around the middle element).
  \param array    The pointers to sort.
  \param left     First index of the range.
  \param right    Last index of the range.
  \param compare  Returns <0, 0 or >0 as its first argument orders before, with or after the second.
*/
// 0x832D4650: QuickSort<GameBrowserPlayerImpl> (and 5 others)
template <typename T>
void QuickSort(T *array[], int left, int right, int (*compare)(T *, T *))
{
    int leftCur = left;
    int rightCur = right;
    T *pivot = array[(leftCur + rightCur) / 2];

    do
    {
        while ((leftCur < right) && (compare(array[leftCur], pivot) < 0))
        {
            leftCur++;
        }
        while ((rightCur > left) && (compare(array[rightCur], pivot) > 0))
        {
            rightCur--;
        }

        if (leftCur <= rightCur)
        {
            if (leftCur != rightCur)
            {
                T *temp = array[leftCur];
                array[leftCur] = array[rightCur];
                array[rightCur] = temp;
            }
            leftCur++;
            rightCur--;
        }
    } while (leftCur <= rightCur);

    if (left < rightCur)
    {
        QuickSort(array, left, rightCur, compare);
    }
    if (right > leftCur)
    {
        QuickSort(array, leftCur, right, compare);
    }
}

/// A HeapArray of T with a second array of pointers to its elements: Sort orders the pointers
/// (QuickSort) without moving the elements, ElementAt and Find go through the sorted pointers.
template <typename T>
class SortedArray : private HeapArray<T>
{
public:
    /**
      \brief Creates an empty array.
    */
    // 0x832CBC80: SortedArray<GameBrowserPlayerImpl> (and 2 others)
    SortedArray()
        : mpArray(NULL)
    {
    }

    /**
      \brief Frees the pointers and the elements (Clear).
    */
    // 0x832CBCC0: SortedArray<GameBrowserPlayerImpl> (and 2 others)
    ~SortedArray()
    {
        Clear();
    }

    /**
      \brief Returns the number of elements.
    */
    // 0x832CBCF0: SortedArray<GameBrowserPlayerImpl> (and 2 others)
    int NumElements() const
    {
        return HeapArray<T>::NumElements();
    }

    /**
      \brief Returns the element at index in sorted order, NULL when index is past the end.
      \param index  Element index.
    */
    // 0x832CBD20: SortedArray<GameBrowserPlayerImpl> (and 2 others)
    T *ElementAt(int index) const
    {
        return (index >= NumElements()) ? NULL : mpArray[index];
    }

    /**
      \brief Replaces the contents with numElements default-constructed elements, in index order.
      \param numElements  Number of elements.
    */
    // 0x832CBD98: SortedArray<GameBrowserPlayerImpl> (and 2 others)
    void Allocate(int numElements)
    {
        int i;

        Clear();
        HeapArray<T>::Allocate(numElements);
        mpArray = (T **)AllocatorImpl::InternalInstance()->Alloc(sizeof(T *) * numElements, ALLOCATION_TYPE_DEFAULT);
        for (i = 0; i < numElements; i++)
        {
            mpArray[i] = &this->mArray[i];
        }
    }

    /**
      \brief Frees the pointer array, then destroys and frees the elements.
    */
    // 0x832CBE70: SortedArray<GameBrowserPlayerImpl> (and 2 others)
    void Clear()
    {
        if (mpArray != NULL)
        {
            AllocatorImpl::InternalInstance()->Free(mpArray, ALLOCATION_TYPE_DEFAULT);
            mpArray = NULL;
        }
        HeapArray<T>::Clear();
    }

    /**
      \brief Returns the first element (in sorted order) whose GetOrdering() is key, or NULL.
      \param key  Ordering value to look for.
    */
    // 0x832CBEF0: SortedArray<GameBrowserPlayerImpl> (and 1 other)
    T *Find(int key) const
    {
        int i;

        for (i = 0; i < this->mNumElements; i++)
        {
            if (mpArray[i]->GetOrdering() == key)
            {
                return mpArray[i];
            }
        }
        return NULL;
    }

    /**
      \brief Sorts the element pointers with compare.
      \param compare  Returns <0, 0 or >0 as its first argument orders before, with or after the second.
    */
    // 0x832CBFC8: SortedArray<GameBrowserPlayerImpl>
    void Sort(int (*compare)(T *, T *))
    {
        if (NumElements() > 1)
        {
            QuickSort(mpArray, 0, NumElements() - 1, compare);
        }
    }

private:
    T **mpArray;
};

/// A chain of blocks on the Plasma heap (HeapListBlock: next pointer, then the data): Append adds
/// a block of the given size and returns its data, Clear frees them all. HeapLinkedListBase keeps
/// its nodes in one.
class HeapList
{
public:
    HeapList();

    ~HeapList();

    /**
      \brief Returns the number of blocks.
    */
    // 0x83277B08
    int NumElements()
    {
        return mNumElements;
    }

    void *Append(unsigned int size);

    void *GetFirst();

    void RemoveFirst();

    void Clear();

private:
    int mNumElements;
    HeapListBlock *mFirst;
    HeapListBlock *mLast;
};

/// A node of HeapLinkedListBase: the next node, and the item, which Alloc sets (as a copy in a
/// HeapLinkedListItemStatic, as a pointer in a HeapLinkedListItemRef) and Dealloc releases.
template <typename T>
class HeapLinkedListItem
{
public:
    /**
      \brief Nodes are never destroyed one by one: HeapList::Clear frees their blocks.
    */
    // 0x8327B838: HeapLinkedListItem<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    virtual ~HeapLinkedListItem()
    {
    }

    HeapLinkedListItem<T> *mNext;

    virtual T *GetItem() = 0;

    virtual void Alloc(T *item) = 0;

    virtual void Dealloc() = 0;
};

/// A HeapLinkedListBase node that holds its item in place: Alloc constructs it in mItem (copying
/// the given item), Dealloc destroys it.
template <typename T>
class HeapLinkedListItemStatic : public HeapLinkedListItem<T>
{
public:
    /**
      \brief Returns the item stored in the node.
    */
    // 0x8327BA88: HeapLinkedListItemStatic<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    virtual T *GetItem()
    {
        return (T *)mItem;
    }

    /**
      \brief Constructs the item in place, then assigns it a copy of item (when given).
      \param item  The item to copy (may be NULL).
    */
    // 0x8327BAB8: HeapLinkedListItemStatic<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    virtual void Alloc(T *item)
    {
        new (mItem) T;
        if (item != NULL)
        {
            *(T *)mItem = *item;
        }
    }

    /**
      \brief Destroys the item (the node keeps the storage).
    */
    // 0x8327BB80: HeapLinkedListItemStatic<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    virtual void Dealloc()
    {
        GetItem()->~T();
    }

private:
    char mItem[sizeof(T)];
};

/// A HeapLinkedListBase node that only points at its item (lists of references).
template <typename T>
class HeapLinkedListItemRef : public HeapLinkedListItem<T>
{
public:
    /**
      \brief Returns the item the node points at.
    */
    // 0x8327B9F8: HeapLinkedListItemRef<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    virtual T *GetItem()
    {
        return mItem;
    }

    /**
      \brief Points the node at item.
      \param item  The item (the list does not own it).
    */
    // 0x8327BA28: HeapLinkedListItemRef<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    virtual void Alloc(T *item)
    {
        mItem = item;
    }

    /**
      \brief Clears the node's pointer.
    */
    // 0x8327BA58: HeapLinkedListItemRef<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    virtual void Dealloc()
    {
        mItem = NULL;
    }

private:
    T *mItem;
};

/// A singly linked list of T without per-item allocations: the nodes (HeapLinkedListItemStatic
/// holding a copy of the item, or HeapLinkedListItemRef pointing at it) are allocated in blocks
/// on the Plasma heap (mList) and recycled through a free list; the list grows by mGrowBy nodes
/// when the free list runs out.
template <typename T>
class HeapLinkedListBase
{
    typedef int (*SortCompareFunction)(T *, T *);

public:
    /**
      \brief Creates an empty list without nodes (Alloc sets it up).
    */
    // 0x8327A368: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    HeapLinkedListBase()
    {
        mGrowBy = 0;
        mUsedCount = 0;
        mUsedHead = NULL;
        mUsedTail = NULL;
        mFreeHead = NULL;
        mFreeCount = 0;
    }

    /**
      \brief Removes all items and frees the nodes (Dealloc).
    */
    // 0x8327A3F8: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    virtual ~HeapLinkedListBase()
    {
        Dealloc();
    }

    /**
      \brief Empties the list and sets it up with size free nodes.
      \param size        Number of nodes to allocate now.
      \param grow        Number of nodes to add whenever the free nodes run out (0: never grow).
      \param isRef       Nodes point at the items (HeapLinkedListItemRef) instead of holding copies.
      \param isPtrToPtr  Remove finds an item by the pointer stored at its start, not by its address.
    */
    // 0x8327A440: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    void Alloc(unsigned int size, unsigned int grow, bool isRef, bool isPtrToPtr)
    {
        Dealloc();
        mIsRef = isRef;
        mIsPtrToPtr = isPtrToPtr;
        mGrowBy = grow;
        if (size > 0)
        {
            mFreeHead = AllocateItems(size);
        }
        mFreeCount = size;
    }

    /**
      \brief Removes (and destroys) all items and frees all nodes.
    */
    // 0x8327A4C8: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    void Dealloc()
    {
        RemoveAll();
        mGrowBy = 0;
        mUsedCount = 0;
        mUsedHead = NULL;
        mUsedTail = NULL;
        mFreeHead = NULL;
        mFreeCount = 0;
        mList.Clear();
    }

    /**
      \brief Adds itemCount nodes to the end of the free list.
      \param itemCount  Number of nodes.
    */
    // 0x8333B688: HeapLinkedListBase<GameManagerPlayerImpl> (and 1 other)
    void Grow(unsigned int itemCount)
    {
        HeapLinkedListItem<T> *newItems = AllocateItems(itemCount);

        if (mFreeHead == NULL)
        {
            mFreeHead = newItems;
        }
        else
        {
            HeapLinkedListItem<T> *freeTail = mFreeHead;
            while (freeTail->mNext != NULL)
            {
                freeTail = freeTail->mNext;
            }
            freeTail->mNext = newItems;
        }
        mFreeCount += itemCount;
    }

    /**
      \brief Inserts copy at the head (Insert at 0).
      \param copy  The item to copy (or to point at, for a list of references).
      \return      The item in the list, NULL when no node is left.
    */
    // 0x8337AFD0: HeapLinkedListBase<CommTextMessageImpl> (and 1 other)
    T *PushHead(T *copy)
    {
        return Insert(0, copy);
    }

    /**
      \brief Appends copy at the tail (Insert at -1).
      \param copy  The item to copy (or to point at, for a list of references).
      \return      The item in the list, NULL when no node is left.
    */
    // 0x8327A548: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 20 others)
    T *PushTail(T *copy)
    {
        return Insert(-1, copy);
    }

    /**
      \brief Takes a free node (growing the list when there is none and mGrowBy allows), links it
             in and stores copy in it.

      pos 0 inserts at the head; pos outside 0..size-1 appends at the tail; any other pos inserts
      after the node at index pos (that is, at index pos + 1).
      \param pos   Where to insert.
      \param copy  The item to copy (or to point at, for a list of references); may be NULL.
      \return      The item in the list, NULL when no node is free and the list may not grow.
    */
    // 0x8327AF80: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    T *Insert(int pos, T *copy)
    {
        if (mFreeCount == 0)
        {
            if (mGrowBy > 0)
            {
                mFreeHead = AllocateItems(mGrowBy);
                mFreeCount += mGrowBy;
            }
            else
            {
                return NULL;
            }
        }

        HeapLinkedListItem<T> *item = mFreeHead;
        mFreeHead = mFreeHead->mNext;

        HeapLinkedListItem<T> *prev = NULL;
        if ((pos < 0) || (pos >= mUsedCount))
        {
            prev = mUsedTail;
        }
        else if (pos == 0)
        {
            prev = NULL;
        }
        else
        {
            prev = mUsedHead;
            for (int counter = 0; (prev != NULL) && (counter < pos); counter++)
            {
                prev = prev->mNext;
            }
        }

        if ((mUsedHead == NULL) || (prev == NULL))
        {
            item->mNext = mUsedHead;
            mUsedHead = item;
        }
        else
        {
            item->mNext = prev->mNext;
            prev->mNext = item;
        }

        if ((mUsedTail == NULL) || (prev == mUsedTail))
        {
            mUsedTail = item;
        }

        item->Alloc(copy);
        mUsedCount++;
        mFreeCount--;
        return item->GetItem();
    }

    /**
      \brief Unlinks the node of item and returns it to the free list.
      \param item            The item to remove (for an isPtrToPtr list, compared by the pointer
                             stored at its start).
      \param callDestructor  Release the item (Dealloc) first.
    */
    // 0x8327B1C8: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    void Remove(T *item, bool callDestructor)
    {
        HeapLinkedListItem<T> *temp = mUsedHead;
        HeapLinkedListItem<T> *prev = NULL;

        while ((temp != NULL) &&
               ((!mIsPtrToPtr && (temp->GetItem() != item)) ||
                (mIsPtrToPtr && (memcmp(temp->GetItem(), item, sizeof(void *)) != 0))))
        {
            prev = temp;
            temp = temp->mNext;
        }

        if (temp != NULL)
        {
            if (callDestructor)
            {
                temp->Dealloc();
            }

            if (prev != NULL)
            {
                prev->mNext = temp->mNext;
            }
            else
            {
                mUsedHead = temp->mNext;
            }

            if (mUsedTail == temp)
            {
                mUsedTail = prev;
            }

            temp->mNext = mFreeHead;
            mFreeHead = temp;
            mUsedCount--;
            mFreeCount++;
        }
    }

    /**
      \brief Removes and destroys all items (their nodes go to the free list).
    */
    // 0x8327B378: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    void RemoveAll()
    {
        while (mUsedCount > 0)
        {
            Remove(mUsedHead->GetItem(), true);
        }
    }

    /**
      \brief Removes the head item (destroying it).
      \return  The removed item's storage, NULL when the list is empty.
    */
    // 0x8327A588: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 1 other)
    T *PopHead()
    {
        T *result = NULL;

        if (mUsedHead != NULL)
        {
            result = mUsedHead->GetItem();
            Remove(result, true);
        }
        return result;
    }

    /**
      \brief Removes the tail item (destroying it).
      \return  The removed item's storage, NULL when the list is empty.
    */
    // 0x8337B1C0: HeapLinkedListBase<CommTextMessageImpl>
    T *PopTail()
    {
        T *result = NULL;

        if (mUsedTail != NULL)
        {
            result = mUsedTail->GetItem();
            Remove(result, true);
        }
        return result;
    }

    /**
      \brief Returns the item at index, NULL when index is out of range.
      \param index  Item index.
    */
    // 0x8327A610: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 18 others)
    T *Get(int index) const
    {
        if ((index < 0) || (index >= mUsedCount))
        {
            return NULL;
        }

        HeapLinkedListItem<T> *result = mUsedHead;
        for (int counter = 0; (result != NULL) && (counter < index); counter++)
        {
            result = result->mNext;
        }
        return result->GetItem();
    }

    /**
      \brief Returns the number of items.
    */
    // 0x8327A6E0: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 17 others)
    int GetSize() const
    {
        return mUsedCount;
    }

    int GetFreeSize() const;

    /**
      \brief Returns the number of nodes (items and free nodes).
    */
    // 0x832CC560: HeapLinkedListBase<GameBrowserGameImpl> (and 2 others)
    int GetAllocatedSize() const
    {
        return mUsedCount + mFreeCount;
    }

    /**
      \brief Sorts the items with compareFunction: QuickSort orders an array of the nodes (on a
             temporary allocation), which are then relinked in that order.
      \param compareFunction  Returns <0, 0 or >0 as its first argument orders before, with or
                              after the second.
    */
    // 0x832CC5A0: HeapLinkedListBase<GameBrowserGameImpl> (and 4 others)
    void Sort(SortCompareFunction compareFunction)
    {
        HeapLinkedListItem<T> **items;
        int counter;
        HeapLinkedListItem<T> *temp;

        if (mUsedCount <= 1)
        {
            return;
        }

        items = (HeapLinkedListItem<T> **)AllocatorImpl::InternalInstance()->Alloc(sizeof(HeapLinkedListItem<T> *) * mUsedCount, ALLOCATION_TYPE_TEMPORARY_USE);

        counter = 0;
        temp = mUsedHead;
        while (temp != NULL)
        {
            items[counter++] = temp;
            temp = temp->mNext;
        }

        // QuickSort compares nodes; SortCallback hands their items to compareFunction.
        msSortCompareFunction = compareFunction;
        QuickSort(items, 0, mUsedCount - 1, SortCallback);
        msSortCompareFunction = NULL;

        mUsedHead = items[0];
        for (counter = 0; counter < mUsedCount - 1; counter++)
        {
            items[counter]->mNext = items[counter + 1];
        }
        mUsedTail = items[mUsedCount - 1];
        mUsedTail->mNext = NULL;

        AllocatorImpl::InternalInstance()->Free(items, ALLOCATION_TYPE_TEMPORARY_USE);
    }

    /**
      \brief Starts an iteration with GetNext.
      \return  The iteration position (the head node), NULL when the list is empty.
    */
    // 0x832CC780: HeapLinkedListBase<GameBrowserGameImpl> (and 16 others)
    void *GetHeadPos() const
    {
        return (mUsedHead != NULL) ? mUsedHead : NULL;
    }

    /**
      \brief Returns the item at pos and moves pos to the next node.
      \param pos  Iteration position from GetHeadPos or the previous GetNext; NULL at the end.
      \return     The item, NULL when pos is NULL.
    */
    // 0x832CC7E0: HeapLinkedListBase<GameBrowserGameImpl> (and 16 others)
    T *GetNext(void *&pos) const
    {
        T *result = NULL;
        if (pos != NULL)
        {
            HeapLinkedListItem<T> *wrapper = (HeapLinkedListItem<T> *)pos;
            if (wrapper != NULL)
            {
                result = wrapper->GetItem();
            }
            pos = wrapper->mNext;
        }
        return result;
    }

    /**
      \brief Allocates count nodes (of the list's kind) as one block of mList, linked in order.
      \param count  Number of nodes (at least 1).
      \return       The first node; the last one's mNext is NULL.
    */
    // 0x8327B3E0: HeapLinkedListBase<XB360MessengerInterceptor::QueuedTransaction> (and 22 others)
    HeapLinkedListItem<T> *AllocateItems(unsigned int count)
    {
        FESL_VERIFY(count > 0 && "Invalid allocation.");

        if (mIsRef)
        {
            HeapLinkedListItemRef<T> *result = (HeapLinkedListItemRef<T> *)mList.Append(sizeof(HeapLinkedListItemRef<T>) * count);
            for (unsigned int counter = 0; counter < count - 1; counter++)
            {
                new (&result[counter]) HeapLinkedListItemRef<T>;
                result[counter].mNext = &result[counter + 1];
            }
            new (&result[count - 1]) HeapLinkedListItemRef<T>;
            result[count - 1].mNext = NULL;
            return result;
        }
        else
        {
            HeapLinkedListItemStatic<T> *result = (HeapLinkedListItemStatic<T> *)mList.Append(sizeof(HeapLinkedListItemStatic<T>) * count);
            for (unsigned int counter = 0; counter < count - 1; counter++)
            {
                new (&result[counter]) HeapLinkedListItemStatic<T>;
                result[counter].mNext = &result[counter + 1];
            }
            new (&result[count - 1]) HeapLinkedListItemStatic<T>;
            result[count - 1].mNext = NULL;
            return result;
        }
    }

    bool mIsRef;
    bool mIsPtrToPtr;
    int mUsedCount;
    int mFreeCount;
    int mGrowBy;
    HeapLinkedListItem<T> *mUsedHead;
    HeapLinkedListItem<T> *mUsedTail;
    HeapLinkedListItem<T> *mFreeHead;
    HeapList mList;

    /**
      \brief QuickSort comparison for Sort: compares the items of two nodes with the function
             Sort was given (msSortCompareFunction).
    */
    // 0x832CE380: HeapLinkedListBase<GameBrowserGameImpl> (and 4 others)
    static int SortCallback(HeapLinkedListItem<T> *first, HeapLinkedListItem<T> *second)
    {
        return msSortCompareFunction(first->GetItem(), second->GetItem());
    }

    static SortCompareFunction msSortCompareFunction;
};

template <typename T>
int (*HeapLinkedListBase<T>::msSortCompareFunction)(T *, T *) = NULL;

/// HeapLinkedListBase with a lookup of an item by key through one of T's getters.
template <typename T>
class HeapLinkedList : public HeapLinkedListBase<T>
{
public:
    /**
      \brief Returns the first item whose getFunc() equals key, NULL when there is none.
      \param key      The value to look for.
      \param getFunc  The getter of T to compare with key.
    */
    // 0x832D1228: HeapLinkedList<GameBrowserImpl::LookupGameTransaction>::GetByKey<int> (and 8 others)
    template <typename K>
    T *GetByKey(K key, K (T::*getFunc)() const) const
    {
        T *result = NULL;
        HeapLinkedListItem<T> *pos = this->mUsedHead;

        while (pos != NULL)
        {
            if ((pos->GetItem()->*getFunc)() == key)
            {
                result = pos->GetItem();
                break;
            }
            pos = pos->mNext;
        }
        return result;
    }
};

class Transaction;

/// Bump allocator over one buffer: the space is reserved up front (ReserveSpace, ReserveStringSpace),
/// Preallocate allocates the buffer and Alloc/CopyString then hand out pieces of it until Clear.
class AllocationArena
{
    char *mBuffer;
    unsigned int mSize;
    unsigned int mFreePos;

public:
    AllocationArena();

    ~AllocationArena();

    void ReserveSpace(unsigned int size);

    void ReserveStringSpace(const wchar_t *str);

    void ReserveStringSpace(const char *str);

    void Preallocate();

    void Clear();

    void *Alloc(unsigned int size, bool align);

    void Free(void *ptr);

    char *CopyString(const char *str);

    wchar_t *CopyWString(const wchar_t *str);
};

/// An error code with the functor (and user data) to call when a transaction fails with it.
class ErrorCase
{
    friend class ErrorQueue;

    int mErrorCode;
    void *mUserData;
    Functor2<Transaction *,void *> mFunctor;

public:
    ErrorCase(int errorCode, Functor2<Transaction *,void *> &functor);

    ErrorCase();

    ~ErrorCase();

    int GetErrorCode() const;

    const Functor2<Transaction *,void *> GetFunctor() const;

    void *GetUserData();
};

/// Stack of at most 10 error cases: AddNewErrorCase pushes one, GetNextErrorCase pops the latest.
class ErrorQueue
{
    static const int MAX_ERROR_CASES = 10;
    int mCurrError;
    ErrorCase mErrorCasesArray[MAX_ERROR_CASES];

public:
    ErrorQueue();

    ~ErrorQueue();

    bool GetNextErrorCase(ErrorCase *error);

    bool AddNewErrorCase(int, Functor2<Transaction *,void *> functor, void *userData);

    bool AddNewErrorCase(ErrorCase *errorCase);
};

} // namespace Fesl

#endif // FESL_INTERNAL_UTIL_H
