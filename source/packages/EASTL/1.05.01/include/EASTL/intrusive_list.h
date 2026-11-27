// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL intrusive_list: a doubly linked list whose elements carry their own links (they derive
/// from intrusive_list_node), so the list never allocates or copies anything.
///
/// The generated file had one function per instantiation (cGameStream, tStreamFocus,
/// tCollectionRequest, xcore::ASyncLoadOp and others; 15 members, 61 functions in the binary);
/// these are the generic templates they came from, with the member sets the PDB lists.
/// intrusive_list_base::reverse() and validate() are defined in intrusive_list.cpp.
///
/// Comparison with std::list:
///
///     Issue                            std::list       intrusive_list
///     --------------------------------------------------------------
///     Automatic node ctor/dtor         Yes             No
///     Can memmove() container          Maybe           No
///     Same item in list twice          Yes(copy/byref) No
///     Can store non-copyable items     No              Yes
///     size()                           O(1) or O(n)    O(n)
///     clear()                          O(n)            O(1)
///     erase(range)                     O(n)            O(1)
///     splice(range)                    O(1) or O(n)    O(1)
///     Convert reference to iterator    No              O(1)
///     Remove without container         No              O(1)
///     Nodes in mixed allocators        No              Yes

#ifndef EASTL_INTRUSIVE_LIST_H
#define EASTL_INTRUSIVE_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/iterator.h"

#include <stddef.h>

namespace eastl {

/// intrusive_list_node
///
/// The links an intrusive_list element derives from. By design this is a POD, as user structs
/// inherit from it and may wish to remain POD themselves.
///
struct intrusive_list_node
{
    intrusive_list_node *mpNext;
    intrusive_list_node *mpPrev;
};

/// intrusive_list_iterator
///
/// Iterator of an intrusive_list<T>: a pointer to the element. Pointer/Reference are T* and T&
/// for the iterator, const T* and const T& for the const_iterator.
///
template <typename T, typename Pointer, typename Reference>
class intrusive_list_iterator
{
public:
    typedef intrusive_list_iterator<T, Pointer, Reference>  this_type;
    typedef intrusive_list_iterator<T, T *, T &>            iterator;
    typedef intrusive_list_iterator<T, const T *, const T &> const_iterator;
    typedef T                                               value_type;
    typedef T                                               node_type;
    typedef ptrdiff_t                                       difference_type;
    typedef Pointer                                         pointer;
    typedef Reference                                       reference;
    typedef std::bidirectional_iterator_tag                 iterator_category;

public:
    pointer mpNode; // Needs to be public for operator==() to work.

public:
    intrusive_list_iterator();
    explicit intrusive_list_iterator(pointer pNode);  // Note that you can also construct an iterator from T via this, since value_type == node_type.
    intrusive_list_iterator(const iterator &x);

    reference operator*() const;
    pointer   operator->() const;

    intrusive_list_iterator &operator++();
    intrusive_list_iterator  operator++(int);

    intrusive_list_iterator &operator--();
    intrusive_list_iterator  operator--(int);
};

/// intrusive_list_base
///
/// The type-independent part of intrusive_list: the anchor node, from and to which the elements
/// are linked in a ring.
///
class intrusive_list_base
{
public:
    typedef size_t    size_type;
    typedef ptrdiff_t difference_type;

protected:
    intrusive_list_node mAnchor; ///< Sentinel node (end). All data nodes are linked in a ring from this node.

public:
    intrusive_list_base();

    bool      empty() const;
    size_type size() const;     ///< Returns the number of elements in the list; O(n).
    void      clear();          ///< Clears the list; O(1). No deallocation occurs.
    void      pop_front();      ///< Removes an element from the front of the list; O(1). The element must exist, but is not deallocated.
    void      pop_back();       ///< Removes an element from the back of the list; O(1). The element must exist, but is not deallocated.
    void      reverse();        ///< Reverses a list so that front and back are swapped; O(n).

    bool      validate() const; ///< Scans a list for linkage inconsistencies; O(n) time, O(1) space. Returns false if errors are detected, such as loops or branching.
};

/// intrusive_list
///
/// A list of elements of a type T derived from intrusive_list_node. An element can be in only
/// one list at a time; the list neither copies nor owns it, and its links are not cleared when it
/// is removed.
///
template <typename T = intrusive_list_node>
class intrusive_list : public intrusive_list_base
{
public:
    typedef intrusive_list<T>                                   this_type;
    typedef intrusive_list_base                                 base_type;
    typedef T                                                   node_type;
    typedef T                                                   value_type;
    typedef base_type::size_type                                size_type;
    typedef base_type::difference_type                          difference_type;
    typedef T &                                                 reference;
    typedef const T &                                           const_reference;
    typedef T *                                                 pointer;
    typedef const T *                                           const_pointer;
    typedef intrusive_list_iterator<T, T *, T &>                iterator;
    typedef intrusive_list_iterator<T, const T *, const T &>    const_iterator;
    typedef eastl::reverse_iterator<iterator>                   reverse_iterator;
    typedef eastl::reverse_iterator<const_iterator>             const_reverse_iterator;

public:
    intrusive_list();                                   ///< Creates an empty list.
    intrusive_list(const this_type &x);                 ///< Creates an empty list; ignores the argument.
    this_type &operator=(const this_type &x);           ///< Leaves the list as it is; ignores the argument.

    iterator               begin();
    const_iterator         begin() const;
    iterator               end();
    const_iterator         end() const;

    reverse_iterator       rbegin();
    const_reverse_iterator rbegin() const;
    reverse_iterator       rend();
    const_reverse_iterator rend() const;

    reference              front();                     ///< The list must not be empty.
    const_reference        front() const;
    reference              back();                      ///< The list must not be empty.
    const_reference        back() const;

    void push_front(value_type &x);                     ///< O(1). The element is not copied and must not be in any other list.
    void push_back(value_type &x);                      ///< O(1). The element is not copied and must not be in any other list.

    bool contains(const value_type &x) const;           ///< Whether the element is in the list; O(n). Equivalent to (locate(x) != end()).

    iterator       locate(value_type &x);               ///< The iterator of an element, or end() if it is not in the list; O(n).
    const_iterator locate(const value_type &x) const;

    iterator insert(iterator pos, value_type &x);       ///< Inserts an element before pos; O(1).
    iterator erase(iterator pos);                       ///< Unlinks the element at pos; O(1). Returns the iterator after it.
    iterator erase(iterator pos, iterator last);        ///< Unlinks the elements of [pos, last); O(1).
    void     swap(intrusive_list &x);                   ///< Swaps the contents of two intrusive lists; O(1).

    static void remove(value_type &value);              ///< Unlinks an element from whatever list it is in; O(1).

    void splice(iterator pos, value_type &x);
            ///< Moves the given element into this list before the element pointed to by pos; O(1).
            ///< Required: x must be in some list or have first/next pointers that point it itself.

    void splice(iterator pos, this_type &x);
            ///< Moves the contents of a list into this list before the element pointed to by pos; O(1).
            ///< Required: &x != this (same as std::list).

    void splice(iterator pos, this_type &x, iterator i);
            ///< Moves the element i of list x into this list before the element pointed to by pos; O(1).

    void splice(iterator pos, this_type &x, iterator first, iterator last);
            ///< Moves the range of elements [first, last) from list x into this list before the
            ///< element pointed to by pos; O(1). Required: pos must not be in [first, last).

public:
    // Sorting. Lists are linked nodes and can be sorted more efficiently by relinking nodes than
    // the global sort algorithms can.

    void merge(this_type &x);   ///< Merges sorted list x into this sorted list (operator<).
    void unique();              ///< Unlinks each element equal (operator==) to the one before it.
    void sort();                ///< Sorts the list (operator<); stable.

public:
    // bool validate() const; // Inherited from parent.
    int validate_iterator(const_iterator i) const;
};

///////////////////////////////////////////////////////////////////////
// intrusive_list_iterator
///////////////////////////////////////////////////////////////////////

template <typename T, typename Pointer, typename Reference>
inline intrusive_list_iterator<T, Pointer, Reference>::intrusive_list_iterator()
{
    #if EASTL_DEBUG
        mpNode = NULL;
    #endif
}

// 0x82885230: intrusive_list_iterator<assman::tCollectionRequest,...> (and the other 6)
template <typename T, typename Pointer, typename Reference>
inline intrusive_list_iterator<T, Pointer, Reference>::intrusive_list_iterator(pointer pNode)
    : mpNode(pNode)
{
}

// 0x82883930: intrusive_list_iterator<cGameStream,...> (and the other 1); the copy constructor of
// an iterator, the conversion to const_iterator of a const_iterator
template <typename T, typename Pointer, typename Reference>
inline intrusive_list_iterator<T, Pointer, Reference>::intrusive_list_iterator(const iterator &x)
    : mpNode(x.mpNode)
{
}

// 0x82883440: intrusive_list_iterator<assman::tCollectionRequest,...> (and the other 6)
template <typename T, typename Pointer, typename Reference>
inline typename intrusive_list_iterator<T, Pointer, Reference>::reference
intrusive_list_iterator<T, Pointer, Reference>::operator*() const
{
    return *mpNode;
}

template <typename T, typename Pointer, typename Reference>
inline typename intrusive_list_iterator<T, Pointer, Reference>::pointer
intrusive_list_iterator<T, Pointer, Reference>::operator->() const
{
    return mpNode;
}

// 0x82883950: intrusive_list_iterator<cGameStream,...> (and the other 2)
template <typename T, typename Pointer, typename Reference>
inline typename intrusive_list_iterator<T, Pointer, Reference>::this_type &
intrusive_list_iterator<T, Pointer, Reference>::operator++()
{
    mpNode = static_cast<node_type *>(mpNode->mpNext);
    return *this;
}

template <typename T, typename Pointer, typename Reference>
inline typename intrusive_list_iterator<T, Pointer, Reference>::this_type
intrusive_list_iterator<T, Pointer, Reference>::operator++(int)
{
    intrusive_list_iterator it(*this);
    mpNode = static_cast<node_type *>(mpNode->mpNext);
    return it;
}

template <typename T, typename Pointer, typename Reference>
inline typename intrusive_list_iterator<T, Pointer, Reference>::this_type &
intrusive_list_iterator<T, Pointer, Reference>::operator--()
{
    mpNode = static_cast<node_type *>(mpNode->mpPrev);
    return *this;
}

template <typename T, typename Pointer, typename Reference>
inline typename intrusive_list_iterator<T, Pointer, Reference>::this_type
intrusive_list_iterator<T, Pointer, Reference>::operator--(int)
{
    intrusive_list_iterator it(*this);
    mpNode = static_cast<node_type *>(mpNode->mpPrev);
    return it;
}

// The C++ defect report #179 requires that we support comparisons between const and non-const
// iterators. Thus we provide additional template parameters here to support this. The defect
// report does not require us to support comparisons between reverse_iterators and
// const_reverse_iterators.

// 0x828830C0: two intrusive_list_iterator<cGameStream,cGameStream *,cGameStream &>
template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB>
inline bool operator==(const intrusive_list_iterator<T, PointerA, ReferenceA> &a,
                       const intrusive_list_iterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode == b.mpNode;
}

template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB>
inline bool operator!=(const intrusive_list_iterator<T, PointerA, ReferenceA> &a,
                       const intrusive_list_iterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode != b.mpNode;
}

// We provide a version of operator!= for the case where the iterators are of the same type. This
// helps prevent ambiguity errors in the presence of rel_ops.

// 0x82882D38: intrusive_list_iterator<assman::tCollectionRequest,...> (and the other 6)
template <typename T, typename Pointer, typename Reference>
inline bool operator!=(const intrusive_list_iterator<T, Pointer, Reference> &a,
                       const intrusive_list_iterator<T, Pointer, Reference> &b)
{
    return a.mpNode != b.mpNode;
}

///////////////////////////////////////////////////////////////////////
// intrusive_list_base
///////////////////////////////////////////////////////////////////////

// 0x82880EA0
inline intrusive_list_base::intrusive_list_base()
{
    mAnchor.mpNext = mAnchor.mpPrev = &mAnchor;
}

// 0x831F80B8
inline bool intrusive_list_base::empty() const
{
    return mAnchor.mpPrev == &mAnchor;
}

inline intrusive_list_base::size_type intrusive_list_base::size() const
{
    const intrusive_list_node *p = &mAnchor;
    size_type n = (size_type)-1;

    do {
        ++n;
        p = p->mpNext;
    } while (p != &mAnchor);

    return n;
}

inline void intrusive_list_base::clear()
{
    mAnchor.mpNext = mAnchor.mpPrev = &mAnchor;
}

// 0x82880EB0
inline void intrusive_list_base::pop_front()
{
    mAnchor.mpNext->mpNext->mpPrev = &mAnchor;
    mAnchor.mpNext = mAnchor.mpNext->mpNext;
}

inline void intrusive_list_base::pop_back()
{
    mAnchor.mpPrev->mpPrev->mpNext = &mAnchor;
    mAnchor.mpPrev = mAnchor.mpPrev->mpPrev;
}

///////////////////////////////////////////////////////////////////////
// intrusive_list
///////////////////////////////////////////////////////////////////////

// The anchor is not a T: end() and the reverse iterators downcast its address all the same (an
// element whose node is not at offset 0, such as tStreamFocus, gets a null-checked adjustment).

// 0x82883408: intrusive_list<assman::tCollectionRequest> (and the other 6)
template <typename T>
inline intrusive_list<T>::intrusive_list()
{
}

template <typename T>
inline intrusive_list<T>::intrusive_list(const this_type & /*x*/)
    : intrusive_list_base()
{
    // We intentionally ignore argument x.
}

template <typename T>
inline typename intrusive_list<T>::this_type &intrusive_list<T>::operator=(const this_type & /*x*/)
{
    return *this; // We intentionally ignore argument x.
}

// 0x8288C778: intrusive_list<assman::tCollectionRequest> (and the other 6)
template <typename T>
inline typename intrusive_list<T>::iterator intrusive_list<T>::begin()
{
    return iterator(static_cast<T *>(mAnchor.mpNext));
}

template <typename T>
inline typename intrusive_list<T>::const_iterator intrusive_list<T>::begin() const
{
    return const_iterator(static_cast<T *>(mAnchor.mpNext));
}

// 0x8288C788: intrusive_list<assman::tCollectionRequest> (and the other 6)
template <typename T>
inline typename intrusive_list<T>::iterator intrusive_list<T>::end()
{
    return iterator(static_cast<T *>(&mAnchor));
}

template <typename T>
inline typename intrusive_list<T>::const_iterator intrusive_list<T>::end() const
{
    return const_iterator(static_cast<const T *>(&mAnchor));
}

template <typename T>
inline typename intrusive_list<T>::reverse_iterator intrusive_list<T>::rbegin()
{
    return reverse_iterator(iterator(static_cast<T *>(&mAnchor)));
}

template <typename T>
inline typename intrusive_list<T>::const_reverse_iterator intrusive_list<T>::rbegin() const
{
    return const_reverse_iterator(const_iterator(static_cast<const T *>(&mAnchor)));
}

template <typename T>
inline typename intrusive_list<T>::reverse_iterator intrusive_list<T>::rend()
{
    return reverse_iterator(iterator(static_cast<T *>(mAnchor.mpNext)));
}

template <typename T>
inline typename intrusive_list<T>::const_reverse_iterator intrusive_list<T>::rend() const
{
    return const_reverse_iterator(const_iterator(static_cast<T *>(mAnchor.mpNext)));
}

template <typename T>
inline typename intrusive_list<T>::reference intrusive_list<T>::front()
{
    return *static_cast<T *>(mAnchor.mpNext);
}

template <typename T>
inline typename intrusive_list<T>::const_reference intrusive_list<T>::front() const
{
    return *static_cast<const T *>(mAnchor.mpNext);
}

template <typename T>
inline typename intrusive_list<T>::reference intrusive_list<T>::back()
{
    return *static_cast<T *>(mAnchor.mpPrev);
}

template <typename T>
inline typename intrusive_list<T>::const_reference intrusive_list<T>::back() const
{
    return *static_cast<const T *>(mAnchor.mpPrev);
}

template <typename T>
inline void intrusive_list<T>::push_front(value_type &x)
{
    x.mpNext = mAnchor.mpNext;
    x.mpPrev = &mAnchor;
    mAnchor.mpNext = &x;
    x.mpNext->mpPrev = &x;
}

// 0x82883418: intrusive_list<assman::tCollectionRequest> (and the other 6)
template <typename T>
inline void intrusive_list<T>::push_back(value_type &x)
{
    x.mpPrev = mAnchor.mpPrev;
    x.mpNext = &mAnchor;
    mAnchor.mpPrev = &x;
    x.mpPrev->mpNext = &x;
}

template <typename T>
inline bool intrusive_list<T>::contains(const value_type &x) const
{
    for (const intrusive_list_node *p = mAnchor.mpNext; p != &mAnchor; p = p->mpNext)
    {
        if (p == &x)
            return true;
    }

    return false;
}

template <typename T>
inline typename intrusive_list<T>::iterator intrusive_list<T>::locate(value_type &x)
{
    for (intrusive_list_node *p = mAnchor.mpNext; p != &mAnchor; p = p->mpNext)
    {
        if (p == &x)
            return iterator(static_cast<T *>(p));
    }

    return iterator(static_cast<T *>(&mAnchor));
}

template <typename T>
inline typename intrusive_list<T>::const_iterator intrusive_list<T>::locate(const value_type &x) const
{
    for (const intrusive_list_node *p = mAnchor.mpNext; p != &mAnchor; p = p->mpNext)
    {
        if (p == &x)
            return const_iterator(static_cast<const T *>(p));
    }

    return const_iterator(static_cast<const T *>(&mAnchor));
}

template <typename T>
inline typename intrusive_list<T>::iterator intrusive_list<T>::insert(iterator pos, value_type &x)
{
    intrusive_list_node &next = *pos.mpNode;
    intrusive_list_node &prev = *next.mpPrev;

    prev.mpNext = next.mpPrev = &x;
    x.mpPrev    = &prev;
    x.mpNext    = &next;

    return iterator(&x);
}

// 0x8288C930: intrusive_list<cGameStream> (and the other 1)
template <typename T>
inline typename intrusive_list<T>::iterator intrusive_list<T>::erase(iterator pos)
{
    intrusive_list_node &prev = *pos.mpNode->mpPrev;
    intrusive_list_node &next = *pos.mpNode->mpNext;
    prev.mpNext = &next;
    next.mpPrev = &prev;

    return iterator(static_cast<T *>(&next));
}

template <typename T>
inline typename intrusive_list<T>::iterator intrusive_list<T>::erase(iterator pos, iterator last)
{
    intrusive_list_node &prev = *pos.mpNode->mpPrev;
    intrusive_list_node &next = *last.mpNode;
    prev.mpNext = &next;
    next.mpPrev = &prev;

    return last;
}

template <typename T>
void intrusive_list<T>::swap(intrusive_list &x)
{
    // Swap anchors.
    const intrusive_list_node temp(mAnchor);
    mAnchor   = x.mAnchor;
    x.mAnchor = temp;

    // Fix up the node pointers into the anchors, since the address of each list's anchor must
    // stay the same.
    if (mAnchor.mpNext == &x.mAnchor)
        mAnchor.mpNext = mAnchor.mpPrev = &mAnchor;
    else
        mAnchor.mpNext->mpPrev = mAnchor.mpPrev->mpNext = &mAnchor;

    if (x.mAnchor.mpNext == &mAnchor)
        x.mAnchor.mpNext = x.mAnchor.mpPrev = &x.mAnchor;
    else
        x.mAnchor.mpNext->mpPrev = x.mAnchor.mpPrev->mpNext = &x.mAnchor;
}

template <typename T>
void intrusive_list<T>::splice(iterator pos, value_type &x)
{
    // Note that splice(pos, x, pos) and splice(pos + 1, x, pos) are valid and need to be handled
    // correctly.

    if (pos.mpNode != &x)
    {
        // Unlink item from old list.
        intrusive_list_node &oldNext = *x.mpNext;
        intrusive_list_node &oldPrev = *x.mpPrev;
        oldNext.mpPrev = &oldPrev;
        oldPrev.mpNext = &oldNext;

        // Relink item into new list.
        intrusive_list_node &newNext = *pos.mpNode;
        intrusive_list_node &newPrev = *newNext.mpPrev;

        newPrev.mpNext = &x;
        newNext.mpPrev = &x;
        x.mpPrev = &newPrev;
        x.mpNext = &newNext;
    }
}

template <typename T>
void intrusive_list<T>::splice(iterator pos, intrusive_list &x)
{
    // Note: &x == this is prohibited, so self-insertion is not a problem.
    if (x.mAnchor.mpNext != &x.mAnchor) // If the list 'x' isn't empty...
    {
        intrusive_list_node &next       = *pos.mpNode;
        intrusive_list_node &prev       = *next.mpPrev;
        intrusive_list_node &insertPrev = *x.mAnchor.mpNext;
        intrusive_list_node &insertNext = *x.mAnchor.mpPrev;

        prev.mpNext       = &insertPrev;
        insertPrev.mpPrev = &prev;
        insertNext.mpNext = &next;
        next.mpPrev       = &insertNext;
        x.mAnchor.mpPrev  = x.mAnchor.mpNext = &x.mAnchor;
    }
}

template <typename T>
void intrusive_list<T>::splice(iterator pos, intrusive_list & /*x*/, iterator i)
{
    // Note: &x == this is prohibited, so self-insertion is not a problem.

    // Note that splice(pos, x, pos) and splice(pos + 1, x, pos) are valid and need to be handled
    // correctly.

    // We don't need to check if the source list is empty, because this function expects a valid
    // iterator from the source list, and thus the list cannot be empty in such a situation.

    if (pos != i)
    {
        // Unlink item from old list.
        intrusive_list_node &oldNext = *i.mpNode->mpNext;
        intrusive_list_node &oldPrev = *i.mpNode->mpPrev;
        oldNext.mpPrev = &oldPrev;
        oldPrev.mpNext = &oldNext;

        // Relink item into new list.
        intrusive_list_node &newNext = *pos.mpNode;
        intrusive_list_node &newPrev = *newNext.mpPrev;

        newPrev.mpNext   = i.mpNode;
        newNext.mpPrev   = i.mpNode;
        i.mpNode->mpPrev = &newPrev;
        i.mpNode->mpNext = &newNext;
    }
}

template <typename T>
void intrusive_list<T>::splice(iterator pos, intrusive_list & /*x*/, iterator first, iterator last)
{
    // Note: &x == this is prohibited, so self-insertion is not a problem.
    if (first != last)
    {
        intrusive_list_node &insertPrev = *first.mpNode;
        intrusive_list_node &insertNext = *last.mpNode->mpPrev;

        // Remove from old list.
        insertNext.mpNext->mpPrev = insertPrev.mpPrev;
        insertPrev.mpPrev->mpNext = insertNext.mpNext;

        // Insert into this list.
        intrusive_list_node &next = *pos.mpNode;
        intrusive_list_node &prev = *next.mpPrev;

        prev.mpNext       = &insertPrev;
        insertPrev.mpPrev = &prev;
        insertNext.mpNext = &next;
        next.mpPrev       = &insertNext;
    }
}

// 0x828839A0: intrusive_list<tStreamFocus>
template <typename T>
inline void intrusive_list<T>::remove(value_type &value)
{
    intrusive_list_node &prev = *value.mpPrev;
    intrusive_list_node &next = *value.mpNext;
    prev.mpNext = &next;
    next.mpPrev = &prev;
}

template <typename T>
void intrusive_list<T>::merge(this_type &x)
{
    if (this != &x)
    {
        iterator       first(begin());
        iterator       firstX(x.begin());
        const iterator last(end());
        const iterator lastX(x.end());

        while ((first != last) && (firstX != lastX))
        {
            if (*firstX < *first)
            {
                iterator next(firstX);

                splice(first, x, firstX, ++next);
                firstX = next;
            }
            else
                ++first;
        }

        if (firstX != lastX)
            splice(last, x, firstX, lastX);
    }
}

template <typename T>
void intrusive_list<T>::unique()
{
    iterator       first(begin());
    const iterator last(end());

    if (first != last)
    {
        iterator next(first);

        while (++next != last)
        {
            if (*first == *next)
                erase(next);
            else
                first = next;
            next = first;
        }
    }
}

template <typename T>
void intrusive_list<T>::sort()
{
    // We implement the algorithm employed by Chris Caulfield whereby we use recursive function
    // calls to sort the list. The sorting of a very large list may fail due to stack overflow if
    // the stack is exhausted.

    // If the size is >= 2 (without calling the more expensive size() function)...
    if ((mAnchor.mpNext != &mAnchor) && (mAnchor.mpNext != mAnchor.mpPrev))
    {
        // Split the list into 2 roughly equal halves.
        this_type leftList;     // This should cause no memory allocation.
        this_type rightList;

        // We find an iterator which is in the middle of the list. The fastest way to do this is to
        // iterate from the base node both forwards and backwards with two iterators and stop when
        // they meet each other (size() is O(n)).
        iterator mid(begin()), tail(end());

        while ((mid != tail) && (++mid != tail))
            --tail;

        // Move the left half of this into leftList and the right half into rightList.
        leftList.splice(leftList.begin(), *this, begin(), mid);
        rightList.splice(rightList.begin(), *this);

        // Sort the sub-lists.
        leftList.sort();
        rightList.sort();

        // Merge the two halves into this list.
        splice(begin(), leftList);
        merge(rightList);
    }
}

template <typename T>
inline int intrusive_list<T>::validate_iterator(const_iterator i) const
{
    // To do: Come up with a more efficient mechanism of doing this.

    for (const_iterator temp = begin(), tempEnd = end(); temp != tempEnd; ++temp)
    {
        if (temp == i)
            return (isf_valid | isf_current | isf_can_dereference);
    }

    if (i == end())
        return (isf_valid | isf_current);

    return isf_none;
}

///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename T>
bool operator==(const intrusive_list<T> &a, const intrusive_list<T> &b)
{
    // If we store an mSize member for intrusive_list, we want to take advantage of it here.
    typename intrusive_list<T>::const_iterator ia   = a.begin();
    typename intrusive_list<T>::const_iterator ib   = b.begin();
    typename intrusive_list<T>::const_iterator enda = a.end();
    typename intrusive_list<T>::const_iterator endb = b.end();

    while ((ia != enda) && (ib != endb) && (*ia == *ib))
    {
        ++ia;
        ++ib;
    }
    return (ia == enda) && (ib == endb);
}

template <typename T>
bool operator!=(const intrusive_list<T> &a, const intrusive_list<T> &b)
{
    return !(a == b);
}

template <typename T>
void swap(intrusive_list<T> &a, intrusive_list<T> &b)
{
    a.swap(b);
}

} // namespace eastl

#endif // EASTL_INTRUSIVE_LIST_H
