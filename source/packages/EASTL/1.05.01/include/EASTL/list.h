// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL list: a doubly linked list of nodes allocated through the list's allocator, with
/// std::list's interface plus a few extensions (reset(), validate()).
///
/// This build is EASTL's debug configuration: nodes link through ListNodeBaseProxy (typed links
/// a debugger can follow; the list code works on them as ListNodeBase), and with
/// EASTL_LIST_SIZE_CACHE (the game's setting) the list caches its size in mSize (size() is O(1)).
///
/// The generated file had one explicit specialization per instantiation (36 list classes, 600
/// functions of 51 members in the binary); these are the generic templates they came from, with
/// the member sets the PDB lists.

#ifndef EASTL_LIST_H
#define EASTL_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/type_traits.h"
#include "EASTL/iterator.h"
#include "EASTL/algorithm.h"

#include <new>
#include <stddef.h>

/// EASTL_LIST_DEFAULT_NAME: the name of a list's allocator when it is given none.
#ifndef EASTL_LIST_DEFAULT_NAME
    #define EASTL_LIST_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " list" // "EASTL list"
#endif

#ifndef EASTL_LIST_DEFAULT_ALLOCATOR
    #define EASTL_LIST_DEFAULT_ALLOCATOR allocator_type(EASTL_LIST_DEFAULT_NAME)
#endif

// EASTL_LIST_SIZE_CACHE (1 for the game, 0 for realmemcard) is set in EASTL/internal/config.h.

namespace eastl {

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
// 0x83A51778: ListNode<RealmcCore::MessagePtr> implicit destructor, 0x83A52518: ListNode<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>> implicit destructor (stripped libraries)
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
/// The part of list that holds its data: the anchor node (mNode), the cached size and the
/// allocator. Allocation and freeing of nodes go through here.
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
    #if EASTL_LIST_SIZE_CACHE
        size_type  mSize;
    #endif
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
// 0x830E6DC8: list<Attrib::Collection const *,allocator> implicit destructor, 0x830E6DD0: list<Attrib::Class const *,allocator> implicit destructor, 0x83A539E0: list<RealmcCore::MessagePtr,RealmcCore::allocator> implicit destructor, 0x83A53DF0: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> implicit destructor (stripped libraries)
template <typename T, typename Allocator = EASTLAllocatorType>
class list : public ListBase<T, Allocator>
{
public:
    typedef ListBase<T, Allocator>                  base_type;
    typedef list<T, Allocator>                      this_type;
    typedef T                                       value_type;
    typedef T *                                     pointer;
    typedef const T *                               const_pointer;
    typedef T &                                     reference;
    typedef const T &                               const_reference;
    typedef ListIterator<T, T *, T &>               iterator;
    typedef ListIterator<T, const T *, const T &>   const_iterator;
    typedef eastl::reverse_iterator<iterator>       reverse_iterator;
    typedef eastl::reverse_iterator<const_iterator> const_reverse_iterator;
    typedef typename base_type::size_type           size_type;
    typedef typename base_type::difference_type     difference_type;
    typedef typename base_type::allocator_type      allocator_type;
    typedef typename base_type::node_type           node_type;
    typedef typename base_type::base_node_type      base_node_type;

protected:
    using base_type::mNode;
#if EASTL_LIST_SIZE_CACHE
    using base_type::mSize;
#endif
    using base_type::mAllocator;
    using base_type::DoAllocateNode;
    using base_type::DoFreeNode;
    using base_type::DoClear;
    using base_type::DoInit;

public:
    list(const allocator_type &allocator = EASTL_LIST_DEFAULT_ALLOCATOR);
    list(size_type n, const allocator_type &allocator = EASTL_LIST_DEFAULT_ALLOCATOR);
    list(size_type n, const value_type &value, const allocator_type &allocator = EASTL_LIST_DEFAULT_ALLOCATOR);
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

// 0x828426C0
inline void ListNodeBase::insert(ListNodeBase *pNext)
{
    mpNext = pNext;
    mpPrev = pNext->mpPrev;
    pNext->mpPrev->mpNext = this;
    pNext->mpPrev = this;
}

// 0x828426E8
inline void ListNodeBase::remove()
{
    mpPrev->mpNext = mpNext;
    mpNext->mpPrev = mpPrev;
}

///////////////////////////////////////////////////////////////////////
// ListIterator
///////////////////////////////////////////////////////////////////////

// 0x82840D40: ListIterator<Anim::DataBase const *,...> (and the other 10)
template <typename T, typename Pointer, typename Reference>
inline ListIterator<T, Pointer, Reference>::ListIterator()
{
    #if EASTL_DEBUG
        mpNode = NULL;
    #endif
}

// 0x82841598: ListIterator<Anim::DataBase const *,...> (and the other 33)
// 0x830E4BE0: ListIterator<Attrib::Collection const *,Attrib::Collection const * *,Attrib::Collection const * &>, 0x830E4C08: ListIterator<Attrib::Class const *,Attrib::Class const * *,Attrib::Class const * &>, 0x83A4FBF0: ListIterator<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> *,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> &> (stripped libraries)
template <typename T, typename Pointer, typename Reference>
inline ListIterator<T, Pointer, Reference>::ListIterator(const ListNodeBase *pNode)
    : mpNode(static_cast<node_type *>((ListNode<T> *)const_cast<ListNodeBase *>(pNode))) // All this casting is in the name of making runtime debugging much easier on the user.
{
}

// 0x828415B8: ListIterator<PoolStack<Anim::AnimTree::Animation> *,...> (and the other 23); the
// copy constructor of an iterator, the conversion to const_iterator of a const_iterator
// 0x830E4BD0: ListIterator<Attrib::Collection const *,Attrib::Collection const * *,Attrib::Collection const * &>, 0x830E4BF8: ListIterator<Attrib::Class const *,Attrib::Class const * *,Attrib::Class const * &>, 0x83A4FAA8: ListIterator<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> *,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> &> (stripped libraries)
template <typename T, typename Pointer, typename Reference>
inline ListIterator<T, Pointer, Reference>::ListIterator(const iterator &x)
    : mpNode(const_cast<node_type *>(x.mpNode))
{
}

// 0x82840D50: ListIterator<Anim::DataBase const *,...> (and the other 34)
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::reference
// 0x830E4B28: ListIterator<Attrib::Collection const *,Attrib::Collection const * *,Attrib::Collection const * &>, 0x830E4B38: ListIterator<Attrib::Class const *,Attrib::Class const * *,Attrib::Class const * &>, 0x83A4FAB8: ListIterator<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> *,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> &> (stripped libraries)
ListIterator<T, Pointer, Reference>::operator*() const
{
    return mpNode->mValue;
}

// 0x82A5F538: ListIterator<eastl::intrusive_ptr<Sk8::Inventory::Resource>,... const *,...>
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::pointer
ListIterator<T, Pointer, Reference>::operator->() const
{
    return &mpNode->mValue;
}

// 0x82840D60: ListIterator<Anim::DataBase const *,...> (and the other 34)
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::this_type &
// 0x830E4BE8: ListIterator<Attrib::Collection const *,Attrib::Collection const * *,Attrib::Collection const * &>, 0x830E4C10: ListIterator<Attrib::Class const *,Attrib::Class const * *,Attrib::Class const * &>, 0x83A4FBF8: ListIterator<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> *,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> &> (stripped libraries)
ListIterator<T, Pointer, Reference>::operator++()
{
    mpNode = static_cast<node_type *>(mpNode->mpNext);
    return *this;
}

// 0x82B91B18: ListIterator<unsigned int,unsigned int *,unsigned int &> (and the other 1)
template <typename T, typename Pointer, typename Reference>
inline typename ListIterator<T, Pointer, Reference>::this_type
ListIterator<T, Pointer, Reference>::operator++(int)
{
    this_type temp(*this);
    mpNode = static_cast<node_type *>(mpNode->mpNext);
    return temp;
}

// 0x82B5B3D8: ListIterator<unsigned int,unsigned int *,unsigned int &> (and the other 1)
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

// 0x82840DC8: two ListIterator<PoolStack<Anim::AnimTree::Animation> *,...> (and the other 3)
// 0x830E4B48: operator==<Attrib::Collection const *,Attrib::Collection const * *,Attrib::Collection const * &,Attrib::Collection const * *,Attrib::Collection const * &>, 0x830E4B60: operator==<Attrib::Class const *,Attrib::Class const * *,Attrib::Class const * &,Attrib::Class const * *,Attrib::Class const * &> (stripped libraries)
template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB>
inline bool operator==(const ListIterator<T, PointerA, ReferenceA> &a,
                       const ListIterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode == b.mpNode;
}

// 0x82ACE4A8: ListIterator<Sk8::Pedestrian *,...> const and non-const (and the other 1)
template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB>
inline bool operator!=(const ListIterator<T, PointerA, ReferenceA> &a,
                       const ListIterator<T, PointerB, ReferenceB> &b)
{
    return a.mpNode != b.mpNode;
}

// We provide a version of operator!= for the case where the iterators are of the same type. This
// helps prevent ambiguity errors in the presence of rel_ops.

// 0x82840E60: two ListIterator<void *,void * const *,void * const &> (and the other 32)
// 0x830E4B78: operator!=<Attrib::Collection const *,Attrib::Collection const * *,Attrib::Collection const * &>, 0x830E4B98: operator!=<Attrib::Class const *,Attrib::Class const * *,Attrib::Class const * &>, 0x83A4FAC8: operator!=<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> *,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> &> (stripped libraries)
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

// 0x82849820: ListBase<Anim::DataBase const *,allocator> (and the other 33)
// 0x830E6840: ListBase<Attrib::Collection const *,allocator>, 0x830E6880: ListBase<Attrib::Class const *,allocator>, 0x83A50750: ListBase<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator>, 0x83A50960: ListBase<RealmcCore::MessagePtr,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline ListBase<T, Allocator>::ListBase(const allocator_type &allocator)
    : mNode(),
      #if EASTL_LIST_SIZE_CACHE
      mSize(0),
      #endif
      mAllocator(allocator)
{
    DoInit();
}

// 0x8284D038: ListBase<Anim::DataBase const *,allocator> (and the other 33)
// 0x830E66D8: ListBase<Attrib::Collection const *,allocator>, 0x830E66E0: ListBase<Attrib::Class const *,allocator>, 0x83A53858: ListBase<RealmcCore::MessagePtr,RealmcCore::allocator>, 0x83A53C70: ListBase<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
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

// 0x8284F250: ListBase<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 32)
// 0x830E4C50: ListBase<Attrib::Collection const *,allocator>, 0x830E4C70: ListBase<Attrib::Class const *,allocator>, 0x83A4FFD0: ListBase<RealmcCore::MessagePtr,RealmcCore::allocator>, 0x83A50ED8: ListBase<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename ListBase<T, Allocator>::node_type *ListBase<T, Allocator>::DoAllocateNode()
{
    return (node_type *)allocate_memory(mAllocator, sizeof(node_type), kAlignment, kAlignmentOffset);
}

// 0x82849E10: ListBase<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 32)
// 0x830E4C20: ListBase<Attrib::Collection const *,allocator>, 0x830E4C28: ListBase<Attrib::Class const *,allocator>, 0x83A4FCD8: ListBase<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator>, 0x83A4FE60: ListBase<RealmcCore::MessagePtr,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void ListBase<T, Allocator>::DoFreeNode(node_type *pNode)
{
    mAllocator.deallocate(pNode, sizeof(node_type));
}

// 0x82841600: ListBase<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 33)
// 0x830E5030: ListBase<Attrib::Collection const *,allocator>, 0x830E5040: ListBase<Attrib::Class const *,allocator>, 0x83A4FCE8: ListBase<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator>, 0x83A4FE70: ListBase<RealmcCore::MessagePtr,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void ListBase<T, Allocator>::DoInit()
{
    mNode.mpNext = (ListNode<T> *)&mNode;
    mNode.mpPrev = (ListNode<T> *)&mNode;
}

// Destroys and frees every element; the anchor and mSize are left for the caller to reset.

// 0x82849850: ListBase<Anim::DataBase const *,allocator> (and the other 33)
// 0x830E4F68: ListBase<Attrib::Collection const *,allocator>, 0x830E4FB8: ListBase<Attrib::Class const *,allocator>, 0x83A52F30: ListBase<RealmcCore::MessagePtr,RealmcCore::allocator>, 0x83A53908: ListBase<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void ListBase<T, Allocator>::DoClear()
{
    node_type *p = static_cast<node_type *>(mNode.mpNext);

    while (p != &mNode)
    {
        node_type *const pTemp = p;
        p = static_cast<node_type *>(p->mpNext);
        pTemp->~node_type();
        DoFreeNode(pTemp);
    }
}

///////////////////////////////////////////////////////////////////////
// list
///////////////////////////////////////////////////////////////////////

// 0x8284E868: list<Anim::DataBase const *,allocator> (and the other 33)
// 0x830E7470: list<Attrib::Collection const *,allocator>, 0x830E7498: list<Attrib::Class const *,allocator>, 0x83A53860: list<RealmcCore::MessagePtr,RealmcCore::allocator>, 0x83A53F28: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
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

// 0x829FE318: list<eastl::intrusive_ptr<Sk8::Inventory::Resource>,allocator> (and the other 2)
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
    : base_type(EASTL_LIST_DEFAULT_ALLOCATOR)
{
    DoInsert((ListNodeBase *)&mNode, first, last, is_integral<InputIterator>());
}

// 0x82848EB0: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 28)
// 0x830E6828: list<Attrib::Collection const *,allocator>, 0x830E6868: list<Attrib::Class const *,allocator>, 0x83A506A8: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::iterator list<T, Allocator>::begin()
{
    return iterator((ListNodeBase *)mNode.mpNext);
}

// 0x82848E80: list<Anim::DataBase const *,allocator> (and the other 6)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_iterator list<T, Allocator>::begin() const
{
    return const_iterator((ListNodeBase *)mNode.mpNext);
}

// 0x82848EC0: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 27)
// 0x830E6838: list<Attrib::Collection const *,allocator>, 0x830E6878: list<Attrib::Class const *,allocator>, 0x83A506B8: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::iterator list<T, Allocator>::end()
{
    return iterator((ListNodeBase *)&mNode);
}

// 0x82848E90: list<Anim::DataBase const *,allocator> (and the other 6)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_iterator list<T, Allocator>::end() const
{
    return const_iterator((const ListNodeBase *)&mNode);
}

// 0x82B5DCC8: list<unsigned int,allocator> (and the other 1)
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

// 0x82B5DCD8: list<unsigned int,allocator>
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

// 0x82840E10: list<void *,fixed_node_pool<12,3,4,0,0,allocator> > (and the other 9)
// 0x83A4FBC8: list<RealmcCore::MessagePtr,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::reference list<T, Allocator>::front()
{
    return static_cast<node_type *>(mNode.mpNext)->mValue;
}

// 0x82B5B3B8: list<unsigned int,allocator> (and the other 1)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_reference list<T, Allocator>::front() const
{
    return static_cast<node_type *>(mNode.mpNext)->mValue;
}

// 0x82840DA8: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 4)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::reference list<T, Allocator>::back()
{
    return static_cast<node_type *>(mNode.mpPrev)->mValue;
}

// 0x82B25F38: list<unsigned int,allocator>
template <typename T, typename Allocator>
inline typename list<T, Allocator>::const_reference list<T, Allocator>::back() const
{
    return static_cast<node_type *>(mNode.mpPrev)->mValue;
}

// 0x82ACD290: list<Sk8::Pedestrian *,fixed_node_pool<12,60,4,0,0,allocator> > (and the other 12)
// 0x83A4FA90: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator>, 0x83A4FBD8: list<RealmcCore::MessagePtr,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline bool list<T, Allocator>::empty() const
{
    return static_cast<node_type *>(mNode.mpNext) == &mNode;
}

// 0x82840DB8: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 15)
// 0x830E4A38: list<Attrib::Collection const *,allocator>, 0x830E4A40: list<Attrib::Class const *,allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::size_type list<T, Allocator>::size() const
{
    #if EASTL_LIST_SIZE_CACHE
        return mSize;
    #else
        #if EASTL_DEBUG
            const ListNodeBase *p = (const ListNodeBase *)mNode.mpNext;
            size_type n = 0;
            while (p != (const ListNodeBase *)&mNode)
            {
                ++n;
                p = (const ListNodeBase *)p->mpNext;
            }
            return n;
        #else
            // The following optimizes to slightly better code than the code above.
            return (size_type)eastl::distance(const_iterator((const ListNodeBase *)mNode.mpNext), const_iterator((const ListNodeBase *)&mNode));
        #endif
    #endif
}

// Assigns over the elements this list has, then erases the ones left over or appends the rest of
// x. The allocator is not copied.

// 0x82B6A4E0: list<unsigned int,allocator>
template <typename T, typename Allocator>
typename list<T, Allocator>::this_type &list<T, Allocator>::operator=(const this_type &x)
{
    if (this != &x)
    {
        iterator       current((ListNodeBase *)mNode.mpNext);
        const_iterator first((const ListNodeBase *)x.mNode.mpNext);
        iterator       last((ListNodeBase *)&mNode);
        const_iterator lastX((const ListNodeBase *)&x.mNode);

        while ((current != last) && (first != lastX))
        {
            *current = *first;
            ++first;
            ++current;
        }

        if (first == lastX)
            erase(current, last);
        else
            insert(last, first, lastX);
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

// 0x82B709A8: list<unsigned int,fixed_node_pool<12,16,4,0,0,allocator> >::assign<const_iterator>
template <typename T, typename Allocator>
template <typename InputIterator>
inline void list<T, Allocator>::assign(InputIterator first, InputIterator last)
{
    DoAssign(first, last, is_integral<InputIterator>());
}

// 0x8284E898: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 8)
template <typename T, typename Allocator>
inline void list<T, Allocator>::clear()
{
    DoClear();
    DoInit();
    #if EASTL_LIST_SIZE_CACHE
        mSize = 0;
    #endif
}

// The reset function is a special extension function which unilaterally resets the container to
// an empty state without freeing the memory of the contained objects. This is useful for very
// quickly tearing down a container built into scratch memory.
template <typename T, typename Allocator>
inline void list<T, Allocator>::reset()
{
    DoInit();
    #if EASTL_LIST_SIZE_CACHE
        mSize = 0;
    #endif
}

// 0x82867210: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 1)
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

// 0x8286A600: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 1)
template <typename T, typename Allocator>
inline void list<T, Allocator>::resize(size_type n)
{
    resize(n, value_type());
}

// 0x82BD6828: list<unsigned int,fixed_node_pool<12,16,4,0,0,allocator> >
template <typename T, typename Allocator>
inline void list<T, Allocator>::push_front(const value_type &value)
{
    DoInsertValue((ListNodeBase *)mNode.mpNext, value);
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::push_front()
{
    node_type *const pNode = DoCreateNode();
    ((ListNodeBase *)pNode)->insert((ListNodeBase *)mNode.mpNext);
    #if EASTL_LIST_SIZE_CACHE
        ++mSize;
    #endif
}

// 0x828E7060: list<Sk8::Audio::tAsyncInfo *,allocator> (and the other 6)
// 0x830E74C0: list<Attrib::Collection const *,allocator>, 0x830E7518: list<Attrib::Class const *,allocator>, 0x83A52E20: list<RealmcCore::MessagePtr,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void list<T, Allocator>::pop_front()
{
    DoErase((ListNodeBase *)mNode.mpNext);
}

// 0x82862698: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 29)
// 0x830E81C0: list<Attrib::Collection const *,allocator>, 0x830E81D0: list<Attrib::Class const *,allocator>, 0x83A52E88: list<RealmcCore::MessagePtr,RealmcCore::allocator>, 0x83A537F8: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void list<T, Allocator>::push_back(const value_type &value)
{
    DoInsertValue((ListNodeBase *)&mNode, value);
}

template <typename T, typename Allocator>
inline void list<T, Allocator>::push_back()
{
    node_type *const pNode = DoCreateNode();
    ((ListNodeBase *)pNode)->insert((ListNodeBase *)&mNode);
    #if EASTL_LIST_SIZE_CACHE
        ++mSize;
    #endif
}

// 0x8284E8F8: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 3)
template <typename T, typename Allocator>
inline void list<T, Allocator>::pop_back()
{
    DoErase((ListNodeBase *)mNode.mpPrev);
}

// 0x82B6A0C8: list<unsigned int,allocator> (and the other 2)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::iterator
list<T, Allocator>::insert(iterator position, const value_type &value)
{
    node_type *const pNode = DoCreateNode(value);
    ((ListNodeBase *)pNode)->insert((ListNodeBase *)position.mpNode);
    #if EASTL_LIST_SIZE_CACHE
        ++mSize;
    #endif
    return (ListNodeBase *)pNode;
}

// 0x828633B0: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 1)
template <typename T, typename Allocator>
inline void list<T, Allocator>::insert(iterator position, size_type n, const value_type &value)
{
    // To do: Get rid of DoInsertValues and put its implementation directly here.
    DoInsertValues((ListNodeBase *)position.mpNode, n, value);
}

// 0x82B68280: list<unsigned int,allocator>::insert<const_iterator>
template <typename T, typename Allocator>
template <typename InputIterator>
inline void list<T, Allocator>::insert(iterator position, InputIterator first, InputIterator last)
{
    DoInsert((ListNodeBase *)position.mpNode, first, last, is_integral<InputIterator>());
}

// 0x8284DFB8: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 21)
// 0x83A53C18: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename list<T, Allocator>::iterator list<T, Allocator>::erase(iterator position)
{
    ++position;
    DoErase((ListNodeBase *)position.mpNode->mpPrev);
    return position;
}

// 0x8284EF70: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 5)
template <typename T, typename Allocator>
typename list<T, Allocator>::iterator list<T, Allocator>::erase(iterator first, iterator last)
{
    while (first != last)
        first = erase(first);
    return last;
}

// 0x8284EA68: list<void *,fixed_node_pool<12,3,4,0,0,allocator> > (and the other 9)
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
        #if EASTL_LIST_SIZE_CACHE
            if (x.mSize)
            {
                ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)x.mNode.mpNext, (ListNodeBase *)&x.mNode);
                mSize += x.mSize;
                x.mSize = 0;
            }
        #else
            if (!x.empty())
                ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)x.mNode.mpNext, (ListNodeBase *)&x.mNode);
        #endif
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
        {
            ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)i.mpNode, (ListNodeBase *)i2.mpNode);

            #if EASTL_LIST_SIZE_CACHE
                ++mSize;
                --x.mSize;
            #endif
        }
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
        #if EASTL_LIST_SIZE_CACHE
            const size_type n = (size_type)eastl::distance(first, last);

            if (n)
            {
                ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)first.mpNode, (ListNodeBase *)last.mpNode);
                mSize += n;
                x.mSize -= n;
            }
        #else
            if (first != last)
                ((ListNodeBase *)position.mpNode)->splice((ListNodeBase *)first.mpNode, (ListNodeBase *)last.mpNode);
        #endif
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
        #if EASTL_LIST_SIZE_CACHE
            eastl::swap(mSize, x.mSize);
        #endif
    }
    else // else swap the contents.
    {
        const this_type temp(*this); // Can't call eastl::swap because that would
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
        eastl::advance(mid, size() / 2);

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
    #if EASTL_LIST_SIZE_CACHE
        size_type n = 0;

        for (const_iterator i(begin()), iEnd(end()); i != iEnd; ++i)
            ++n;

        if (n != mSize)
            return false;
    #endif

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

template <typename T, typename Allocator>
inline typename list<T, Allocator>::node_type *list<T, Allocator>::DoCreateNode()
{
    node_type *const pNode = DoAllocateNode();
    ::new(&pNode->mValue) value_type();
    return pNode;
}

// 0x82850550: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 32)
// 0x830E6B00: list<Attrib::Collection const *,allocator>, 0x830E6B60: list<Attrib::Class const *,allocator>, 0x83A51968: list<RealmcCore::MessagePtr,RealmcCore::allocator>, 0x83A52610: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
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

// 0x82B703D8: list<unsigned int,fixed_node_pool<12,16,4,0,0,allocator> >::DoAssign<const_iterator>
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

// 0x829F5BF8: list<eastl::intrusive_ptr<Sk8::Inventory::Resource>,allocator>::DoInsert<const_iterator> (and the other 3)
template <typename T, typename Allocator>
template <typename InputIterator>
inline void list<T, Allocator>::DoInsert(ListNodeBase *pNode, InputIterator first, InputIterator last, false_type)
{
    for (; first != last; ++first)
        DoInsertValue(pNode, *first);
}

// 0x82858AE8: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 1)
template <typename T, typename Allocator>
inline void list<T, Allocator>::DoInsertValues(ListNodeBase *pNode, size_type n, const value_type &value)
{
    for (; n > 0; --n)
        DoInsertValue(pNode, value);
}

// 0x828581E8: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 31)
// 0x830E7608: list<Attrib::Collection const *,allocator>, 0x830E7680: list<Attrib::Class const *,allocator>, 0x83A52560: list<RealmcCore::MessagePtr,RealmcCore::allocator>, 0x83A52ED0: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void list<T, Allocator>::DoInsertValue(ListNodeBase *pNode, const value_type &value)
{
    node_type *const pNodeNew = DoCreateNode(value);
    ((ListNodeBase *)pNodeNew)->insert(pNode);
    #if EASTL_LIST_SIZE_CACHE
        ++mSize;
    #endif
}

// 0x8284D4A0: list<PoolStack<Anim::AnimTree::Animation> *,fixed_node_pool<12,4,4,0,0,allocator> > (and the other 32)
// 0x830E69B8: list<Attrib::Collection const *,allocator>, 0x830E6A10: list<Attrib::Class const *,allocator>, 0x83A525A8: list<RealmcCore::MessagePtr,RealmcCore::allocator>, 0x83A53890: list<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void list<T, Allocator>::DoErase(ListNodeBase *pNode)
{
    pNode->remove();
    ((node_type *)pNode)->~node_type();
    DoFreeNode((node_type *)pNode);
    #if EASTL_LIST_SIZE_CACHE
        --mSize;
    #endif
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

    #if EASTL_LIST_SIZE_CACHE
        if (a.size() == b.size())
        {
            while ((ia != enda) && (*ia == *ib))
            {
                ++ia;
                ++ib;
            }
            return (ia == enda);
        }
        return false;
    #else
        typename list<T, Allocator>::const_iterator endb = b.end();

        while ((ia != enda) && (ib != endb) && (*ia == *ib))
        {
            ++ia;
            ++ib;
        }
        return (ia == enda) && (ib == endb);
    #endif
}

template <typename T, typename Allocator>
bool operator<(const list<T, Allocator> &a, const list<T, Allocator> &b)
{
    return eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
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

} // namespace eastl

#endif // EASTL_LIST_H
