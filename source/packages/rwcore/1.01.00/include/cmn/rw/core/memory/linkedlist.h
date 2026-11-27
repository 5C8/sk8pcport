// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Header file for the general linked list implementation.

#ifndef RW_CORE_MEMORY_LINKEDLIST_H
#define RW_CORE_MEMORY_LINKEDLIST_H
#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"

#if defined _MSC_VER
    #pragma once
#endif

namespace rw
{

/*************************************************************************************************************
 Defines
 */

/*************************************************************************************************************
 Enums
 */

/*************************************************************************************************************
 Typedef Enums
 */

/*************************************************************************************************************
 Typedef Structs + Unions
 */

/**
A double linked list structure
 */
typedef struct LinkListTag LinkList;

/**
A link in a double linked list
 */
typedef struct LLLink LLLink;

/*************************************************************************************************************
 Typedef Function Pointers
 */

/*************************************************************************************************************
 Structs + Unions
 */

/// A link on a doubly-linked list, with a void pointer to user data.
///
/// Links are joined in a circular list, the linked list structure itself holding the
/// 'terminator' link (see LinkListTag). next and prev point to the next and previous links in
/// the chain; they point to the link itself when the terminator is the only link of a list.
///
/// data is not initialized by the linked list functions, so a client that uses it must set it
/// (LLLinkSetData). Code walks a list from LinkListGetFirstLLLink(list) with LLLinkGetNext
/// until it reaches LinkListGetTerminator(list):
///
///     for (LLLink *link = LinkListGetFirstLLLink(list); link != LinkListGetTerminator(list);
///          link = LLLinkGetNext(link))
///     {
///         Use(LLLinkGetData(link));
///     }
struct LLLink
{
    LLLink *next;
    LLLink *prev;
    void *data;
};

/// A circular doubly-linked list (LinkList).
///
/// terminator is the link that represents the start (and end) of the list: its next is the
/// first link and its prev the last one, and both point back to it when the list is empty
/// (LinkListInitialize). LinkListGetTerminator returns it for pointer comparisons only; no
/// linked list call is made on it. LinkListAddLLLink appends a link at the end of the list,
/// before the terminator.
struct LinkListTag
{
    LLLink terminator; /* Terminator embedded in linked list */
};


/*************************************************************************************************************
 Global Variables
 */

/*************************************************************************************************************
 Internal Functions Prototypes
 */

/*************************************************************************************************************
 External Functions Prototypes
 */

extern void
LinkListInitialize(LinkList *list);

extern void
LLLinkInitialize(LLLink *link);

extern void
LinkListAddLLLink(LinkList *list, LLLink *link);

extern void
LinkListRemoveLLLink(LLLink *link);

/**
Returns the linked list element that would indicate the end of a linked list.
This element may be 0.  If not, no linked list calls should be made on this
element.  It should only be used for pointer comparison purposes.

\param list The linked list for which to obtain the terminator.

\return A pointer to the terminator element.
 */
// 0x833BC628
inline const LLLink *LinkListGetTerminator(const LinkList *list)
{
    return &list->terminator;
}

/**
Returns the first linked list element in a linked list (the terminator if the
list is empty).

\param list The linked list for which to obtain the first element.

\return A pointer to the first linked list element.
 */
// 0x833BC630
inline LLLink *LinkListGetFirstLLLink(LinkList *list)
{
    return list->terminator.next;
}

/**
Gets the previous element in a linked list, or returns the terminator
element.

\param link The link for which to obtain the previous element.

\return The previous element, or the terminator.

The game never uses this function or LLLinkSetData out of line (the binary has no
copy of either).

 */
inline LLLink *
LLLinkGetPrev(LLLink *link)
{
    return link->prev;
}

/**
Gets the next element in a linked list, or returns the terminator
element.

\param link The link for which to obtain the next element.

\return The next element, or the terminator.
 */
// 0x833BC638
inline LLLink *LLLinkGetNext(LLLink *link)
{
    return link->next;
}

/**
Obtains the general data pointer from a link.  The linked list functions do not
initialize it: the client sets it before using it.

\param link The link for which to obtain the data pointer.

\return The general data pointer.
 */
// 0x833BC640
inline void *LLLinkGetData(LLLink *link)
{
    return link->data;
}

/**
Sets the general data pointer for a link.

\param link The link for which to set the data pointer
\param data The value to set the pointer to
 */
inline void
LLLinkSetData(LLLink *link, void *data)
{
    link->data = data;
}

} // namespace rw

#endif // RW_CORE_MEMORY_LINKEDLIST_H
