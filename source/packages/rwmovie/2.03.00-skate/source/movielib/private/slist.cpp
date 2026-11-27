// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::SList: a singly linked list of fixed-size elements (the EAStruct list of the rwmovie private containers).
/// Each node is one allocation: the SNode followed by a copy of the element.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines, functions on the lines of Skate 2's copy, rwmovie 3.01.01, where the gaps allow).

#include "rwmovie/private/slist.h"
#include <new>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"
#include "rwmovie/private/isorter.h"

namespace rw {

/**
  \brief Creates an empty list.
  \param allocator  The allocator of the nodes.
  \param dataSize   The element size in bytes.
  \param dataAlign  The element alignment.
*/
// 0x839D5D30
SList::SList(EA::Allocator::ICoreAllocator *allocator, unsigned int dataSize, unsigned int dataAlign)
{
    mHead = NULL;
    mTail = NULL;
    mLength = 0;
    mAllocator = allocator;
    mElementSize = dataSize;
    mUserAlignment = dataAlign;
}


/// \brief Creates an empty list with no allocator or element size yet (SetAllocator, SetElementSize).
// 0x839D7C60
SList::SList()
{
    mHead = NULL;
    mTail = NULL;
    mLength = 0;
    mAllocator = NULL;
    mElementSize = 0;
    mUserAlignment = 0;
}

#line 133
/// \brief Destroys the list and frees its nodes (the elements are not destroyed).
// 0x839D7C90
SList::~SList()
{
    Clear(NULL);
}

/**
  \brief Returns the node at an index: walks from the head (the tail is returned directly).
  \param nodeNum  The index.
  \return         The node, or NULL when the index is past the end.
*/
// 0x839D5DC8
IListNode *SList::GetNode(const unsigned int nodeNum) const
{
    if (nodeNum >= mLength)
    {
        return NULL;
    }

    // The tail needs no walk.
    if (nodeNum == mLength - 1)
    {
        return mTail;
    }

    SNode *node = mHead;
    unsigned int count = nodeNum;
    while ((count > 0) && (node != NULL))
    {
        --count;
        node = static_cast<SNode *>(node->GetNext());
    }

    // Fewer nodes than mLength says: the links are broken.

    EA_ASSERT_MSG(node != NULL, "EAStruct: SList linkage error in GetNode().\n");
    return node;
}

#line 183
/**
  \brief Finds the first node whose element matches an item.
  \param item  The element to look for.
  \param comp  Compares the item with each element (EQUAL is a match); NULL compares the bytes.
  \return      The node, or NULL when no element matches.
*/
// 0x839D5EA8
IListNode *SList::FindNode(const void *item, IComparator *comp) const
{
    SNode *node;
    for (node = mHead; node != NULL; node = static_cast<SNode *>(node->GetNext()))
    {
        const void *dataPtr = node->GetDataPtr();

        if (comp != NULL)
        {
            if (comp->Compare(item, dataPtr) == EQUAL)
            {
                break;
            }
        }
        else
        {
            const unsigned char *itemBytes = static_cast<const unsigned char *>(item);
            const unsigned char *dataPtrBytes = static_cast<const unsigned char *>(dataPtr);
            bool match = true;

            // Binary bug, kept: neither pointer advances, so only the first byte of the element is compared
            // (mElementSize times).
            for (unsigned int size = mElementSize; (size > 0) && match; --size)
            {
                match = (*dataPtrBytes == *itemBytes);
            }

            if (match)
            {
                break;
            }
        }
    }

    // NULL when the walk ended without a match.
    return node;
}

#line 254
/**
  \brief Returns the node before a node of this list.
  \param node  A node of this list.
  \return      The previous node, or NULL for the head (or an empty list).
*/
// 0x839D5F88
IListNode *SList::GetPrev(const IListNode *node) const
{
    EA_ASSERT_MSG(node != NULL, "EAStruct: NULL node passed to SList::GetPrev().\n");

    if ((node == mHead) || (mLength == 0))
    {
        return NULL;
    }

    SNode *prev = mHead;
    while ((prev != NULL) && (prev->GetNext() != node))
    {
        prev = static_cast<SNode *>(prev->GetNext());
    }



    EA_ASSERT_MSG(prev != NULL, "EAStruct: Attempt to find predecessor of SList node from another list instance.\n");
    return prev;
}





/**
  \brief Tells whether a node belongs to this list.
  \param node  The node.
  \return      True when the node is one of this list's.
*/
// 0x839D6098
bool SList::IsMember(IListNode *node) const
{
    EA_ASSERT_MSG(node != NULL, "EAStruct: NULL argument to SList::IsMember.\n");

    if (mLength == 0)
    {
        return false;
    }

    bool found = false;
    IListNode *listNode = mHead;
    while (!found && (listNode != NULL))
    {
        if (node == listNode)
        {
            found = true;
        }
        listNode = listNode->GetNext();
    }

    return found;
}

#line 328
/**
  \brief Adds a copy of an item at the end of the list.
  \param item    The element.
  \param cloner  Copies the element, or NULL to copy its bytes.
  \return        0, or -1 when the node could not be allocated or filled.
*/
// 0x839D81C8
int SList::Append(const void *item, ICloner *cloner)
{
    SNode *node = LoadNewNode(item, cloner);
    if (node == NULL)
    {
        return -1;
    }
    if (mTail == NULL)
    {
        // The first node: the list must be empty.



        EA_ASSERT_MSG((mHead == NULL) && (mLength == 0), "EAStruct: Bookkeeping error detected in SList::Append.\n");
        mHead = node;
    }
    else
    {
        mTail->SetNext(node);
    }

    mTail = node;
    mLength++;
    return EA::SUCCESS;
}

#line 377
/**
  \brief Adds a copy of an item at the start of the list.
  \param item    The element.
  \param cloner  Copies the element, or NULL to copy its bytes.
  \return        0, or -1 when the node could not be allocated or filled.
*/
// 0x839D82A8
int SList::Prepend(const void *item, ICloner *cloner)
{
    SNode *node = LoadNewNode(item, cloner);
    if (node == NULL)
    {
        return -1;
    }
    if (mHead == NULL)
    {
        // The first node: the list must be empty.



        EA_ASSERT_MSG((mTail == NULL) && (mLength == 0), "EAStruct: Bookkeeping error detected in SList::Prepend.\n");
        mTail = node;
    }
    else
    {
        node->SetNext(mHead);
    }

    mHead = node;
    mLength++;
    return EA::SUCCESS;
}

#line 440
/**
  \brief Adds copies of all the elements of another list at the end of this one.
  \param sublist  The list to copy.
  \param cloner   Copies each element, or NULL to copy its bytes.
  \return         0, or -1 for a NULL list or when a node could not be allocated or filled (the elements copied
                  so far stay appended).
*/
// 0x839D6168
int SList::Append(const IList *sublist, ICloner *cloner)
{
    if (sublist == NULL)
    {
        return -1;
    }

    // The sublist's element size is read from this list as well, so this check never fails.
    unsigned int dataSize = mElementSize;
    unsigned int otherSize = mElementSize;

    EA_ASSERT_MSG(otherSize <= dataSize, "EAStruct: Cannot append a list containing larger items.\n");
    if (otherSize > dataSize)
    {
        return -1;
    }

    if (sublist->GetLength() >= 1)
    {
        IListNode *node = sublist->GetHead();
        while (node != NULL)
        {
            // Binary bug, kept: the node memory is used without constructing the SNode (its vtable is read
            // from the fresh allocation); LoadNewNode constructs it.
            SNode *newNode = static_cast<SNode *>(mAllocator->Alloc(dataSize + sizeof(SNode), "SNode", EA::Allocator::MEM_TEMP, 4, 0));
            if (newNode == NULL)
            {
                return -1;
            }

            if (newNode->SetData(node->GetDataPtr(), dataSize, cloner) == -1)
            {
                mAllocator->Free(newNode, 0);
                return -1;
            }

            if (mLength == 0)
            {
                mHead = newNode;
            }
            else
            {
#line 504
                EA_ASSERT_MSG(mTail != NULL, "EAStruct: Logic error in SList::Append(sublist).\n");
                mTail->SetNext(newNode);
            }

            mTail = newNode;
            mLength++;
            node = node->GetNext();
        }
    }

    return EA::SUCCESS;
}

#line 545
/**
  \brief Adds copies of all the elements of another list at the start of this one, in their order.
  \param sublist  The list to copy.
  \param cloner   Copies each element, or NULL to copy its bytes.
  \return         0, or -1 for a NULL list or when a node could not be allocated or filled.
*/
// 0x839D6378
int SList::Prepend(const IList *sublist, ICloner *cloner)
{
    if (sublist == NULL)
    {
        return -1;
    }

    // The sublist's element size is read from this list as well, so this check never fails.
    unsigned int dataSize = mElementSize;
    unsigned int otherSize = mElementSize;

    EA_ASSERT_MSG(otherSize <= dataSize, "EAStruct: Cannot prepend a list containing larger items.\n");
    if (otherSize > dataSize)
    {
        return -1;
    }

    if (sublist->GetLength() >= 1)
    {
        SNode *prev = NULL;
        SNode *oldHead = mHead;

        for (IListNode *node = sublist->GetHead(); node != NULL; node = node->GetNext())
        {
            // Binary bug, kept: the node memory is used without constructing the SNode.
            SNode *newNode = static_cast<SNode *>(mAllocator->Alloc(dataSize + sizeof(SNode), "SNode", EA::Allocator::MEM_TEMP, 4, 0));
            if (newNode == NULL)
            {
                return -1;
            }

            if (newNode->SetData(node->GetDataPtr(), dataSize, cloner) == -1)
            {
                mAllocator->Free(newNode, 0);
                return -1;
            }

            // Each copy goes before the old head, after the previous copy.
            newNode->SetNext(oldHead);
            if (mHead == NULL)
            {
                mHead = newNode;
            }
            else if (prev == NULL)
            {
                // The first copy becomes the new head.
                mHead = newNode;
            }
            else
            {
                prev->SetNext(newNode);
            }

            prev = newNode;
            mLength++;
        }

        if (mTail == NULL)
        {
            mTail = prev;
        }
    }

    return EA::SUCCESS;
}

#line 647
/**
  \brief Inserts a copy of an item before a node of this list.
  \param item      The element.
  \param beforeMe  A node of this list.
  \param cloner    Copies the element, or NULL to copy its bytes.
  \return          0, or -1 when the node is not in this list.
*/
// 0x839D8388
int SList::InsertBefore(const void *item, IListNode *beforeMe, ICloner *cloner)
{
    // The new node is not checked: a failed allocation is not caught here.
    SNode *newNode = LoadNewNode(item, cloner);


    EA_ASSERT_MSG(mHead != NULL, "EAStruct: InsertBefore cannot operate on an empty SList.\n");

    if (beforeMe != mHead)
    {
        SNode *prev = static_cast<SNode *>(GetPrev(beforeMe));
        if (prev == NULL)
        {
            // No predecessor: only the head may have none (mHead is read again after GetPrev).
            if (beforeMe != mHead)
            {
#line 678
                EA_ASSERT_MSG(beforeMe == mHead, "EAStruct: No predecessor found in SList::InsertBefore.\n");
                return -1;
            }
        }
        else
        {
            newNode->SetNext(prev->GetNext());
            prev->SetNext(newNode);
            mLength++;
            return EA::SUCCESS;
        }
    }

    newNode->SetNext(mHead);
    mHead = newNode;
    mLength++;
    return EA::SUCCESS;
}

#line 714
/**
  \brief Inserts a copy of an item after a node of this list.
  \param item     The element.
  \param afterMe  A node of this list.
  \param cloner   Copies the element, or NULL to copy its bytes.
  \return         0.
*/
// 0x839D84E8
int SList::InsertAfter(const void *item, IListNode *afterMe, ICloner *cloner)
{
    SNode *newNode = LoadNewNode(item, cloner);



    EA_ASSERT_MSG(IsMember(afterMe), "EAStruct: Attempt to InsertAfter a node not owned by this SList.\n");

    // Binary bug, kept: mTail is not moved when inserting after the tail.
    newNode->SetNext(afterMe->GetNext());
    afterMe->SetNext(newNode);
    mLength++;
    return EA::SUCCESS;
}

#line 751
/**
  \brief Inserts copies of all the elements of another list before a node of this list.
  \param sublist   The list to copy.
  \param beforeMe  A node of this list.
  \param cloner    Copies each element, or NULL to copy its bytes.
  \return          0, or -1 when the node is not in this list.
*/
// 0x839D6580
int SList::InsertBefore(const IList *sublist, IListNode *beforeMe, ICloner *cloner)
{
    EA_ASSERT_MSG(sublist != NULL, "EAStruct: NULL sublist passed to SList::InsertBefore().\n");

    if (sublist->GetLength() < 1)
    {
        return EA::SUCCESS;
    }
    // The sublist's element size is read from this list as well, so this check never fails.
    unsigned int dataSize = mElementSize;
    unsigned int otherSize = mElementSize;
    if (otherSize > dataSize)
    {
        EA_ASSERT_MSG(otherSize <= dataSize, "EAStruct: Cannot insert a list containing larger items.\n");
    }

    SNode *prev = static_cast<SNode *>(GetPrev(beforeMe));
    if ((prev == NULL) && (beforeMe != mHead))
    {
#line 789
        EA_ASSERT_MSG(beforeMe == mHead, "EAStruct: No predecessor found in SList::InsertBefore.\n");
        return -1;
    }

    // Copy the sublist into a chain of new nodes (allocation and copy failures are not checked here).
    SNode *dupeHead = NULL;
    SNode *dupeTail = NULL;
    for (IListNode *node = sublist->GetHead(); node != NULL; node = node->GetNext())
    {
        SNode *newNode = static_cast<SNode *>(mAllocator->Alloc(dataSize + sizeof(SNode), "SNode", EA::Allocator::MEM_TEMP, 4, 0));
        newNode->SetData(node->GetDataPtr(), dataSize, cloner);

        if (dupeHead == NULL)
        {
            dupeHead = newNode;
        }
        else
        {






            EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::InsertBefore(sublist).\n");
            dupeTail->SetNext(newNode);
        }
        dupeTail = newNode;
    }

    // Link the chain in.
    if (prev == NULL)
    {



        EA_ASSERT_MSG(beforeMe == mHead, "EAStruct: Logic error in SList::InsertBefore(sublist).\n");
        EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::InsertBefore(sublist).\n");
        dupeTail->SetNext(mHead);
        mHead = dupeHead;
    }
    else
    {
        EA_ASSERT_MSG(beforeMe == prev->GetNext(), "EAStruct: Logic error in SList::InsertBefore(sublist).\n");
        EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::InsertBefore(sublist).\n");
        dupeTail->SetNext(prev->GetNext());
        prev->SetNext(dupeHead);
    }

    mLength += sublist->GetLength();
    return EA::SUCCESS;
}

#line 863
/**
  \brief Inserts copies of all the elements of another list after a node of this list.
  \param sublist  The list to copy.
  \param afterMe  A node of this list.
  \param cloner   Copies each element, or NULL to copy its bytes.
  \return         0.
*/
// 0x839D6998
int SList::InsertAfter(const IList *sublist, IListNode *afterMe, ICloner *cloner)
{
    EA_ASSERT_MSG(sublist != NULL, "EAStruct: NULL sublist passed to SList::InsertAfter().\n");

    if (sublist->GetLength() >= 1)
    {
        // The sublist's element size is read from this list as well, so this check never fails.
        unsigned int dataSize = mElementSize;
        unsigned int otherSize = mElementSize;


        if (otherSize > dataSize)
        {
            EA_ASSERT_MSG(otherSize <= dataSize, "EAStruct: Cannot insert a list containing larger items.\n");
        }

#line 894
        EA_ASSERT_MSG(IsMember(afterMe), "EAStruct: Attempt to insert sublist after a node that is not a member of this SList.\n");

        // Copy the sublist into a chain of new nodes (allocation and copy failures are not checked here).
        SNode *dupeHead = NULL;
        SNode *dupeTail = NULL;
        for (IListNode *node = sublist->GetHead(); node != NULL; node = node->GetNext())
        {
            SNode *newNode = static_cast<SNode *>(mAllocator->Alloc(dataSize + sizeof(SNode), "SNode", EA::Allocator::MEM_TEMP, 4, 0));
            newNode->SetData(node->GetDataPtr(), dataSize, cloner);

            if (dupeHead == NULL)
            {
                dupeHead = newNode;
            }
            else
            {





                EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::InsertAfter(sublist).\n");
                dupeTail->SetNext(newNode);
            }
            dupeTail = newNode;
        }

        // Link the chain in.



        EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::InsertAfter(sublist).\n");
        dupeTail->SetNext(afterMe->GetNext());
        afterMe->SetNext(dupeHead);

        if (mTail == afterMe)
        {
            mTail = dupeTail;
        }

        mLength += sublist->GetLength();
    }

    return EA::SUCCESS;
}

#line 956
/**
  \brief Inserts a copy of an item at an index (0 = head, the length = after the tail).
  \param item      The element.
  \param position  The index the new element gets.
  \param cloner    Copies the element, or NULL to copy its bytes.
  \return          0, or -1 when the index is past the end.
*/
// 0x839D85C8
int SList::InsertAt(const void *item, const unsigned int position, ICloner *cloner)
{
    if (position > mLength)
    {
        return -1;
    }

    SNode *newNode = LoadNewNode(item, cloner);

    if (position == 0)
    {
        newNode->SetNext(mHead);
        mHead = newNode;
    }
    else if (position == mLength)
    {




        EA_ASSERT_MSG(mTail != NULL, "EAStruct: Logic error in SList::InsertAt(item).\n");
        mTail->SetNext(newNode);
        mTail = newNode;
    }
    else
    {
        IListNode *prev = GetNode(position - 1);


        EA_ASSERT_MSG(prev != NULL, "EAStruct: GetNode failed in InsertAt.\n");
        newNode->SetNext(prev->GetNext());
        prev->SetNext(newNode);
    }

    mLength++;
    return EA::SUCCESS;
}

#line 1023
/**
  \brief Inserts copies of all the elements of another list at an index (0 = head, the length = after the tail).
  \param sublist   The list to copy.
  \param position  The index the first copied element gets.
  \param cloner    Copies each element, or NULL to copy its bytes.
  \return          0, or -1 when the index is past the end.
*/
// 0x839D6CA8
int SList::InsertAt(const IList *sublist, const unsigned int position, ICloner *cloner)
{
    EA_ASSERT_MSG(sublist != NULL, "EAStruct: NULL sublist passed to SList::InsertAt().\n");

    if (position > mLength)
    {
        return -1;
    }

    if (sublist->GetLength() >= 1)
    {
        // The sublist's element size is read from this list as well, so this check never fails.
        unsigned int dataSize = mElementSize;
        unsigned int otherSize = mElementSize;



        if (otherSize > dataSize)
        {
            EA_ASSERT_MSG(otherSize <= dataSize, "EAStruct: Cannot insert a list containing larger items.\n");
        }

        // Copy the sublist into a chain of new nodes (allocation and copy failures are not checked here).
        SNode *dupeHead = NULL;
        SNode *dupeTail = NULL;
        for (IListNode *node = sublist->GetHead(); node != NULL; node = node->GetNext())
        {
            SNode *newNode = static_cast<SNode *>(mAllocator->Alloc(dataSize + sizeof(SNode), "SNode", EA::Allocator::MEM_TEMP, 4, 0));
            newNode->SetData(node->GetDataPtr(), dataSize, cloner);

            if (dupeHead == NULL)
            {
                dupeHead = newNode;
            }
            else
            {
#line 1078
                EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::InsertAt(sublist).\n");
                dupeTail->SetNext(newNode);
            }
            dupeTail = newNode;
        }

        // Link the chain in.
        if (position == 0)
        {




            EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::InsertAt(sublist).\n");
            dupeTail->SetNext(mHead);
            mHead = dupeHead;
        }
        else if (position == mLength)
        {

            EA_ASSERT_MSG(mTail != NULL, "EAStruct: Logic error in SList::InsertAt(sublist).\n");
            mTail->SetNext(dupeHead);
            mTail = dupeTail;
        }
        else
        {
            IListNode *prev = GetNode(position - 1);




            EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::InsertAt(sublist).\n");
            dupeTail->SetNext(prev->GetNext());
            prev->SetNext(dupeHead);
        }

        mLength += sublist->GetLength();
    }

    return EA::SUCCESS;
}

#line 1136
/**
  \brief Inserts a copy of an item before the first element the comparator orders after it.
  \param item    The element.
  \param comp    Compares the item with each element (LESS: the item goes before it).
  \param cloner  Copies the element, or NULL to copy its bytes.
  \return        0.
*/
// 0x839D8768
int SList::InsertSorted(const void *item, IComparator *comp, ICloner *cloner)
{
    SNode *newNode = LoadNewNode(item, cloner);

    if (mLength == 0)
    {
        mTail = newNode;
        mHead = newNode;
        mLength = 1;
        return EA::SUCCESS;
    }

    // Find the first element the item is less than.
    SNode *node = mHead;
    SNode *prev = NULL;
    bool found = false;
    while ((node != NULL) && !found)
    {
        if (comp->Compare(item, node->GetDataPtr()) == LESS)
        {
            found = true;
        }
        else
        {
            prev = node;
            node = static_cast<SNode *>(node->GetNext());
        }
    }

    if (prev == NULL)
    {
        newNode->SetNext(mHead);
        mHead = newNode;
    }
    else if (node == NULL)
    {






        EA_ASSERT_MSG(mTail != NULL, "EAStruct: Logic error in SList::InsertSorted.\n");
        mTail->SetNext(newNode);
        mTail = newNode;
    }
    else
    {
        newNode->SetNext(prev->GetNext());
        prev->SetNext(newNode);
    }

    mLength++;
    return EA::SUCCESS;
}

#line 1214
/**
  \brief Merges copies of the elements of another sorted list into this sorted list (each copy goes before the
         first element the comparator orders after it).
  \param sublist  The sorted list to copy.
  \param comp     Compares a copied element with this list's elements (LESS: the copy goes first).
  \param cloner   Copies each element, or NULL to copy its bytes.
  \return         0.
*/
// 0x839D7060
int SList::Merge(const IList *sublist, IComparator *comp, ICloner *cloner)
{
    EA_ASSERT_MSG(sublist != NULL, "EAStruct: NULL list passed to SList::Merge().\n");

    if (sublist->GetLength() >= 1)
    {
        // The sublist's element size is read from this list as well, so this check never fails.
        unsigned int dataSize = mElementSize;
        unsigned int otherSize = mElementSize;


        if (otherSize > dataSize)
        {
            EA_ASSERT_MSG(otherSize <= dataSize, "EAStruct: Cannot merge a list containing larger items.\n");
        }

        // Copy the sublist into a chain of new nodes (allocation and copy failures are not checked here).
        SNode *dupeHead = NULL;
        SNode *dupeTail = NULL;
        for (IListNode *node = sublist->GetHead(); node != NULL; node = node->GetNext())
        {
            SNode *newNode = static_cast<SNode *>(mAllocator->Alloc(dataSize + sizeof(SNode), "SNode", EA::Allocator::MEM_TEMP, 4, 0));
            newNode->SetData(node->GetDataPtr(), dataSize, cloner);

            if (dupeHead == NULL)
            {
                dupeHead = newNode;
            }
            else
            {
#line 1264
                EA_ASSERT_MSG(dupeTail != NULL, "EAStruct: Logic error in SList::Merge.\n");
                dupeTail->SetNext(newNode);
            }
            dupeTail = newNode;
        }

        // Walk both chains: each copy goes in before the first node it is less than.
        SNode *newNode = dupeHead;
        SNode *node = mHead;
        SNode *prev = NULL;
        while ((newNode != NULL) && (node != NULL))
        {
            if (comp->Compare(newNode->GetDataPtr(), node->GetDataPtr()) == LESS)
            {
                SNode *nextNewNode = static_cast<SNode *>(newNode->GetNext());
                newNode->SetNext(node);
                if (prev == NULL)
                {
                    mHead = newNode;
                }
                else
                {
                    prev->SetNext(newNode);
                }
                prev = newNode;
                newNode = nextNewNode;
            }
            else
            {
                prev = node;
                node = static_cast<SNode *>(node->GetNext());
            }
        }

        if (newNode != NULL)
        {
            // The rest of the copies goes after the old tail.
            mTail = dupeTail;
#line 1315
            EA_ASSERT_MSG(prev != NULL, "EAStruct: Logic error in SList::Merge.\n");
            prev->SetNext(newNode);
        }
        else if (node != NULL)
        {
            EA_ASSERT_MSG(prev != NULL, "EAStruct: Logic error in SList::Merge.\n");
            prev->SetNext(node);
        }

        mLength += sublist->GetLength();
    }

    return EA::SUCCESS;
}

#line 1343
/**
  \brief Removes a node of this list and frees it.
  \param node   A node of this list.
  \param freer  Destroys the node's element first, or NULL.
  \return       0, or -1 for a NULL node or one that is not in this list.
*/
// 0x839D7440
int SList::Remove(IListNode *node, IDestructor *freer)
{
    if (node == NULL)
    {
        return -1;
    }
    SNode *prev = static_cast<SNode *>(GetPrev(node));
    if (prev == NULL)
    {
        // No predecessor: the node must be the head.
        if (node != mHead)
        {





            EA_ASSERT_MSG(node == mHead, "EAStruct: Node to be removed is not a member of this SList.\n");
            return -1;
        }

        mHead = static_cast<SNode *>(node->GetNext());
        if (mHead == NULL)
        {
            mTail = NULL;
        }
    }
    else
    {
        if (node == mTail)
        {
            mTail = prev;
        }
        prev->SetNext(node->GetNext());
    }

    if (freer != NULL)
    {
        freer->Destroy(node->GetDataPtr());
    }

    mLength--;
    mAllocator->Free(node, 0);
    return EA::SUCCESS;
}

#line 1415
/**
  \brief Removes and frees every node whose element matches an item.
  \param item   The element to look for.
  \param comp   Compares the item with each element (EQUAL is a match).
  \param freer  Destroys each removed element first, or NULL.
  \return       0.
*/
// 0x839D7598
int SList::Remove(void *item, IComparator *comp, IDestructor *freer)
{
    SNode *prev = NULL;
    SNode *node = mHead;

    while (node != NULL)
    {
        void *data = node->GetDataPtr();
        if (comp->Compare(item, data) == EQUAL)
        {
            if (freer != NULL)
            {
                freer->Destroy(data);
            }

            if (prev == NULL)
            {
                // The match is the head.





                EA_ASSERT_MSG(node == mHead, "EAStruct: Logic error in Remove().\n");
                mHead = static_cast<SNode *>(node->GetNext());
                if (mTail == node)
                {
                    mTail = mHead;
                }
                mAllocator->Free(node, 0);
                node = mHead;
            }
            else
            {
                prev->SetNext(node->GetNext());
                if (mTail == node)
                {
                    mTail = prev;
                }
                mAllocator->Free(node, 0);
                node = static_cast<SNode *>(prev->GetNext());
            }
            mLength--;
        }
        else
        {
            prev = node;
            node = static_cast<SNode *>(node->GetNext());
        }
    }

    return EA::SUCCESS;
}

#line 1504
/**
  \brief Removes and frees every node.
  \param freer  Destroys each element first, or NULL.
*/
// 0x839D7780
void SList::Clear(IDestructor *freer)
{
    SNode *node = mHead;
    while (node != NULL)
    {
        SNode *next = static_cast<SNode *>(node->GetNext());
        if (freer != NULL)
        {
            freer->Destroy(node->GetDataPtr());
        }
        mAllocator->Free(node, 0);
        node = next;
    }

    mTail = NULL;
    mHead = NULL;
    mLength = 0;
}

#line 1544
/**
  \brief Reverses the order of the nodes.
  \return  0.
*/
// 0x839D7830
int SList::Reverse()
{
    if (mLength > 1)
    {
        IListNode *prev = mHead;





        EA_ASSERT_MSG(prev != NULL, "EAStruct: Logic error in SList::Reverse.\n");
        // Turn every link around, starting from the head.
        IListNode *node = prev->GetNext();
        prev->SetNext(NULL);
        while (node != NULL)
        {
            IListNode *temp = node->GetNext();
            node->SetNext(prev);
            prev = node;
            node = temp;
        }
        SNode *temp2 = mHead;
        mHead = mTail;
        mTail = temp2;
    }

    return EA::SUCCESS;
}

/// The comparator SList::Sort hands the sorter: the sorted array holds node pointers, so it compares the
/// elements of the two nodes with the user's comparator.
class SListSortExtractor : public IComparator
{
    IComparator *userComp;

public:
    // 0x839D7CD8
    SListSortExtractor()
    {
        userComp = NULL;
    }

    // 0x839D7CF0
    virtual Relation Compare(const void *lhs, const void *rhs)
    {
        // The array elements are node pointers.
        const IListNode *lhsNode = *static_cast<IListNode *const *>(lhs);
        const IListNode *rhsNode = *static_cast<IListNode *const *>(rhs);

        EA_ASSERT_MSG(userComp != NULL, "EAStruct: Subcomparator not set in SList::Sort.\n");
        return userComp->Compare(lhsNode->GetDataPtr(), rhsNode->GetDataPtr());
    }

    // 0x839D7930
    void SetComparator(IComparator *comp)
    {
        userComp = comp;
    }

    // 0x839D7938: the implicit destructor (out-of-line copy for the vtable)
};

#line 1628
/**
  \brief Sorts the nodes: the sorter orders an array of the node pointers, then the nodes are relinked in that
         order.
  \param sorter  The sorter.
  \param comp    Compares two elements.
  \return        0, or the sorter's error (the list is left as it was).
*/
// 0x839D7E00
int SList::Sort(ISorter *sorter, IComparator *comp)
{
    EA_ASSERT_MSG(sorter != NULL, "EAStruct: Null sorter passed to SList::Sort().\n");
    EA_ASSERT_MSG(comp != NULL, "EAStruct: Null comparator passed to SList::Sort().\n");

    if (mLength < 2)
    {
        return EA::SUCCESS;
    }

    SListSortExtractor wrapper;
    wrapper.SetComparator(comp);

    SNode **nodeArray = static_cast<SNode **>(mAllocator->Alloc(mLength * sizeof(SNode *), "SList::Sort temp", EA::Allocator::MEM_TEMP, 4, 0));





    EA_ASSERT_MSG(nodeArray != NULL, "EAStruct: Memory allocation failure in SList::Sort().\n");

    unsigned int i = 0;
    SNode *node = mHead;
    while (node != NULL)
    {
        nodeArray[i] = node;
        node = static_cast<SNode *>(node->GetNext());
        i++;
    }

    EA_ASSERT_MSG(i == mLength, "EAStruct: Bookkeeping error detected in SList::Sort().\n");

    int result = sorter->Sort(nodeArray, mLength, sizeof(SNode *), &wrapper);
    if (result == EA::SUCCESS)
    {
        // Relink the nodes in the sorted order.
        node = nodeArray[0];
        mHead = node;
        for (i = 1; i < mLength; i++)
        {
            node->SetNext(nodeArray[i]);
            node = nodeArray[i];
        }
        mTail = nodeArray[mLength - 1];
        mTail->SetNext(NULL);
    }

    mAllocator->Free(nodeArray, 0);
    return result;
}

#line 1712
/**
  \brief Reorders the nodes: the node at index i moves to index table[i].
  \param table  The new index of each node (a permutation of 0 to the length - 1).
  \return       0, or -1 for a list of fewer than 2 nodes or a table with an out-of-range or repeated index.
*/
// 0x839D7948
int SList::Permute(const unsigned int *const table)
{
    EA_ASSERT_MSG(table != NULL, "EAStruct: Null table passed to SList::Permute().\n");

    int result = EA::SUCCESS;

    if (mLength < 2)
    {
        return -1;
    }

    SNode **nodeArray = static_cast<SNode **>(mAllocator->Alloc(mLength * sizeof(SNode *), "SList::Permute temp", EA::Allocator::MEM_TEMP, 4, 0));


    EA_ASSERT_MSG(nodeArray != NULL, "EAStruct: Memory allocation failure in SList::Permute().\n");
    rw::core::stdc::MemFill8(nodeArray, 0, mLength * sizeof(SNode *));

    const unsigned int *newIndex = table;
    SNode *node = mHead;
    while (node != NULL)
    {
        unsigned int j = *newIndex;




        EA_ASSERT_MSG(j < mLength, "EAStruct: Permutation table contains out-of-range values.\n");
        if (j >= mLength)
        {
            result = -1;
            break;
        }

        EA_ASSERT_MSG(nodeArray[j] == NULL, "EAStruct: Permutation table contains duplicate values.\n");
        if (nodeArray[j] != NULL)
        {
            result = -1;
            break;
        }

        nodeArray[j] = node;
        node = static_cast<SNode *>(node->GetNext());
        newIndex++;
    }

    // Relink the nodes in the new order (also after a bad table: the nodes it did not place leave NULL holes).
    node = nodeArray[0];
    mHead = node;
    for (unsigned int i = 1; i < mLength; i++)
    {
        node->SetNext(nodeArray[i]);
        node = nodeArray[i];
    }
    mTail = nodeArray[mLength - 1];
    mTail->SetNext(NULL);

    mAllocator->Free(nodeArray, 0);
    return result;
}

#line 1952
/**
  \brief Allocates a node with room for the element after it and copies an item in.
  \param item    The element.
  \param cloner  Copies the element, or NULL to copy its bytes.
  \return        The node, or NULL when the copy failed (the node is freed). A failed allocation is not caught.
*/
// 0x839D8088
inline SNode *SList::LoadNewNode(const void *item, ICloner *cloner)
{
    SNode *newNode = new (mAllocator->Alloc(mElementSize + sizeof(SNode), "SNode", EA::Allocator::MEM_TEMP, 4, 0)) SNode;

    if (newNode->SetData(item, mElementSize, cloner) == -1)
    {
        // The node is freed without running its destructor.
        mAllocator->Free(newNode, 0);
        return NULL;
    }

    return newNode;
}

} // namespace rw
