// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 list node: construction and the node's memory operators.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "MassiveListNode.h"
#include "MassivePlatform.h"

namespace MassiveAdClient3 {

/**
 \brief Creates an unlinked node for pData.
 \param pData  The object the node lists.
*/
// 0x834B0D78
CMassiveListNode::CMassiveListNode(void *pData)
{
    m_pData = pData;
    m_pNext = 0;
    m_pPrev = 0;
}

/**
 \brief Destroys the node; the listed object is not touched.
*/
// 0x834B0D90
CMassiveListNode::~CMassiveListNode()
{
    m_pData = 0;
}

/**
 \brief Allocates an array of nodes through the library's allocation hook.
 \param size  Size in bytes.
 \return      The block.
*/
// 0x834B0DA0
void *CMassiveListNode::operator new[](unsigned int size)
{
    return InternalMalloc(size);
}

/**
 \brief Frees an array of nodes through the library's free hook.
 \param pMemory  The block (may be NULL).
*/
// 0x834B0DB0
void CMassiveListNode::operator delete[](void *pMemory)
{
    if (pMemory)
    {
        InternalFree(pMemory);
    }
}

/**
 \brief Allocates a node through the library's allocation hook.
 \param size  Size in bytes.
 \return      The block.
*/
// 0x834B0DD0
void *CMassiveListNode::operator new(unsigned int size)
{
    return InternalMalloc(size);
}

/**
 \brief Frees a node through the library's free hook.
 \param pMemory  The block (may be NULL).
*/
// 0x834B0DE0
void CMassiveListNode::operator delete(void *pMemory)
{
    if (pMemory)
    {
        InternalFree(pMemory);
    }
}

} // namespace MassiveAdClient3
