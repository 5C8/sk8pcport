// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::VideoRenderableManager: the four lists the movie decoder moves its video renderables through
/// (empty, filled, sent to the decoder, sent to the renderer).
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (class layout and
/// names from the Skate 2 PDB, rwmovie 3.01.01, which names this header; the Skate 1 size, 80 bytes, is the
/// same).

#ifndef RWMOVIE_MOVIELIB_MOVIEDECODER_VIDEORENDERABLEMANAGER_H
#define RWMOVIE_MOVIELIB_MOVIEDECODER_VIDEORENDERABLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_mutex.h"
#include "rwmovie/private/struct.h"
#include "rwmovie/private/slist.h"

namespace EA { namespace Allocator { class ICoreAllocator; } }

namespace rw {
namespace movie {

class VideoRenderable;

/// Orders video renderables (the lists hold VideoRenderable pointers) by frame number.
class VideoRenderableComparator : public rw::IComparator
{
public:
    virtual rw::Relation Compare(const void *, const void *);
};

/// The decoder's video renderables in four lists: EMPTY (free for the decode thread), FILLED (decoded, sorted by
/// frame number), SENT TO DECODER (handed to the decoder, not yet ready) and SENT TO RENDERER (still used by the
/// renderers). Every operation that may run on both the decode thread and the main thread holds mListMutex.
class VideoRenderableManager
{
    EA::Allocator::ICoreAllocator *mAllocator;
    rw::SList *mEmptyList;
    rw::SList *mFilledList;
    rw::SList *mSentToDecoderList;
    rw::SList *mSentToRendererList;
    EA::Thread::Mutex mListMutex;
    VideoRenderableComparator mVideoRenderableComparator;

    VideoRenderableManager(const VideoRenderableManager &);

public:
    VideoRenderableManager(EA::Allocator::ICoreAllocator *);

    ~VideoRenderableManager();

    void AddEmptyRenderable(VideoRenderable *);

    VideoRenderable *RetrieveEmptyRenderable();

    VideoRenderable *RemoveEmptyRenderable();

    unsigned int GetNumberEmptyRenderables();

    void AddFilledRenderable(VideoRenderable *);

    void AddFilledSortedRenderable(VideoRenderable *);

    VideoRenderable *RetrieveFilledRenderable();

    VideoRenderable *RetrieveQueuedFilledRenderable(const unsigned int);

    VideoRenderable *RemoveFilledRenderable();

    unsigned int GetNumberFilledRenderables();

    void AddSentToRendererRenderable(VideoRenderable *);

    VideoRenderable *RetrieveSentToRendererRenderable();

    VideoRenderable *RetrieveLastSentToRendererRenderable();

    VideoRenderable *RemoveSentToRendererRenderable();

    unsigned int GetNumberSentToRendererRenderables();

    void AddSentToDecoderRenderable(VideoRenderable *);

    VideoRenderable *RetrieveSentToDecoderRenderable(const unsigned int);

    VideoRenderable *RetrieveLastSentToDecoderRenderable();

    VideoRenderable *RemoveSentToDecoderRenderable(const unsigned int);

    unsigned int GetNumberSentToDecoderRenderables();

private:
    VideoRenderableManager &operator=(const VideoRenderableManager &);

    static rw::IListNode *RetrieveNode(rw::SList *);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_MOVIELIB_MOVIEDECODER_VIDEORENDERABLEMANAGER_H
