// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE intrusive doubly linked list: the out-of-line ICEList members (indexing, traversal, splicing).

#include "icelist.h"

/**
  \brief Finds the element at a position in the list.
  \param ordinal_number  0-based position of the element.
  \return                The element, or EndOfList() when the list is shorter.
*/
// 0x83934308
ICENode *ICEList::GetNode(int ordinal_number)
{
    int node_number = 0;
    ICENode *node;

    for (node = GetHead(); node != EndOfList(); node = node->GetNext())
    {
        if (node_number == ordinal_number)
            break;
        node_number++;
    }

    return node;
}

/**
  \brief Walks the list looking for a node (or counting the elements).
  \param match_node  Node to look for; NULL to count the elements.
  \return            1-based position of match_node, 0 when it is not in the list; with match_node NULL,
                     the number of elements.
*/
// 0x83934338
int ICEList::TraverseICEList(ICENode *match_node)
{
    int node_number = 0;

    for (ICENode *node = GetHead(); node != EndOfList(); node = node->GetNext())
    {
        if (node == match_node)
            return node_number + 1;
        node_number++;
    }

    // Not found: 0 when looking for a node, the element count when counting.
    if (match_node)
        return 0;
    return node_number;
}

/**
  \brief Moves all elements of another list to the end of this list, leaving that list empty.
  \param list  The list whose elements are appended.
*/
// 0x83934378
void ICEList::AddTail(ICEList *list)
{
    ICENode *list_head = list->GetHead();
    ICENode *list_tail = list->GetTail();

    if (list_head != list->EndOfList())
    {
        ICENode *old_tail = GetTail();

        list_tail->Next = &HeadNode;
        list_head->Prev = old_tail;
        old_tail->Next = list_head;
        HeadNode.Prev = list_tail;
        list->InitList();
    }
}

/**
  \brief Moves all elements of another list to the front of this list, leaving that list empty.
  \param list  The list whose elements are prepended.
*/
// 0x839343A8
void ICEList::AddHead(ICEList *list)
{
    ICENode *list_head = list->GetHead();
    ICENode *list_tail = list->GetTail();

    if (list_head != list->EndOfList())
    {
        ICENode *old_head = GetHead();

        list_head->Prev = &HeadNode;
        list_tail->Next = old_head;
        old_head->Prev = list_tail;
        HeadNode.Next = list_head;
        list->InitList();
    }
}
