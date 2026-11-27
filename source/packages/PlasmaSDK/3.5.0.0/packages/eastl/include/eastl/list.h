// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's copy of the EASTL list (namespace plasma_eastl): a doubly linked list of nodes
/// allocated through the list's allocator, with std::list's interface plus a few extensions
/// (reset(), validate()).
///
/// This build is EASTL's debug configuration (nodes link through ListNodeBaseProxy, a default
/// ListIterator is NULL) without the size cache: ListBase holds only the anchor node and the
/// allocator, and size() counts the nodes.
///
/// The generated file had one explicit specialization per instantiation (32 list classes, 45
/// members with code in the binary); these are the generic templates they came from, with the
/// code of the game's EASTL 1.05 list.h (EASTL/list.h) minus the size cache, as the binary's
/// instances have it, and the member sets the PDB lists.

#ifndef PLASMA_EASTL_LIST_H
#define PLASMA_EASTL_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/allocator.h"
#include "eastl/type_traits.h"
#include "eastl/iterator.h"
#include "eastl/algorithm.h"

#include <new>
#include <stddef.h>

// The macros carry the PLASMA_ prefix of the include guards: the game's EASTL defines the
// unprefixed ones, and both EASTLs can be included in the same translation unit.

/// PLASMA_EASTL_LIST_DEFAULT_NAME: the name of a list's allocator when it is given none (the
/// string the binary's callers pass).
#ifndef PLASMA_EASTL_LIST_DEFAULT_NAME
    #define PLASMA_EASTL_LIST_DEFAULT_NAME "EASTL list"
#endif

#ifndef PLASMA_EASTL_LIST_DEFAULT_ALLOCATOR
    #define PLASMA_EASTL_LIST_DEFAULT_ALLOCATOR allocator_type(PLASMA_EASTL_LIST_DEFAULT_NAME)
#endif

namespace plasma_eastl {

/// ListNodeBase
///
/// The links of a list node, without the value: the list's own node (the end of the ring) is one
/// of these, and the list code works on every node through this type.
///
struct ListNodeBase
{
    ListNodeBase *mpNext;
    ListNodeBase *mpPrev;

    void        insert(ListNodeBase *pNext);                        ///< Inserts this node before pNext.
    void        remove();                                           ///< Unlinks this node from its list.
    void        splice(ListNodeBase *pFirst, ListNodeBase *pLast);  ///< Moves [pFirst, pLast) of another list before this node.
    void        reverse();                                          ///< Reverses the ring this node (the anchor) belongs to.
    static void swap(ListNodeBase &a, ListNodeBase &b);             ///< Swaps the rings of two anchors.
};

/// ListNodeBaseProxy
///
/// ListNodeBase with links typed as the list's node type LN, so that a debugger shows a list's
/// contents. Its layout is that of ListNodeBase; the list code casts between the two. It is
/// separate from ListNode because the list's own node must not contain a T.
///
template <typename LN>
struct ListNodeBaseProxy
{
    LN *mpNext;
    LN *mpPrev;
};

/// ListNode
///
/// A list element: the links and the value.
///
template <typename T>
struct ListNode : public ListNodeBaseProxy< ListNode<T> >
{
    T mValue;
};

/// ListIterator
///
/// Iterator of a list<T>: a pointer to the node. Pointer/Reference are T* and T& for the
/// iterator, const T* and const T& for the const_iterator.
///
template <typename T, typename Pointer, typename Reference>
struct ListIterator
{
    typedef ListIterator<T, Pointer, Reference>     this_type;
    typedef ListIterator<T, T *, T &>               iterator;
    typedef ListIterator<T, const T *, const T &>   const_iterator;
    typedef size_t                                  size_type;
    typedef ptrdiff_t                               difference_type;
    typedef T                                       value_type;
    typedef ListNode<T>                             node_type;
    typedef Pointer                                 pointer;
    typedef Reference                               reference;
    typedef std::bidirectional_iterator_tag         iterator_category;

    node_type *mpNode;

    ListIterator();
    ListIterator(const ListNodeBase *pNode);
    ListIterator(const iterator &x);

    reference operator*() const;
    pointer   operator->() const;

    this_type &operator++();
    this_type  operator++(int);

    this_type &operator--();
    this_type  operator--(int);
};

/// ListBase
///
/// The part of list that holds its data: the anchor node (mNode) and the allocator. Allocation
/// and freeing of nodes go through here.
///
template <typename T, typename Allocator>
class ListBase
{
public:
    typedef T                                   value_type;
    typedef Allocator                           allocator_type;
    typedef ListNode<T>                         node_type;
    typedef size_t                              size_type;
    typedef ptrdiff_t                           difference_type;
    typedef ListNodeBaseProxy< ListNode<T> >    base_node_type;

    static const size_type kAlignment       = EASTL_ALIGN_OF(T);
    static const size_type kAlignmentOffset = 0;    // offsetof(node_type, mValue);

protected:
    base_node_type mNode;
    allocator_type mAllocator;  // To do: Use base class optimization to make this go away.

public:
    allocator_type &get_allocator();
    void            set_allocator(const allocator_type &allocator);

protected:
    ListBase(const allocator_type &allocator);
   ~ListBase();

    node_type *DoAllocateNode();
    void       DoFreeNode(node_type *pNode);

    void       DoInit();
    void       DoClear();
};

/// list
///
/// Implements a doubly linked list, much like the C++ std::list class. The list's anchor node
/// (mNode) is both the node before the first element and the one after the last.
///
/// Pool allocation: a pool for a list must hold items of type list::node_type.
///
template <typename T, typename Allocator = allocator>
class list : public ListBase<T, Allocator>
{
public:
    typedef ListBase<T, Allocator>                         base_type;
    typedef list<T, Allocator>                             this_type;
    typedef T                                              value_type;
    typedef T *                                            pointer;
    typedef const T *                                      const_pointer;
    typedef T &                                            reference;
    typedef const T &                                      const_reference;
    typedef ListIterator<T, T *, T &>                      iterator;
    typedef ListIterator<T, const T *, const T &>          const_iterator;
    typedef plasma_eastl::reverse_iterator<iterator>       reverse_iterator;
    typedef plasma_eastl::reverse_iterator<const_iterator> const_reverse_iterator;
    typedef typename base_type::size_type                  size_type;
    typedef typename base_type::difference_type            difference_type;
    typedef typename base_type::allocator_type             allocator_type;
    typedef typename base_type::node_type                  node_type;
    typedef typename base_type::base_node_type             base_node_type;

protected:
    using base_type::mNode;
    using base_type::mAllocator;
    using base_type::DoAllocateNode;
    using base_type::DoFreeNode;
    using base_type::DoClear;
    using base_type::DoInit;

public:
    list(const allocator_type &allocator = PLASMA_EASTL_LIST_DEFAULT_ALLOCATOR);
    list(size_type n, const allocator_type &allocator = PLASMA_EASTL_LIST_DEFAULT_ALLOCATOR);
    list(size_type n, const value_type &value, const allocator_type &allocator = PLASMA_EASTL_LIST_DEFAULT_ALLOCATOR);
    list(const this_type &x);

    template <typename InputIterator>
    list(InputIterator first, InputIterator last); // allocator arg removed because VC7.1 fails on the default arg. To do: Make a second version of this function without a default arg.

    iterator               begin();
    const_iterator         begin() const;
    iterator               end();
    const_iterator         end() const;

    reverse_iterator       rbegin();
    const_reverse_iterator rbegin() const;
    reverse_iterator       rend();
    const_reverse_iterator rend() const;

    reference              front();
    const_reference        front() const;
    reference              back();
    const_reference        back() const;

    bool      empty() const;
    size_type size() const;

    this_type &operator=(const this_type &x);

    void assign(size_type n, const value_type &value);

    template <typename InputIterator>                   // It turns out that the C++ std::list specifies a two argument
    void assign(InputIterator first, InputIterator last); // version of assign that takes (int size, int value). These are not
                                                        // iterators, so we need to do a template compiler trick to do the right thing.
    void clear();
    void reset();   ///< Empties the list without freeing the nodes (for lists built in scratch memory).

    void resize(size_type n, const value_type &value);
    void resize(size_type n);

    void push_front(const value_type &value);
    void push_front();                                  ///< Adds a default-constructed element.
    void pop_front();

    void push_back(const value_type &value);
    void push_back();                                   ///< Adds a default-constructed element.
    void pop_back();

    iterator insert(iterator position, const value_type &value);
    void     insert(iterator position, size_type n, const value_type &value);

    template <typename InputIterator>
    void insert(iterator position, InputIterator first, InputIterator last);

    iterator erase(iterator position);
    iterator erase(iterator first, iterator last);

    void remove(const value_type &value);

    void reverse();

    void splice(iterator position, this_type &x);
    void splice(iterator position, this_type &x, iterator i);
    void splice(iterator position, this_type &x, iterator first, iterator last);

    void swap(this_type &x);

    void merge(this_type &x);
    void unique();
    void sort();

    bool validate() const;
    int  validate_iterator(const_iterator i) const;

protected:
    node_type *DoCreateNode();
    node_type *DoCreateNode(const value_type &value);

    template <typename Integer>
    void DoAssign(Integer n, Integer value, true_type);

    template <typename InputIterator>
    void DoAssign(InputIterator first, InputIterator last, false_type);

    void DoAssignValues(size_type n, const value_type &value);

    template <typename Integer>
    void DoInsert(ListNodeBase *pNode, Integer n, Integer value, true_type);

    template <typename InputIterator>
    void DoInsert(ListNodeBase *pNode, InputIterator first, InputIterator last, false_type);

    void DoInsertValues(ListNodeBase *pNode, size_type n, const value_type &value);

    void DoInsertValue(ListNodeBase *pNode, const value_type &value);

    void DoErase(ListNodeBase *pNode);
};

///////////////////////////////////////////////////////////////////////
// ListNodeBase
///////////////////////////////////////////////////////////////////////

inline void ListNodeBase::swap(ListNodeBase &a, ListNodeBase &b)
{
    const ListNodeBase temp(a);
    a = b;
    b = temp;

    if (a.mpNext == &b)
        a.mpNext = a.mpPrev = &a;
    else
        a.mpNext->mpPrev = a.mpPrev->mpNext = &a;

    if (b.mpNext == &a)
        b.mpNext = b.mpPrev = &b;
    else
        b.mpNext->mpPrev = b.mpPrev->mpNext = &b;
}

inline void ListNodeBase::splice(ListNodeBase *first, ListNodeBase *last)
{
    // We assume that [first, last] are not within our list.
    last->mpPrev->mpNext  = this;
    first->mpPrev->mpNext = last;
    this->mpPrev->mpNext  = first;

    ListNodeBase *const pTemp = this->mpPrev;
    this->mpPrev  = last->mpPrev;
    last->mpPrev  = first->mpPrev;
    first->mpPrev = pTemp;
}

inline void ListNodeBase::reverse()
{
    ListNodeBase *pNode = this;
    do
    {
        ListNodeBase *const pTemp = pNode->mpNext;
        pNode->mpNext = pNode->mpPrev;
        pNode->mpPrev = pTemp;
        pNode         = pNode->mpPrev;
    }
    while (pNode != this);
}

// 0x83284588
inline void ListNodeBase::insert(ListNodeBase *pNext)
{
    mpNext = pNext;
    mpPrev = pNext->mpPrev;
    pNext->mpPrev->mpNext = this;
    pNext->mpPrev = this;
}

// 0x83284620
inline void ListNodeBase::remove()
{
    mpPrev->mpNext = mpNext;
    mpNext->mpPrev = mpPrev;
}

///////////////////////////////////////////////////////////////////////
// ListIterator
///////////////////////////////////////////////////////////////////////

// 0x832F4D68: ListIterator<Fesl::AwardHistoryEvent,Fesl::AwardHistoryEvent const *,Fesl::AwardHistoryEvent const &> (and 6 more)
template <typename T, typename Pointer, typename Reference>
inline ListIterator<T, Pointer, Reference>::ListIterator()
    : mpNode(NULL)  // EASTL_DEBUG: a default iterator is NULL rather than uninitialized.
{
}

// 0x83284818: ListIterator<Fesl::CheckProfanityTranslatorData *,...> (and 19 more)
template <typename T, typename Pointer, typename Reference>
inline ListIterator<T, Pointer, Reference>::ListIterator(const ListNodeBase *pNode)
    : mpNode(static_cast<node_type *>((ListNode<T> *)const_cast<ListNodeBase *>(pNode))) // All this casting is in the name of making runtime debugging much easier on the user.
{
}

// The copy constructor of an iterator, the conversion to const_iterator of a const_iterator.
// 0x8327F588: ListIterator<Fesl::CheckProfanityTranslatorData *,...> (and 12 more, all iterators)
template <typename T, typename Pointer, typename Reference>
inline ListIterator<T, Pointer, Reference>::ListIterator(const iterator &x)
    : mpNode(const_cast<node_type *>(x.mpNode))
{
}

// 0x8327F5C8: ListIterator<Fesl::CheckProfanityTranslatorData *,...> (and 19 more)
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::reference
ListIterator<T, Pointer, Reference>::operator*() const
{
    return mpNode->mValue;
}

// 0x832F50A8: ListIterator<Fesl::AchievementAwardImpl,Fesl::AchievementAwardImpl *,Fesl::AchievementAwardImpl &> (and 6 more)
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::pointer
ListIterator<T, Pointer, Reference>::operator->() const
{
    return &mpNode->mValue;
}

// 0x8327F600: ListIterator<Fesl::CheckProfanityTranslatorData *,...> (and 19 more)
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::this_type &
ListIterator<T, Pointer, Reference>::operator++()
{
    mpNode = static_cast<node_type *>(mpNode->mpNext);
    return *this;
}

// 0x832F4DD8: ListIterator<Fesl::AwardHistoryEvent,Fesl::AwardHistoryEvent const *,Fesl::AwardHistoryEvent const &> (and 5 more)
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::this_type
ListIterator<T, Pointer, Reference>::operator++(int)
{
    this_type temp(*this);
    mpNode = static_cast<node_type *>(mpNode->mpNext);
    return temp;
}

// 0x832FA3A0: ListIterator<Fesl::AwardHistoryEvent,Fesl::AwardHistoryEvent *,Fesl::AwardHistoryEvent &> (and 4 more)
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::this_type &
ListIterator<T, Pointer, Reference>::operator--()
{
    mpNode = static_cast<node_type *>(mpNode->mpPrev);
    return *this;
}

template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::this_type
ListIterator<T, Pointer, Reference>::operator--(int)
{
    this_type temp(*this);
    mpNode = static_cast<node_type *>(mpNode->mpPrev);
    return temp;
}

// The C++ defect report #179 requires that we support comparisons between const and non-const
// iterators. Thus we provide additional template parameters here to support this. The defect
// report does not require us to support comparisons between reverse_iterators and
// const_reverse_iterators.

// 0x832FFDA0: two ListIterator<Fesl::AwardHistoryEvent,Fesl::AwardHistoryEvent const *,Fesl::AwardHistoryEvent const &> (and 6 more)
template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB>
inline bool operator==(const ListIterator<T, PointerA, ReferenceA> &a,
                       const ListIterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode == b.mpNode;
}

template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB>
inline bool operator!=(const ListIterator<T, PointerA, ReferenceA> &a,
                       const ListIterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode != b.mpNode;
}

// We provide a version of operator!= for the case where the iterators are of the same type. This
// helps prevent ambiguity errors in the presence of rel_ops.

// 0x8327F900: two ListIterator<Fesl::CheckProfanityTranslatorData *,...> (and 19 more)
template <typename T, typename Pointer, typename Reference>
inline bool operator!=(const ListIterator<T, Pointer, Reference> &a,
                       const ListIterator<T, Pointer, Reference> &b)
{
    return a.mpNode != b.mpNode;
}

///////////////////////////////////////////////////////////////////////
// ListBase
///////////////////////////////////////////////////////////////////////

// The anchor's links are value-initialized (zeroed) before DoInit points them at the anchor:
// the binary stores both.

// 0x832846F0: ListBase<Fesl::CheckProfanityTranslatorData *,allocator> (and 14 more)
template <typename T, typename Allocator>
inline ListBase<T, Allocator>::ListBase(const allocator_type &allocator)
    : mNode(),
      mAllocator(allocator)
{
    DoInit();
}

// 0x8327F560: ListBase<Fesl::CheckProfanityTranslatorData *,allocator> (and 14 more)
template <typename T, typename Allocator>
inline ListBase<T, Allocator>::~ListBase()
{
    DoClear();
}

template <typename T, typename Allocator>
inline typename ListBase<T, Allocator>::allocator_type &ListBase<T, Allocator>::get_allocator()
{
    return mAllocator;
}

template <typename T, typename Allocator>
inline void ListBase<T, Allocator>::set_allocator(const allocator_type &allocator)
{
    mAllocator = allocator;
}

// 0x8328A868: ListBase<Fesl::CheckProfanityTranslatorData *,allocator> (and 14 more)
template <typename T, typename Allocator>
inline typename ListBase<T, Allocator>::node_type *ListBase<T, Allocator>::DoAllocateNode()
{
    return (node_type *)allocate_memory(mAllocator, sizeof(node_type), kAlignment, kAlignmentOffset);
}

// 0x83288008: ListBase<Fesl::CheckProfanityTranslatorData *,allocator> (and 10 more)
template <typename T, typename Allocator>
inline void ListBase<T, Allocator>::DoFreeNode(node_type *pNode)
{
    mAllocator.deallocate(pNode, sizeof(node_type));
}

// 0x83284768: ListBase<Fesl::CheckProfanityTranslatorData *,allocator> (and 14 more)
template <typename T, typename Allocator>
inline void ListBase<T, Allocator>::DoInit()
{
    mNode.mpNext = (ListNode<T> *)&mNode;
    mNode.mpPrev = (ListNode<T> *)&mNode;
}

// Destroys and frees every element (through the allocator directly, not DoFreeNode); the anchor
// is left for the caller to reset.

// 0x832847A0: ListBase<Fesl::CheckProfanityTranslatorData *,allocator> (and 14 more)
template <typename T, typename Allocator>
inline void ListBase<T, Allocator>::DoClear()
{
    node_type *p = static_cast<node_type *>(mNode.mpNext);

    while (p != &mNode)
    {
        node_type *const pTemp = p;
        p = static_cast<node_type *>(p->mpNext);
        pTemp->~node_type();
        mAllocator.deallocate(pTemp, sizeof(node_type));
    }
}

///////////////////////////////////////////////////////////////////////
// list
///////////////////////////////////////////////////////////////////////

// 0x8327F1B0: list<Fesl::CheckProfanityTranslatorData *,allocator> (and 14 more)
template <typename T, typename Allocator>
inline list<T, Allocator>::list(const allocator_type &allocator)
    : base_type(allocator)
{
}

template <typename T, typename Allocator>
inline list<T, Allocator>::list(size_type n, const allocator_type &allocator)
    : base_type(allocator)
{
    DoInsertValues((ListNodeBase *)&mNode, n, value_type());
}

template <typename T, typename Allocator>
inline list<T, Allocator>::list(size_type n, const value_type &value, const allocator_type &allocator)
    : base_type(allocator)
{
    DoInsertValues((ListNodeBase *)&mNode, n, value);
}

// 0x832F9EA0: list<Fesl::AwardHistoryEvent,allocator> (and 2 more)
template <typename T, typename Allocator>
inline list<T, Allocator>::list(const this_type &x)
    : base_type(x.mAllocator)
{
    DoInsert((ListNodeBase *)&mNode, const_iterator((const ListNodeBase *)x.mNode.mpNext),
             const_iterator((const ListNodeBase *)&x.mNode), false_type());
}

template <typename T, typename Allocator>
template <typename InputIterator>
list<T, Allocator>::list(InputIterator first, InputIterator last)
    : base_type(PLASMA_EASTL_LIST_DEFAULT_ALLOCATOR)
{
    DoInsert((ListNodeBase *)&mNode, first, last, is_integral<InputIterator>());
}

// 0x8327F1F0: list<Fesl::CheckProfanityTranslatorData *,allocator> (and 12 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::iterator list<T, Allocator>::begin()
{
    return iterator((ListNodeBase *)mNode.mpNext);
}

// 0x832F4B98: list<Fesl::AwardHistoryEvent,allocator> (and 4 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_iterator list<T, Allocator>::begin() const
{
    return const_iterator((ListNodeBase *)mNode.mpNext);
}

// 0x8327F230: list<Fesl::CheckProfanityTranslatorData *,allocator> (and 12 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::iterator list<T, Allocator>::end()
{
    return iterator((ListNodeBase *)&mNode);
}

// 0x83345FF0: list<Fesl::GameManagerGameImpl::BackupMessageT,fixed_node_pool<20,32,4,0,1> > (and 2 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_iterator list<T, Allocator>::end() const
{
    return const_iterator((const ListNodeBase *)&mNode);
}

template <typename T, typename Allocator>
inline typename list<T, Allocator>::reverse_iterator list<T, Allocator>::rbegin()
{
    return reverse_iterator(iterator((ListNodeBase *)&mNode));
}

template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_reverse_iterator list<T, Allocator>::rbegin() const
{
    return const_reverse_iterator(const_iterator((const ListNodeBase *)&mNode));
}

template <typename T, typename Allocator>
inline typename list<T, Allocator>::reverse_iterator list<T, Allocator>::rend()
{
    return reverse_iterator(iterator((ListNodeBase *)mNode.mpNext));
}

template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_reverse_iterator list<T, Allocator>::rend() const
{
    return const_reverse_iterator(const_iterator((ListNodeBase *)mNode.mpNext));
}

// 0x832F7040: list<Fesl::FeslDateTime,allocator> (and 4 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::reference list<T, Allocator>::front()
{
    return static_cast<node_type *>(mNode.mpNext)->mValue;
}

template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_reference list<T, Allocator>::front() const
{
    return static_cast<node_type *>(mNode.mpNext)->mValue;
}

// 0x83349890: list<Fesl::LANSendRequest,fixed_node_pool<564,32,4,0,1> >
template <typename T, typename Allocator>
inline typename list<T, Allocator>::reference list<T, Allocator>::back()
{
    return static_cast<node_type *>(mNode.mpPrev)->mValue;
}

template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_reference list<T, Allocator>::back() const
{
    return static_cast<node_type *>(mNode.mpPrev)->mValue;
}

// 0x83346B08: list<shared_ptr<Fesl::GameManagerHostedGameImpl,...>,fixed_node_pool<20,4,4,0,1> >
template <typename T, typename Allocator>
inline bool list<T, Allocator>::empty() const
{
    return static_cast<node_type *>(mNode.mpNext) == &mNode;
}

// Without a size cache the nodes are counted (EASTL_DEBUG walks the links rather than calling
// distance()).

// 0x832F4C58: list<Fesl::AwardHistoryEvent,allocator> (and 9 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::size_type list<T, Allocator>::size() const
{
    const ListNodeBase *p = (ListNodeBase *)mNode.mpNext;
    size_type n = 0;

    while (p != (ListNodeBase *)&mNode)
    {
        ++n;
        p = (ListNodeBase *)p->mpNext;
    }
    return n;
}

// Assigns over the elements this list has, then erases the ones left over or appends the rest of
// x. The allocator is not copied.

// 0x832F9F58: list<Fesl::AwardHistoryEvent,allocator> (and 3 more)
template <typename T, typename Allocator>
typename list<T, Allocator>::this_type &list<T, Allocator>::operator=(const this_type &x)
{
    if (this != &x)
    {
        iterator       current((ListNodeBase *)mNode.mpNext);
        const_iterator first((const ListNodeBase *)x.mNode.mpNext);
        const_iterator last((const ListNodeBase *)&x.mNode);

        while ((current.mpNode != &mNode) && (first != last))
        {
            *current = *first;
            ++first;
            ++current;
        }

        if (first == last)
            erase(current, (ListNodeBase *)&mNode);
        else
            insert((ListNodeBase *)&mNode, first, last);
    }
    return *this;
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::assign(size_type n, const value_type &value)
{
    DoAssignValues(n, value);
}

// It turns out that the C++ std::list specifies a two argument version of assign that takes
// (int size, int value). These are not iterators, so we need to do a template compiler trick to
// do the right thing.

// 0x8334BDE8: list<Fesl::GameManagerGameImpl::BackupMessageT,fixed_node_pool<20,32,4,0,1> >::assign<const_iterator> (and 2 more)
template <typename T, typename Allocator>
template <typename InputIterator>
inline void list<T, Allocator>::assign(InputIterator first, InputIterator last)
{
    DoAssign(first, last, is_integral<InputIterator>());
}

// 0x8327F270: list<Fesl::CheckProfanityTranslatorData *,allocator> (and 10 more)
template <typename T, typename Allocator>
inline void list<T, Allocator>::clear()
{
    DoClear();
    DoInit();
}

// The reset function is a special extension function which unilaterally resets the container to
// an empty state without freeing the memory of the contained objects. This is useful for very
// quickly tearing down a container built into scratch memory.
template <typename T, typename Allocator>
inline void list<T, Allocator>::reset()
{
    DoInit();
}

template <typename T, typename Allocator>
void list<T, Allocator>::resize(size_type n, const value_type &value)
{
    iterator  current((ListNodeBase *)mNode.mpNext);
    size_type i = 0;

    while ((current.mpNode != &mNode) && (i < n))
    {
        ++current;
        ++i;
    }
    if (i == n)
        erase(current, (ListNodeBase *)&mNode);
    else
        insert((ListNodeBase *)&mNode, n - i, value);
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::resize(size_type n)
{
    resize(n, value_type());
}

// 0x832F7078: list<Fesl::FeslDateTime,allocator> (and 2 more)
template <typename T, typename Allocator>
inline void list<T, Allocator>::push_front(const value_type &value)
{
    DoInsertValue((ListNodeBase *)mNode.mpNext, value);
}

// 0x833464A8: list<Fesl::GameManagerGameImpl::BackupMessageDataHeapT,allocator>
template <typename T, typename Allocator>
inline void list<T, Allocator>::push_front()
{
    node_type *const pNode = DoCreateNode();
    ((ListNodeBase *)pNode)->insert((ListNodeBase *)mNode.mpNext);
}

// 0x83349948: list<Fesl::LANSendRequest,fixed_node_pool<564,32,4,0,1> > (and 1 more)
template <typename T, typename Allocator>
inline void list<T, Allocator>::pop_front()
{
    DoErase((ListNodeBase *)mNode.mpNext);
}

// 0x8327F2A0: list<Fesl::CheckProfanityTranslatorData *,allocator> (and 9 more)
template <typename T, typename Allocator>
inline void list<T, Allocator>::push_back(const value_type &value)
{
    DoInsertValue((ListNodeBase *)&mNode, value);
}

// 0x83349978: list<Fesl::LANSendRequest,fixed_node_pool<564,32,4,0,1> >
template <typename T, typename Allocator>
inline void list<T, Allocator>::push_back()
{
    node_type *const pNode = DoCreateNode();
    ((ListNodeBase *)pNode)->insert((ListNodeBase *)&mNode);
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::pop_back()
{
    DoErase((ListNodeBase *)mNode.mpPrev);
}

// 0x8334A0D0: list<unsigned int,fixed_node_pool<12,32,4,0,0> >
template <typename T, typename Allocator>
inline typename list<T, Allocator>::iterator
list<T, Allocator>::insert(iterator position, const value_type &value)
{
    node_type *const pNode = DoCreateNode(value);
    ((ListNodeBase *)pNode)->insert((ListNodeBase *)position.mpNode);
    return (ListNodeBase *)pNode;
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::insert(iterator position, size_type n, const value_type &value)
{
    // To do: Get rid of DoInsertValues and put its implementation directly here.
    DoInsertValues((ListNodeBase *)position.mpNode, n, value);
}

// 0x832FFDF0: list<Fesl::AwardHistoryEvent,allocator>::insert<const_iterator> (and 3 more)
template <typename T, typename Allocator>
template <typename InputIterator>
inline void list<T, Allocator>::insert(iterator position, InputIterator first, InputIterator last)
{
    DoInsert((ListNodeBase *)position.mpNode, first, last, is_integral<InputIterator>());
}

// 0x83300FF0: list<Fesl::AwardHistoryEvent,allocator> (and 8 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::iterator list<T, Allocator>::erase(iterator position)
{
    ++position;
    DoErase((ListNodeBase *)position.mpNode->mpPrev);
    return position;
}

// 0x832FE2E0: list<Fesl::AwardHistoryEvent,allocator> (and 6 more)
template <typename T, typename Allocator>
typename list<T, Allocator>::iterator list<T, Allocator>::erase(iterator first, iterator last)
{
    while (first != last)
        first = erase(first);
    return last;
}

// 0x8327F2D8: list<Fesl::CheckProfanityTranslatorData *,allocator> (and 1 more)
template <typename T, typename Allocator>
void list<T, Allocator>::remove(const value_type &value)
{
    iterator current((ListNodeBase *)mNode.mpNext);

    while (current.mpNode != &mNode)
    {
        if (!(*current == value))
            ++current; // We have duplicate '++current' statements here and below, but the logic here forces this.
        else
        {
            ++current;
            DoErase((ListNodeBase *)current.mpNode->mpPrev);
        }
    }
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::reverse()
{
    ((ListNodeBase &)mNode).reverse();
}

// Splicing operations cannot succeed if the two containers use unequal allocators. This issue is
// not addressed in the C++ 1998 standard but is discussed in the LWG defect reports, such as
// #431. There is no simple solution to this problem. One option is to throw an exception.
// Another option which probably captures the user intent most of the time is to copy the range
// from the source to the dest and remove it from the source.

template <typename T, typename Allocator>
inline void list<T, Allocator>::splice(iterator position, this_type &x)
{
    if (mAllocator == x.mAllocator)
    {
        if (!x.empty())
            ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)x.mNode.mpNext, (ListNodeBase *)&x.mNode);
    }
    else
    {
        insert(position, x.begin(), x.end());
        x.clear();
    }
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::splice(iterator position, this_type &x, iterator i)
{
    if (mAllocator == x.mAllocator)
    {
        iterator i2(i);
        ++i2;
        if ((position != i) && (position != i2))
            ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)i.mpNode, (ListNodeBase *)i2.mpNode);
    }
    else
    {
        insert(position, *i);
        x.erase(i);
    }
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::splice(iterator position, this_type &x, iterator first, iterator last)
{
    if (mAllocator == x.mAllocator)
    {
        if (first != last)
            ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)first.mpNode, (ListNodeBase *)last.mpNode);
    }
    else
    {
        insert(position, first, last);
        x.erase(first, last);
    }
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::swap(this_type &x)
{
    if (mAllocator == x.mAllocator) // If allocators are equivalent...
    {
        // We leave mAllocator as-is.
        ListNodeBase::swap((ListNodeBase &)mNode, (ListNodeBase &)x.mNode); // We need to implement a special swap because we can't do a shallow swap.
    }
    else // else swap the contents.
    {
        const this_type temp(*this); // Can't call plasma_eastl::swap because that would
        *this = x;                   // itself call this member swap function.
        x     = temp;
    }
}

template <typename T, typename Allocator>
void list<T, Allocator>::merge(this_type &x)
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

template <typename T, typename Allocator>
void list<T, Allocator>::unique()
{
    iterator       first(begin());
    const iterator last(end());

    if (first != last)
    {
        iterator next(first);

        while (++next != last)
        {
            if (*first == *next)
                DoErase((ListNodeBase *)next.mpNode);
            else
                first = next;
            next = first;
        }
    }
}

template <typename T, typename Allocator>
void list<T, Allocator>::sort()
{
    // We implement the algorithm employed by Chris Caulfield whereby we use recursive function
    // calls to sort the list. The sorting of a very large list may fail due to stack overflow if
    // the stack is exhausted.

    // If the size is >= 2 (without calling the more expensive size() function)...
    if ((static_cast<node_type *>(mNode.mpNext) != &mNode) &&
        (static_cast<node_type *>(mNode.mpNext) != static_cast<node_type *>(mNode.mpPrev)))
    {
        // Split the list into 2 roughly equal halves.
        this_type leftList(this->get_allocator());     // This should cause no memory allocation.
        this_type rightList(this->get_allocator());

        // We find an iterator which is in the middle of the list.
        iterator mid(begin());
        plasma_eastl::advance(mid, size() / 2);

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

template <typename T, typename Allocator>
inline bool list<T, Allocator>::validate() const
{
    // Without a size cache there is no count to check the links against.
    // To do: More validation.
    return true;
}

template <typename T, typename Allocator>
inline int list<T, Allocator>::validate_iterator(const_iterator i) const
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

// Default-initializes the value (value_type, not value_type()): a plain-data value is left
// uninitialized, as the binary's LANSendRequest instance does.
// 0x83351BE0: list<Fesl::LANSendRequest,fixed_node_pool<564,32,4,0,1> > (and 1 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::node_type *list<T, Allocator>::DoCreateNode()
{
    node_type *const pNode = DoAllocateNode();
    ::new(&pNode->mValue) value_type;
    return pNode;
}

// 0x832FE388: list<Fesl::AwardHistoryEvent,allocator> (and 13 more)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::node_type *list<T, Allocator>::DoCreateNode(const value_type &value)
{
    node_type *const pNode = DoAllocateNode();
    ::new(&pNode->mValue) value_type(value);
    return pNode;
}

template <typename T, typename Allocator>
template <typename Integer>
inline void list<T, Allocator>::DoAssign(Integer n, Integer value, true_type)
{
    DoAssignValues(static_cast<size_type>(n), static_cast<value_type>(value));
}

// 0x833617F0: list<unsigned int,fixed_node_pool<12,32,4,0,0> >::DoAssign<const_iterator> (and 2 more)
template <typename T, typename Allocator>
template <typename InputIterator>
void list<T, Allocator>::DoAssign(InputIterator first, InputIterator last, false_type)
{
    node_type *pNode = static_cast<node_type *>(mNode.mpNext);

    for (; (pNode != &mNode) && (first != last); ++first)
    {
        pNode->mValue = *first;
        pNode         = static_cast<node_type *>(pNode->mpNext);
    }

    if (first == last)
        erase(iterator((ListNodeBase *)pNode), (ListNodeBase *)&mNode);
    else
        DoInsert((ListNodeBase *)&mNode, first, last, false_type());
}

template <typename T, typename Allocator>
void list<T, Allocator>::DoAssignValues(size_type n, const value_type &value)
{
    node_type *pNode = static_cast<node_type *>(mNode.mpNext);

    for (; (pNode != &mNode) && (n > 0); --n)
    {
        pNode->mValue = value;
        pNode         = static_cast<node_type *>(pNode->mpNext);
    }

    if (n)
        DoInsertValues((ListNodeBase *)&mNode, n, value);
    else
        erase(iterator((ListNodeBase *)pNode), (ListNodeBase *)&mNode);
}

template <typename T, typename Allocator>
template <typename Integer>
inline void list<T, Allocator>::DoInsert(ListNodeBase *pNode, Integer n, Integer value, true_type)
{
    DoInsertValues(pNode, static_cast<size_type>(n), static_cast<value_type>(value));
}

// 0x832FFCE0: list<Fesl::AwardHistoryEvent,allocator>::DoInsert<const_iterator> (and 6 more)
template <typename T, typename Allocator>
template <typename InputIterator>
inline void list<T, Allocator>::DoInsert(ListNodeBase *pNode, InputIterator first, InputIterator last, false_type)
{
    for (; first != last; ++first)
        DoInsertValue(pNode, *first);
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::DoInsertValues(ListNodeBase *pNode, size_type n, const value_type &value)
{
    for (; n > 0; --n)
        DoInsertValue(pNode, value);
}

// 0x83284538: list<Fesl::CheckProfanityTranslatorData *,allocator> (and 13 more)
template <typename T, typename Allocator>
inline void list<T, Allocator>::DoInsertValue(ListNodeBase *pNode, const value_type &value)
{
    node_type *const pNodeNew = DoCreateNode(value);
    ((ListNodeBase *)pNodeNew)->insert(pNode);
}

// 0x832845E8: list<Fesl::CheckProfanityTranslatorData *,allocator> (and 10 more)
template <typename T, typename Allocator>
inline void list<T, Allocator>::DoErase(ListNodeBase *pNode)
{
    pNode->remove();
    ((node_type *)pNode)->~node_type();
    DoFreeNode((node_type *)pNode);
}

///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
bool operator==(const list<T, Allocator> &a, const list<T, Allocator> &b)
{
    typename list<T, Allocator>::const_iterator ia   = a.begin();
    typename list<T, Allocator>::const_iterator ib   = b.begin();
    typename list<T, Allocator>::const_iterator enda = a.end();
    typename list<T, Allocator>::const_iterator endb = b.end();

    // Without a size cache, both ends are checked as the elements are compared.
    while ((ia != enda) && (ib != endb) && (*ia == *ib))
    {
        ++ia;
        ++ib;
    }
    return (ia == enda) && (ib == endb);
}

template <typename T, typename Allocator>
bool operator<(const list<T, Allocator> &a, const list<T, Allocator> &b)
{
    return plasma_eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}

template <typename T, typename Allocator>
bool operator!=(const list<T, Allocator> &a, const list<T, Allocator> &b)
{
    return !(a == b);
}

template <typename T, typename Allocator>
bool operator>(const list<T, Allocator> &a, const list<T, Allocator> &b)
{
    return b < a;
}

template <typename T, typename Allocator>
bool operator<=(const list<T, Allocator> &a, const list<T, Allocator> &b)
{
    return !(b < a);
}

template <typename T, typename Allocator>
bool operator>=(const list<T, Allocator> &a, const list<T, Allocator> &b)
{
    return !(a < b);
}

template <typename T, typename Allocator>
void swap(list<T, Allocator> &a, list<T, Allocator> &b)
{
    a.swap(b);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_LIST_H
