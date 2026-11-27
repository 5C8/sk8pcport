// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A general linked list implementation.

/*************************************************************************************************************
 Includes
 */
#include "rw/core/memory/linkedlist.h"

#include <string.h>

namespace rw
{

/*************************************************************************************************************
 External Functions
 */

/**
  \brief Clears memory set aside for a linked list, so the other linked list functions can be used
  on it: the list is empty, its terminator linked to itself.
  \param list  The memory to use as a linked list.
*/
// 0x833BC690
#line 69
void
LinkListInitialize(LinkList *list)
{
    // The terminator is embedded in the linked list structure, which saves a second allocation.
    list->terminator.next = &list->terminator;
    list->terminator.prev = &list->terminator;
}

/**
  \brief Initializes memory to be an empty linked list element. Call it before adding a link to a
  linked list.
  \param link  The memory to initialize as a link.
*/
// 0x833BC6A0
#line 88
void
LLLinkInitialize(LLLink *link)
{
    // Debug build: every field holds a recognizable value until the link is added to a list.
    link->next = (LLLink *)0xbadbeef;
    link->prev = (LLLink *)0xbadbeef;
    link->data = (void *)0xbadbeef;
}

/**
  \brief Adds a link to the end of a linked list. Each link must be on one linked list only.
  \param list  The linked list to add the link to.
  \param link  The link to add.
*/
// 0x833BC6B8
#line 119
void
LinkListAddLLLink(LinkList *list, LLLink *link)
{
    link->prev = list->terminator.prev;
    link->prev->next = link;
    list->terminator.prev = link;
    link->next = &list->terminator;
}

/**
  \brief Removes a link from its linked list.
  \param link  The link to remove.
*/
// 0x833BC6D0
#line 137
void
LinkListRemoveLLLink(LLLink *link)
{
    // Hook up either side of the doubly-linked list.
    link->prev->next = link->next;
    link->next->prev = link->prev;

    // Debug build: clear the link to a recognizable value. (Through void *, as in the reference,
    // the compiler keeps this a memset call, as the binary has it, instead of three stores.)
    memset((void *)link, 0xCD, sizeof(LLLink));
}

} // namespace rw
