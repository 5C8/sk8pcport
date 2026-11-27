// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MetaBuilder: builds the elements of a Meta in one memory block. GetNextElementHeader hands out the
/// next element of the block, Finish links them all into the Meta.
///
/// The asserts pass __LINE__: the functions sit on their lines of the original source (the PDB's), so
/// the line numbers are the ones the game passes.

#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/graphics/imageoperate/detail/meta_inl.h"
#include "rw/graphics/imageoperate/detail/metabuilder.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/meta.h"

namespace rw {
namespace graphics {
namespace imageoperate {








/**
  \brief Starts a builder on a memory block (allocated here when memoryBlock is NULL).
  \param meta       The container the elements go to.
  \param totalSize  The size of all the elements.
*/
// 0x83470948
MetaBuilder::MetaBuilder(Meta *meta, unsigned int totalSize, void *memoryBlock)
: mMeta(meta), mCurrent(NULL), mHead(NULL), mSizeLeft(totalSize)
{
    // The container and a block of at least one element.
    rwASSERTM(meta != 0, ("Must provide a valid Meta container"));
    rwASSERTM(totalSize >= sizeof(Meta::Element), ("Initial size is not big enough to hold a single element"));

    if (memoryBlock == NULL)
    {
        rw::ResourceDescriptor resDesc(totalSize, 4);
        rw::Resource res = Manager::GetAllocator()->Allocate(resDesc, "imageoperate");
        memoryBlock = res.GetMemoryResource();
    }

    mHead = static_cast<Meta::Element *>(memoryBlock);
    // The block could not be allocated.

    rwASSERTM(mHead != 0, ("Failed to allocate memory block"));
}


/// \brief Destroys the builder: Finish must have been called.
// 0x83449218
MetaBuilder::~MetaBuilder()
{
    // Finish clears mHead.
    rwASSERTM(mHead == 0, ("You must call MetaBuilder::Finish() before the MetaBuilder destructor is called"));
}


/**
  \brief Takes the next element of the block: a cleared element header whose mNext points elementSize bytes
         on (where the following one starts). The first element owns the block (MUSTFREE).
  \param elementSize  The size of the element, header and value.
  \return             The element header.
*/
// 0x83449290
Meta::Element *MetaBuilder::GetNextElementHeader(unsigned int elementSize)
{
    // After Finish there is no block.

    rwASSERTM(mHead != 0, ("Cannot call GetNextElementHeader() after Finish()"));
    rwASSERTM(mSizeLeft >= elementSize, ("Requesting more memory than the MetaBuilder has available"));
    mSizeLeft -= elementSize;

    if (mCurrent == NULL)
    {
        // The first element: freeing it frees the block.
        mCurrent = mHead;
        *mCurrent = Meta::Element();
        mCurrent->TurnFlagOn(Meta::Element::MUSTFREE);
    }
    else
    {


        rwASSERT(mCurrent->mNext != NULL);
        mCurrent = mCurrent->mNext;
        *mCurrent = Meta::Element();
        mCurrent->TurnFlagOff(Meta::Element::MUSTFREE);
    }
    mCurrent->mNext = reinterpret_cast<Meta::Element *>(reinterpret_cast<uint8_t *>(mCurrent) + elementSize);
    return mCurrent;
}

/// \brief Links the elements in front of the Meta's list (frees the block if none was taken), resets; returns the Meta.
// 0x8345DCB0
Meta *MetaBuilder::Finish()







{
    if (mCurrent == NULL)
    {
        Manager::GetAllocator()->Free(rw::Resource(mHead));
    }
    else
    {
        mCurrent->mNext = mMeta->mElements;
        mMeta->mElements = mHead;
    }

    Meta *meta = mMeta;
    mMeta = NULL;
    mHead = NULL;
    mCurrent = NULL;
    mSizeLeft = 0;
    return meta;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
