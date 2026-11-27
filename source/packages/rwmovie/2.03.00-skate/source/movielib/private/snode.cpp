// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::SNode: the element storage of a singly linked list node (the element follows the node object).
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines, functions on the lines of Skate 2's copy, rwmovie 3.01.01).

#include "rwmovie/private/slist.h"
#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"

namespace rw {

#line 61
/**
  \brief Returns the node's element: the storage right after the node object (LoadNewNode allocates both in one
         block).
  \return  The element.
*/
// 0x839D8930
void *SNode::GetDataPtr() const
{
    EA_ASSERT_MSG(this != NULL, "EAStruct: Attempt to get data from NULL SNode.\n");
    return const_cast<SNode *>(this + 1);
}

#line 86
/**
  \brief Copies an element into the node: through the cloner when there is one, else byte by byte.
  \param item      The element to copy.
  \param dataSize  The element size in bytes.
  \param cloner    Copies the element, or NULL.
  \return          0, or -1 when there is nothing to copy or the cloner fails.
*/
// 0x839D89A8
int SNode::SetData(const void *item, const unsigned int dataSize, ICloner *cloner)
{
    void *dest = GetDataPtr();
    EA_ASSERT_MSG(dest != NULL, "EAStruct: Cannot copy data to a NULL pointer.\n");
    if (item == NULL)
    {
        EA_ASSERT_MSG(item != NULL, "EAStruct: Cannot copy data from a NULL pointer.\n");
        return -1;
    }

    // An empty element: nothing to copy.
    if (dataSize == 0)
    {
        return -1;
    }

    if (cloner != NULL)
    {
        if (cloner->Clone(dest, item, dataSize) == -1)
        {
            return -1;
        }
    }
    else
    {
        rw::core::stdc::MemCopy(dest, item, dataSize);
    }

    return EA::SUCCESS;
}




/**
  \brief Copies the node's element out: through the cloner when there is one, else byte by byte.
  \param item      Receives the element.
  \param dataSize  The element size in bytes.
  \param cloner    Copies the element, or NULL.
  \return          0, or -1 when there is nowhere to copy to or the cloner fails.
*/
// 0x839D8AD0
int SNode::GetData(void *item, const unsigned int dataSize, ICloner *cloner) const
{
    const void *source = GetDataPtr();
    EA_ASSERT_MSG(source != NULL, "EAStruct: Cannot copy data from a NULL pointer.\n");
    if (item == NULL)
    {
        EA_ASSERT_MSG(item != NULL, "EAStruct: Cannot copy data to a NULL pointer.\n");
        return -1;
    }

    // An empty element: nothing to copy.
    if (dataSize == 0)
    {
        return -1;
    }

    if (cloner != NULL)
    {
        if (cloner->Clone(item, source, dataSize) == -1)
        {
            return -1;
        }
    }
    else
    {
        rw::core::stdc::MemCopy(item, source, dataSize);
    }

    return EA::SUCCESS;
}

} // namespace rw
