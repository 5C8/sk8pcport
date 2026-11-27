// (c) Electronic Arts. All Rights Reserved.

/// \file
/// simple_list, the small doubly linked list EAThread uses internally (the thread pool's job and
/// thread lists), so that EAThread does not depend on an external container library.

#ifndef EATHREAD_EATHREAD_LIST_H
#define EATHREAD_EATHREAD_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include <new>

namespace EA {
namespace Thread {
namespace details {

/**
  \brief The default allocator of simple_list: allocates its nodes with global new and delete.
*/
template <typename T>
struct ListDefaultAllocatorImpl
{
    /// The same allocator for another type (simple_list allocates list nodes, not values).
    template <typename OtherType>
    struct rebind
    {
        typedef ListDefaultAllocatorImpl<OtherType> other;
    };

    /// Allocates a value-initialized T. \return  The new object, or NULL if new failed.
    // 0x831FE9B0: ListDefaultAllocatorImpl<simple_list<ThreadPool::ThreadInfo *>::list_node>
    // 0x83200138: ListDefaultAllocatorImpl<simple_list<ThreadPool::Job>::list_node>
    T *construct()
    {
        return new T();
    }

    /// Destroys and frees an object made by construct().
    // 0x831FEA00: ListDefaultAllocatorImpl<simple_list<ThreadPool::ThreadInfo *>::list_node>
    // 0x831FEA08: ListDefaultAllocatorImpl<simple_list<ThreadPool::Job>::list_node>
    void destroy(T *obj)
    {
        delete obj;
    }
};

} // namespace details

/**
  \brief A minimal STL-like bidirectional list.

  Two sentinel nodes, mpNodeHead and mpNodeTail, bracket the elements: an empty list is the head
  node linked to the tail node. Besides the usual members it has find(), which returns end() when
  the value is not in the list. The list cannot be copied.
*/
template <typename T, typename Allocator = details::ListDefaultAllocatorImpl<T> >
class simple_list
{
    simple_list(const simple_list &);
    simple_list &operator=(const simple_list &);

protected:
    /// A list node: the value and the links to its neighbours.
    struct list_node
    {
        T mValue;
        list_node *mpPrev;
        list_node *mpNext;
    };

    typedef list_node node_t;
    typedef typename Allocator::template rebind<list_node>::other allocator_t;

    allocator_t mAllocator;
    node_t *mpNodeHead;
    node_t *mpNodeTail;
    size_t mnSize;

public:
    typedef T value_type;
    typedef const T const_value_type;
    typedef const T &const_value_ref_type;

    struct const_iterator;
    struct iterator;
    friend struct const_iterator;
    friend struct iterator;

    /// An iterator over the list's values, read only.
    struct const_iterator
    {
        friend class simple_list<T, Allocator>;

        const_iterator()
            : mpNode(NULL)
        {
        }

        // 0x831FEA10: simple_list<ThreadPool::ThreadInfo *>
        // 0x831FEA48: simple_list<ThreadPool::Job>
        const_iterator(const const_iterator &rhs)
            : mpNode(rhs.mpNode)
        {
        }

        const_iterator &operator=(const const_iterator &rhs)
        {
            mpNode = rhs.mpNode;
            return *this;
        }

        // 0x831FEA20: simple_list<ThreadPool::ThreadInfo *>
        // 0x831FEA58: simple_list<ThreadPool::Job>
        const T &operator*() const
        {
            return mpNode->mValue;
        }

        const T *operator->() const
        {
            return &**this;
        }

        bool operator==(const const_iterator &rhs) const
        {
            return rhs.mpNode == mpNode;
        }

        // 0x831FE970: simple_list<ThreadPool::ThreadInfo *>
        // 0x831FE990: simple_list<ThreadPool::Job>
        bool operator!=(const const_iterator &rhs) const
        {
            return rhs.mpNode != mpNode;
        }

        // 0x831FEA28: simple_list<ThreadPool::ThreadInfo *>
        // 0x831FEA60: simple_list<ThreadPool::Job>
        const_iterator &operator++()
        {
            mpNode = mpNode->mpNext;
            return *this;
        }

    protected:
        const node_t *mpNode;

    protected:
        // 0x831FEA38: simple_list<ThreadPool::ThreadInfo *>
        // 0x831FEA70: simple_list<ThreadPool::Job>
        const_iterator(node_t *pNode)
            : mpNode(pNode)
        {
        }

        const_iterator &operator=(const node_t *pNode)
        {
            mpNode = pNode;
            return *this;
        }
    };

    /// An iterator over the list's values that can change them.
    struct iterator : public const_iterator
    {
        friend class simple_list<T, Allocator>;

        iterator()
            : const_iterator()
        {
        }

        // 0x83200060: simple_list<ThreadPool::ThreadInfo *>
        // 0x83200088: simple_list<ThreadPool::Job>
        iterator(const const_iterator &rhs)
            : const_iterator(rhs)
        {
        }

        iterator &operator=(const const_iterator &rhs)
        {
            *static_cast<const_iterator *>(this) = rhs;
            return *this;
        }

        // 0x83200070: simple_list<ThreadPool::ThreadInfo *>
        // 0x83200098: simple_list<ThreadPool::Job>
        T &operator*() const
        {
            return const_cast<T &>(**static_cast<const const_iterator *>(this));
        }

        // Returns T & (not T *) in this version of EAThread; no code calls it.
        T &operator->() const
        {
            return const_cast<T &>(**static_cast<const const_iterator *>(this));
        }

        // 0x83200078: simple_list<ThreadPool::ThreadInfo *>
        // 0x832000A0: simple_list<ThreadPool::Job>
        iterator &operator++()
        {
            ++(*static_cast<const_iterator *>(this));
            return *this;
        }

    protected:
        // 0x831FEA40: simple_list<ThreadPool::ThreadInfo *>
        iterator(node_t *pNode)
            : const_iterator(pNode)
        {
        }

        iterator &operator=(node_t *pNode)
        {
            this->mpNode = pNode;
            return *this;
        }
    };

    /// Creates an empty list: the head and tail sentinels linked to each other.
    // 0x831FFDE8: simple_list<ThreadPool::ThreadInfo *>
    // 0x83202018: simple_list<ThreadPool::Job>
    simple_list()
        : mnSize(0)
    {
        mpNodeHead = mAllocator.construct();
        mpNodeTail = mAllocator.construct();
        mpNodeHead->mpNext = mpNodeTail;
        mpNodeHead->mpPrev = mpNodeTail;
        mpNodeTail->mpNext = mpNodeHead;
        mpNodeTail->mpPrev = mpNodeHead;
    }

    /// Frees every element and both sentinels.
    // 0x83201F08: simple_list<ThreadPool::ThreadInfo *>
    // 0x832020D8: simple_list<ThreadPool::Job>
    ~simple_list()
    {
        clear();
        mAllocator.destroy(mpNodeHead);
        mAllocator.destroy(mpNodeTail);
    }

    /// Whether the list has no elements.
    // 0x831FE920: simple_list<ThreadPool::ThreadInfo *>
    // 0x831FE940: simple_list<ThreadPool::Job>
    bool empty() const
    {
        return mpNodeHead->mpNext == mpNodeTail;
    }

    /// Appends a copy of value.
    // 0x831FFEA8: simple_list<ThreadPool::ThreadInfo *>
    // 0x83202118: simple_list<ThreadPool::Job>
    void push_back(const T &value)
    {
        node_t *const pNode = mAllocator.construct();
        pNode->mValue = value;
        pNode->mpPrev = mpNodeTail->mpPrev;
        pNode->mpNext = mpNodeTail;
        pNode->mpPrev->mpNext = pNode;
        mpNodeTail->mpPrev = pNode;
        ++mnSize;
    }

    /// Prepends a copy of value. (Not used in this binary; the old successor's mpPrev is left
    /// unchanged, as in EAThread.)
    void push_front(const T &value)
    {
        node_t *const pNode = mAllocator.construct();
        pNode->mValue = value;
        pNode->mpPrev = mpNodeHead;
        pNode->mpNext = mpNodeHead->mpNext;
        mpNodeHead->mpNext = pNode;
        ++mnSize;
    }

    /// Removes the first element, if any.
    // 0x831FFF60: simple_list<ThreadPool::Job>
    void pop_front()
    {
        if (!empty())
        {
            node_t *const pNode = mpNodeHead->mpNext;
            mpNodeHead->mpNext = pNode->mpNext;
            pNode->mpNext->mpPrev = mpNodeHead;
            mAllocator.destroy(pNode);
            --mnSize;
        }
    }

    /// The number of elements.
    size_t size() const
    {
        return mnSize;
    }

    /**
      \brief Removes the element iter refers to.
      \param iter  An iterator to an element of this list.
      \return      An iterator to the element after it, or end() if the list was empty.
    */
    // 0x83201F48: simple_list<ThreadPool::ThreadInfo *>
    iterator erase(iterator &iter)
    {
        if (!empty())
        {
            node_t *const pNext = iter.mpNode->mpNext;
            iter.mpNode->mpNext->mpPrev = iter.mpNode->mpPrev;
            iter.mpNode->mpPrev->mpNext = iter.mpNode->mpNext;
            --mnSize;
            mAllocator.destroy(const_cast<node_t *>(iter.mpNode));
            return pNext;
        }

        return end();
    }

    /// Removes every element.
    // 0x831FFFC8: simple_list<ThreadPool::Job>
    // 0x832000C0: simple_list<ThreadPool::ThreadInfo *>
    void clear()
    {
        if (!empty())
        {
            node_t *pNode = mpNodeHead->mpNext;

            while (pNode != mpNodeTail)
            {
                node_t *const pNext = pNode->mpNext;
                pNode->mpNext->mpPrev = pNode->mpPrev;
                pNode->mpPrev->mpNext = pNext;
                mAllocator.destroy(pNode);
                pNode = pNext;
            }

            mnSize = 0;
        }
    }

    /// The first element; the list must not be empty.
    // 0x831FE960: simple_list<ThreadPool::Job>
    T &front() const
    {
        return mpNodeHead->mpNext->mValue;
    }

    /// An iterator to the first element (end() if the list is empty).
    // 0x831FFF40: simple_list<ThreadPool::ThreadInfo *>
    // 0x83200040: simple_list<ThreadPool::Job>
    const const_iterator begin() const
    {
        return mpNodeHead->mpNext;
    }

    /// The iterator past the last element: the tail sentinel.
    // 0x831FFF50: simple_list<ThreadPool::ThreadInfo *>
    // 0x83200050: simple_list<ThreadPool::Job>
    const const_iterator end() const
    {
        return mpNodeTail;
    }

    /**
      \brief Finds the first element equal to element.
      \param element  The value to look for (compared with operator==).
      \return         An iterator to the element, or end() if there is none.
    */
    // 0x83201FD0: simple_list<ThreadPool::ThreadInfo *>
    iterator find(const T &element)
    {
        iterator iter = begin();
        while ((iter != end()) && !(element == *iter))
            ++iter;
        return iter;
    }
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_LIST_H
