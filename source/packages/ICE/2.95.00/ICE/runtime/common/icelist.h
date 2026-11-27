// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE intrusive doubly linked lists (ICENode/ICEList and the typed ICETNode/ICETList wrappers), and the
/// allocation hooks the game supplies to the ICE runtime.

#ifndef ICE_RUNTIME_COMMON_ICELIST_H
#define ICE_RUNTIME_COMMON_ICELIST_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

// Allocation hooks the game provides for the ICE runtime (defined in sk8\code\scene\sys\scenecamera.cpp):
// the class operator new/delete of the ICE classes allocate and free through them.
void *UserICEAlloc(unsigned int size, const char *debug_name);

void UserICEFree(void *ptr);

} // namespace Sk8

/// Link of an intrusive circular doubly linked list (ICEList). A class is kept in a list by deriving
/// from it, normally through ICETNode<T>.
class ICENode
{
public:
    ICENode *Next;
    ICENode *Prev;

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICENode()
    {
    }

    ~ICENode()
    {
    }

    ICENode *GetNext()
    {
        return Next;
    }

    ICENode *GetPrev()
    {
        return Prev;
    }

    // Unlinks this node from its list (its own links are left as they are).
    ICENode *Remove()
    {
        ICENode *next_node = Next;
        ICENode *prev_node = Prev;
        prev_node->Next = next_node;
        next_node->Prev = prev_node;
        return this;
    }

    // Links this node in right after insert_point.
    ICENode *AddAfter(ICENode *insert_point)
    {
        ICENode *new_prev = insert_point;
        ICENode *new_next = insert_point->Next;
        new_prev->Next = this;
        new_next->Prev = this;
        Prev = new_prev;
        Next = new_next;
        return this;
    }

    // Links this node in right before insert_point.
    ICENode *AddBefore(ICENode *insert_point)
    {
        ICENode *new_prev = insert_point->Prev;
        ICENode *new_next = insert_point;
        new_prev->Next = this;
        new_next->Prev = this;
        Prev = new_prev;
        Next = new_next;
        return this;
    }
};

/// Typed list link: an ICENode whose accessors return the element type T (T derives from ICETNode<T>
/// to be kept in an ICETList<T>).
template <typename T>
class ICETNode : public ICENode
{
public:
    // 0x82A70CE8: ICETNode<ICEChannelHandler>
    ICETNode()
    {
    }

    // 0x82A70CF0: ICETNode<ICEChannelHandler>
    ~ICETNode()
    {
    }

    // 0x83936EC8: ICETNode<ICETakeData>
    T *GetNext()
    {
        return (T *)ICENode::GetNext();
    }

    T *GetPrev()
    {
        return (T *)ICENode::GetPrev();
    }

    // 0x83936ED0: ICETNode<ICETakeData>
    T *Remove()
    {
        return (T *)ICENode::Remove();
    }

    T *AddAfter(T *insert_point)
    {
        return (T *)ICENode::AddAfter(insert_point);
    }

    T *AddBefore(T *insert_point)
    {
        return (T *)ICENode::AddBefore(insert_point);
    }
};

/// Intrusive circular doubly linked list of ICENodes. HeadNode is the sentinel: an empty list's head
/// node links to itself, and EndOfList() is the position past the last element.
class ICEList
{
    ICENode HeadNode;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEList()
    {
        HeadNode.Next = &HeadNode;
        HeadNode.Prev = &HeadNode;
    }

    void InitList()
    {
        HeadNode.Next = &HeadNode;
        HeadNode.Prev = &HeadNode;
    }

    int IsEmpty()
    {
        return HeadNode.GetNext() == &HeadNode;
    }

    ICENode *EndOfList()
    {
        return &HeadNode;
    }

    ICENode *GetHead()
    {
        return HeadNode.GetNext();
    }

    ICENode *GetTail()
    {
        return HeadNode.GetPrev();
    }

    // The next/previous element, wrapping from the last element to the first (and back).
    ICENode *GetNextCircular(ICENode *node)
    {
        node = node->GetNext();
        if (node == EndOfList())
            node = GetHead();
        return node;
    }

    ICENode *GetPrevCircular(ICENode *node)
    {
        node = node->GetPrev();
        if (node == EndOfList())
            node = GetTail();
        return node;
    }

    // Moves all elements of list to the front of this list.
    void AddHead(ICEList *list);

    ICENode *AddHead(ICENode *node)
    {
        return node->AddAfter(&HeadNode);
    }

    // Moves all elements of list to the end of this list.
    void AddTail(ICEList *list);

    ICENode *AddTail(ICENode *node)
    {
        return node->AddBefore(&HeadNode);
    }

    ICENode *AddBefore(ICENode *insert_point, ICENode *node)
    {
        return node->AddBefore(insert_point);
    }

    ICENode *AddAfter(ICENode *insert_point, ICENode *node)
    {
        return node->AddAfter(insert_point);
    }

    ICENode *Remove(ICENode *node)
    {
        return node->Remove();
    }

    // Unlink and return the first/last element (the list must not be empty).
    ICENode *RemoveHead()
    {
        return GetHead()->Remove();
    }

    ICENode *RemoveTail()
    {
        return GetTail()->Remove();
    }

    // The element at a 0-based position, or EndOfList() past the end.
    ICENode *GetNode(int ordinal_number);

    // 0-based position of node, or -1 when it is not in the list.
    int GetNodeNumber(ICENode *node)
    {
        return TraverseICEList(node) - 1;
    }

    int IsInList(ICENode *node)
    {
        return TraverseICEList(node);
    }

    int CountElements()
    {
        return TraverseICEList(0);
    }

private:
    // 1-based position of match_node (0 when not found); with match_node NULL, the element count.
    int TraverseICEList(ICENode *match_node);
};

/// Typed intrusive list of T elements (T derives from ICETNode<T>) whose accessors return T pointers.
/// The list owns its elements: destroying it deletes the ones still in it.
template <typename T>
class ICETList : public ICEList
{
public:
    // 0x8393B0B8: ICETList<ICETakeData>
    ~ICETList()
    {
        while (!IsEmpty())
            delete RemoveHead();
    }

    void DeleteAllElements()
    {
        while (!IsEmpty())
            delete RemoveHead();
    }

    // 0x83936EE8: ICETList<ICETakeData>
    T *EndOfList()
    {
        return (T *)ICEList::EndOfList();
    }

    // 0x83936EF0: ICETList<ICETakeData>
    T *GetHead()
    {
        return (T *)ICEList::GetHead();
    }

    T *GetTail()
    {
        return (T *)ICEList::GetTail();
    }

    // 0x839370D8: ICETList<ICEChannelHandler>
    T *GetNextCircular(ICENode *node)
    {
        return (T *)ICEList::GetNextCircular(node);
    }

    // 0x83937100: ICETList<ICEChannelHandler>
    T *GetPrevCircular(ICENode *node)
    {
        return (T *)ICEList::GetPrevCircular(node);
    }

    void AddHead(ICEList *list)
    {
        ICEList::AddHead(list);
    }

    // 0x83936EF8: ICETList<ICETakeData>
    T *AddHead(ICENode *node)
    {
        return (T *)ICEList::AddHead(node);
    }

    void AddTail(ICEList *list)
    {
        ICEList::AddTail(list);
    }

    // 0x83936F18: ICETList<ICETakeData>
    T *AddTail(ICENode *node)
    {
        return (T *)ICEList::AddTail(node);
    }

    T *AddBefore(ICENode *insert_point, ICENode *node)
    {
        return (T *)ICEList::AddBefore(insert_point, node);
    }

    // 0x83936F38: ICETList<ICETakeData>
    T *AddAfter(ICENode *insert_point, ICENode *node)
    {
        return (T *)ICEList::AddAfter(insert_point, node);
    }

    // 0x83936F58: ICETList<ICETakeData>
    T *Remove(ICENode *node)
    {
        return (T *)ICEList::Remove(node);
    }

    // 0x83936F70: ICETList<ICETakeData>
    T *RemoveHead()
    {
        return (T *)ICEList::RemoveHead();
    }

    // 0x83936F88: ICETList<ICETakeData>
    T *RemoveTail()
    {
        return (T *)ICEList::RemoveTail();
    }

    // 0x83936FA0: ICETList<ICETakeData> (the binary has ICEList::GetNode inlined into it by LTCG)
    T *GetNode(int ordinal_number)
    {
        return (T *)ICEList::GetNode(ordinal_number);
    }
};

#endif // ICE_RUNTIME_COMMON_ICELIST_H
