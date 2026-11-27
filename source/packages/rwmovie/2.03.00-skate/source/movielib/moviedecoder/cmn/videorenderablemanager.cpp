// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoRenderableManager: the empty, filled, sent-to-decoder and sent-to-renderer lists of the movie
/// decoder's video renderables, each change made under the list mutex.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines; the other functions start on Skate 2's lines, rwmovie 3.01.01, which has the same file).

#include <new>
#include "videorenderablemanager.h"
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "rwmovie/renderable.h"

namespace rw {
namespace movie {









/// \brief Orders two list elements (VideoRenderable pointers) by frame number.
// 0x839D4B60
rw::Relation VideoRenderableComparator::Compare(const void *lhs, const void *rhs)
{
    int lhsFrame = (*static_cast<VideoRenderable *const *>(lhs))->GetFrameNumber();
    int rhsFrame = (*static_cast<VideoRenderable *const *>(rhs))->GetFrameNumber();
    if (lhsFrame == rhsFrame)
        return rw::EQUAL;
    if (lhsFrame > rhsFrame)
        return rw::GREATER;
    return rw::LESS;
}


/// \brief Creates the four empty lists (elements: VideoRenderable pointers) from the allocator.
// 0x839D5A10
VideoRenderableManager::VideoRenderableManager(EA::Allocator::ICoreAllocator *allocator)
{
    EA_ASSERT_MSG(allocator, "allocator is NULL\n");
    mAllocator = allocator;

    mEmptyList = static_cast<rw::SList *>(mAllocator->Alloc(sizeof(rw::SList), "Empty List", EA::Allocator::MEM_TEMP, 4, 0));
    mEmptyList = new (mEmptyList) rw::SList;
    mEmptyList->SetElementSize(sizeof(VideoRenderable *));
    mEmptyList->SetAllocator(mAllocator);

    mFilledList = static_cast<rw::SList *>(mAllocator->Alloc(sizeof(rw::SList), "Filled List", EA::Allocator::MEM_TEMP, 4, 0));
    mFilledList = new (mFilledList) rw::SList;
    mFilledList->SetElementSize(sizeof(VideoRenderable *));
    mFilledList->SetAllocator(mAllocator);

    mSentToRendererList = static_cast<rw::SList *>(mAllocator->Alloc(sizeof(rw::SList), "Sent To Renderer List", EA::Allocator::MEM_TEMP, 4, 0));
    mSentToRendererList = new (mSentToRendererList) rw::SList;
    mSentToRendererList->SetElementSize(sizeof(VideoRenderable *));
    mSentToRendererList->SetAllocator(mAllocator);

    mSentToDecoderList = static_cast<rw::SList *>(mAllocator->Alloc(sizeof(rw::SList), "Sent To Decoder List", EA::Allocator::MEM_TEMP, 4, 0));
    mSentToDecoderList = new (mSentToDecoderList) rw::SList;
    mSentToDecoderList->SetElementSize(sizeof(VideoRenderable *));
    mSentToDecoderList->SetAllocator(mAllocator);
}










/// \brief Destroys and frees the four lists (the renderables in them belong to the movie decoder).
// 0x839D4BB0
VideoRenderableManager::~VideoRenderableManager()
{
    mSentToDecoderList->~SList();
    mAllocator->Free(mSentToDecoderList, 0);
    mSentToRendererList->~SList();
    mAllocator->Free(mSentToRendererList, 0);
    mFilledList->~SList();
    mAllocator->Free(mFilledList, 0);
    mEmptyList->~SList();
    mAllocator->Free(mEmptyList, 0);
}



// 0x839D4CC0
void VideoRenderableManager::AddEmptyRenderable(VideoRenderable *renderable)
{
    mListMutex.Lock();
    VideoRenderable *p = renderable;
    mEmptyList->Append(&p, NULL);
    mListMutex.Unlock();
}

/// \brief The first EMPTY renderable, left in the list; NULL if there is none.
// 0x839D5390
VideoRenderable *VideoRenderableManager::RetrieveEmptyRenderable()
{
    mListMutex.Lock();
    rw::IListNode *node = RetrieveNode(mEmptyList);
    if (node != NULL)
    {
        VideoRenderable *renderable = *static_cast<VideoRenderable **>(node->GetDataPtr());
        mListMutex.Unlock();
        return renderable;
    }
    mListMutex.Unlock();
    return NULL;
}






/// \brief Takes the first EMPTY renderable out of the list; NULL if there is none.
// 0x839D5418
VideoRenderable *VideoRenderableManager::RemoveEmptyRenderable()
{
    mListMutex.Lock();
    rw::IListNode *node = RetrieveNode(mEmptyList);
    VideoRenderable *renderable = NULL;
    if (node != NULL)
    {
        renderable = *static_cast<VideoRenderable **>(node->GetDataPtr());
        int res = mEmptyList->Remove(node, NULL);
        EA_ASSERT_MSG(res==EA::SUCCESS, "VideoRenderableManager::RemoveEmptyRenderable: Remove() failed");
    }
    mListMutex.Unlock();
    return renderable;
}


// 0x839D4D18
unsigned int VideoRenderableManager::GetNumberEmptyRenderables()
{
    mListMutex.Lock();
    unsigned int count = mEmptyList->GetLength();
    mListMutex.Unlock();
    return count;
}

// 0x839D4D80
void VideoRenderableManager::AddFilledRenderable(VideoRenderable *renderable)
{
    mListMutex.Lock();
    VideoRenderable *p = renderable;
    mFilledList->Append(&p, NULL);
    mListMutex.Unlock();
}

// 0x839D4DD8
void VideoRenderableManager::AddFilledSortedRenderable(VideoRenderable *renderable)
{
    mListMutex.Lock();
    VideoRenderable *p = renderable;
    mFilledList->InsertSorted(&p, &mVideoRenderableComparator, NULL);
    mListMutex.Unlock();
}

// 0x839D54E8
VideoRenderable *VideoRenderableManager::RetrieveFilledRenderable()
{
    mListMutex.Lock();
    rw::IListNode *node = RetrieveNode(mFilledList);
    if (node != NULL)
    {
        VideoRenderable *renderable = *static_cast<VideoRenderable **>(node->GetDataPtr());
        mListMutex.Unlock();
        return renderable;
    }
    mListMutex.Unlock();
    return NULL;
}



/// \brief The FILLED renderable at position nodeNum (0: the head), left in the list; NULL past the end.
// 0x839D4E38
VideoRenderable *VideoRenderableManager::RetrieveQueuedFilledRenderable(const unsigned int nodeNum)
{
    mListMutex.Lock();
    if (mFilledList->GetLength() > nodeNum)
    {
        VideoRenderable *renderable = *static_cast<VideoRenderable **>(mFilledList->GetNode(nodeNum)->GetDataPtr());
        mListMutex.Unlock();
        return renderable;
    }
    mListMutex.Unlock();
    return NULL;
}






// 0x839D5570
VideoRenderable *VideoRenderableManager::RemoveFilledRenderable()
{
    mListMutex.Lock();
    rw::IListNode *node = RetrieveNode(mFilledList);
    VideoRenderable *renderable = NULL;
    if (node != NULL)
    {
        renderable = *static_cast<VideoRenderable **>(node->GetDataPtr());
        int res = mFilledList->Remove(node, NULL);
        EA_ASSERT_MSG(res==EA::SUCCESS, "VideoRenderableManager::RemoveFilledRenderable: Remove() failed");
    }
    mListMutex.Unlock();
    return renderable;
}


// 0x839D4ED8
unsigned int VideoRenderableManager::GetNumberFilledRenderables()
{
    mListMutex.Lock();
    unsigned int count = mFilledList->GetLength();
    mListMutex.Unlock();
    return count;
}

// 0x839D4F40
void VideoRenderableManager::AddSentToRendererRenderable(VideoRenderable *renderable)
{
    mListMutex.Lock();
    VideoRenderable *p = renderable;
    mSentToRendererList->Append(&p, NULL);
    mListMutex.Unlock();
}

// 0x839D5640
VideoRenderable *VideoRenderableManager::RetrieveSentToRendererRenderable()
{
    mListMutex.Lock();
    rw::IListNode *node = RetrieveNode(mSentToRendererList);
    if (node != NULL)
    {
        VideoRenderable *renderable = *static_cast<VideoRenderable **>(node->GetDataPtr());
        mListMutex.Unlock();
        return renderable;
    }
    mListMutex.Unlock();
    return NULL;
}

/// \brief The last SENT TO RENDERER renderable; NULL if none (the binary takes no lock here).
// 0x839D4F98
VideoRenderable *VideoRenderableManager::RetrieveLastSentToRendererRenderable()
{
    if (mSentToRendererList->GetLength() > 0)
    {
        rw::IListNode *node = mSentToRendererList->GetTail();
        EA_ASSERT_MSG(node, "VideoRenderableManager::RetrieveLastSentToRendererRenderable: node is NULL");
        return *static_cast<VideoRenderable **>(node->GetDataPtr());
    }
    return NULL;
}

#line 273
// 0x839D56C8
VideoRenderable *VideoRenderableManager::RemoveSentToRendererRenderable()
{
    mListMutex.Lock();
    rw::IListNode *node = RetrieveNode(mSentToRendererList);
    VideoRenderable *renderable = NULL;
    if (node != NULL)
    {
        renderable = *static_cast<VideoRenderable **>(node->GetDataPtr());
        int res = mSentToRendererList->Remove(node, NULL);
        EA_ASSERT_MSG(res==EA::SUCCESS, "VideoRenderableManager::RemoveSentToRendererRenderable: Remove() failed");
    }
    mListMutex.Unlock();
    return renderable;
}

// 0x839D5070
unsigned int VideoRenderableManager::GetNumberSentToRendererRenderables()
{
    mListMutex.Lock();
    unsigned int count = mSentToRendererList->GetLength();
    mListMutex.Unlock();
    return count;
}

// 0x839D50D8
void VideoRenderableManager::AddSentToDecoderRenderable(VideoRenderable *renderable)
{
    mListMutex.Lock();
    VideoRenderable *p = renderable;
    mSentToDecoderList->Append(&p, NULL);
    mListMutex.Unlock();
}

/**
  \brief The SENT TO DECODER renderable at a position in the list (left in it); NULL past the end.
  \param nodeNum  Position from the head, 0 for the first.
*/
// 0x839D5798
VideoRenderable *VideoRenderableManager::RetrieveSentToDecoderRenderable(const unsigned int nodeNum)
{
    mListMutex.Lock();
    rw::IListNode *node;
    if (nodeNum == 0)
    {
        node = RetrieveNode(mSentToDecoderList);
    }
    else
    {
        if (mSentToDecoderList->GetLength() < nodeNum)
        {
            mListMutex.Unlock();
            return NULL;
        }
        node = mSentToDecoderList->GetNode(nodeNum);
    }

    if (node != NULL)
    {
        VideoRenderable *renderable = *static_cast<VideoRenderable **>(node->GetDataPtr());
        mListMutex.Unlock();
        return renderable;
    }
    mListMutex.Unlock();
    return NULL;
}

#line 354
/// \brief The last SENT TO DECODER renderable; NULL if none (the binary takes no lock here).
// 0x839D5130
VideoRenderable *VideoRenderableManager::RetrieveLastSentToDecoderRenderable()
{
    if (mSentToDecoderList->GetLength() > 0)
    {
        rw::IListNode *node = mSentToDecoderList->GetTail();
        EA_ASSERT_MSG(node, "VideoRenderableManager::RetrieveLastSentToDecoderRenderable: node is NULL");
        return *static_cast<VideoRenderable **>(node->GetDataPtr());
    }
    return NULL;
}



/**
  \brief Takes the SENT TO DECODER renderable at a position out of the list; NULL past the end.
  \param nodeNum  Position from the head, 0 for the first.
*/
// 0x839D5850
VideoRenderable *VideoRenderableManager::RemoveSentToDecoderRenderable(const unsigned int nodeNum)
{
    mListMutex.Lock();
    VideoRenderable *renderable = NULL;
    if (nodeNum == 0)
    {
        rw::IListNode *node = RetrieveNode(mSentToDecoderList);
        if (node != NULL)
        {
            renderable = *static_cast<VideoRenderable **>(node->GetDataPtr());
            int res = mSentToDecoderList->Remove(node, NULL);
            EA_ASSERT_MSG(res==EA::SUCCESS, "VideoRenderableManager::RemoveSentToDecoderRenderable: Remove() failed");
        }
    }
    else
    {
        // Any other position: walk the list to it. The test lets a position equal to the length
        // through (GetNode's NULL result is then checked).
        if (mSentToDecoderList->GetLength() >= nodeNum)
        {
            rw::IListNode *node = mSentToDecoderList->GetNode(nodeNum);
            if (node != NULL)
            {
                // Copy the renderable pointer out of the node, then unlink and free the node (this
                // path returns on its own, without the common exit below).
                VideoRenderable *removed = *static_cast<VideoRenderable **>(node->GetDataPtr());

                int res = mSentToDecoderList->Remove(node, NULL);
#line 406
                EA_ASSERT_MSG(res==EA::SUCCESS, "VideoRenderableManager::RemoveSentToDecoderRenderable: Remove() failed");
                mListMutex.Unlock();
                return removed;
            }
        }
        mListMutex.Unlock();
        return NULL;
    }
    mListMutex.Unlock();
    return renderable;
}

// 0x839D5208
unsigned int VideoRenderableManager::GetNumberSentToDecoderRenderables()
{
    mListMutex.Lock();
    unsigned int count = mSentToDecoderList->GetLength();
    mListMutex.Unlock();
    return count;
}



/// \brief The head node of a list; NULL if the list is empty.
// 0x839D5270
rw::IListNode *VideoRenderableManager::RetrieveNode(rw::SList *list)
{
    if (list->GetLength() > 0)
    {
        EA_ASSERT_MSG(list->GetHead(), "VideoRenderableManager::RetrieveNode: node is NULL");
        return list->GetHead();
    }
    return NULL;
}

} // namespace movie
} // namespace rw
