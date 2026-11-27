// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MoviePlayer, the front end's movie player over rwmovie, and MoviePlayerAllocator, its allocator.

#ifndef FE_MOVIEPLAYER_MOVIEPLAYER_HPP
#define FE_MOVIEPLAYER_MOVIEPLAYER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/thread.h"
#include "xcore/impl/util.h"
#include "xcore/impl/xallocator.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

class VideoRenderer_RwTexture;
namespace rw {
namespace movie {

class IAudioDecoder;
class IAudioRenderer;
class IVideoDecoder;
class IVideoRenderableOperations;
class MoviePlayer;

} // namespace movie
} // namespace rw

namespace xcore {

class MemCategoryID;

} // namespace xcore

// The VP6 codec's public header (vp6 2.01.00): MoviePlayerAllocator's constructor and destructor
// install and remove it as the codec's allocator with vp6::SetAllocator, so the codec allocates
// from the movie player's memory.
#include "vp6/decode.h"

/// Blocks of at least this many bytes are first tried in the XAllocator's container allocator.
enum { kMinContainerAllocSize = 0x1800 };

/// The movie player's allocator (also handed to the VP6 codec): large blocks come from the XAllocator's
/// container allocator while it has room, everything else and all physical memory from the MoviePlayer
/// memory category's resource allocator. mContainerAllocations remembers which blocks the container holds.
class MoviePlayerAllocator : public rw::IResourceAllocator
{
    typedef eastl::fixed_vector<void *,32,1,eastl::allocator> AddressContainer;
    xcore::Allocator *mContainer;
    rw::IResourceAllocator *mHeap;
    eastl::fixed_vector<void *,32,1,eastl::allocator> mContainerAllocations;
public:
    MoviePlayerAllocator()
    {
        mContainer = TheXAllocator::Get().AcquireContainerAllocator();
        mHeap = &TheXAllocator::Get().GetResourceAllocator(kMemCategory_MoviePlayer);

        XCORE_ASSERT(mContainer != NULL);
        XCORE_ASSERT(mHeap != NULL);

        vp6::SetAllocator(this);
    }
    /// Gives the container allocator back and takes this allocator away from the VP6 codec.
    virtual ~MoviePlayerAllocator()
    {
        TheXAllocator::Get().ReleaseContainerAllocator();
        vp6::SetAllocator(NULL);
    }
    /// Allocates a block: from the container allocator if it is large and fits there, else from the heap.
    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags)
    {
        void *block = NULL;
        if (size >= kMinContainerAllocSize)
        {
            block = mContainer->Alloc(size, name, flags | xcore::kMB_ALLOW_FAIL);
        }

        // The container allocator may fail (kMB_ALLOW_FAIL): such blocks and small ones come from
        // the heap.


        if (block == NULL)
        {
            block = mHeap->Alloc(size, name, flags);
        }
        else
        {
            // Remember the container's blocks, so that Free can tell where a block belongs.
            mContainerAllocations.push_back(block);
        }


        return block;
    }
    /// Allocates a block; only the default alignment and no alignment offset are supported.
    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset)
    {
        XCORE_ASSERT(alignOffset == 0);
        XCORE_ASSERT(align <= xcore::kDEFAULT_ALIGN);
        return Alloc(size, name, flags);
    }
    /// Frees a block to the allocator it came from.
    virtual void Free(void *block, unsigned int size)
    {
        AddressContainer::iterator it = eastl::find(mContainerAllocations.begin(), mContainerAllocations.end(), block);
        if (it != mContainerAllocations.end())
        {
            // A container block: forget it, then free it there.
            xcore::vector_eraseback(mContainerAllocations, it);
            mContainer->Free(block, size);



        }
        else
        {
            mHeap->Free(block, size);
        }


    }
    /// Allocates each non-empty base resource of the descriptor (physical memory from the heap).
    virtual rw::Resource DoAllocate(const rw::ResourceDescriptor &resourceDescriptor, const char *name)
    {
        rw::Resource resource;
        for (unsigned int i = 0; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
        {
            const rw::BaseResourceDescriptor baseDescriptor = resourceDescriptor.GetBaseResourceDescriptor(i);
            if (baseDescriptor.GetSize() == 0)
                continue;

            switch (i)
            {
            case rw::BASERESOURCE_MAINMEMORY:
            case rw::BASERESOURCE_DISPOSABLE:
            case rw::BASERESOURCE_UNINITIALIZED:
            case rw::BASERESOURCE_DISPOSABLE_UNINITIALIZED:
                // Plain memory kinds: a permanent block of this allocator.
                resource.GetBaseResource(i) = Alloc(baseDescriptor.GetSize(), name, EA::Allocator::MEM_PERM, baseDescriptor.GetAlignment(), 0);

                break;

            // PC port: BASERESOURCE_PHYSICAL is an alias of DISPOSABLE there (no physical memory,
            // rw::BASERESOURCE_PHYSICAL_IS_SEPARATE false), so this label names a class past the
            // last one and the block takes the plain-memory case above.
            case rw::BASERESOURCE_PHYSICAL_IS_SEPARATE ? rw::BASERESOURCE_PHYSICAL
                                                       : rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES:
                {
                    // Physical memory only the heap's resource allocation can give: ask it for a
                    // resource of just this base resource and keep that pointer.



                    rw::ResourceDescriptor physicalDescriptor;
                    physicalDescriptor.GetBaseResourceDescriptor(i) = baseDescriptor;

                    rw::Resource physicalResource = mHeap->Allocate(physicalDescriptor, name);
                    resource.GetBaseResource(i) = physicalResource.GetBaseResource(i);
                }
                break;
            default:
                XCORE_ASSERT_MSG(false, "Unknown resource memory type %d\n", i);
                break;
            }
            XCORE_ASSERT_MSG(resource.GetBaseResource(i) != NULL, "Memory allocation failed.");
        }

        return resource;
    }

    /**
     \brief Frees each base resource of a resource that DoAllocate made, to the allocator it came from.
     \param resource  The resource to free.
     (Physical memory goes back to the heap, everything else to Free.)
    */

    virtual void DoFree(const rw::Resource &resource)
    {
        for (unsigned int i = 0; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
        {
            if (resource.GetBaseResource(i) == NULL)
                continue;

            switch (i)
            {
            case rw::BASERESOURCE_MAINMEMORY:
            case rw::BASERESOURCE_DISPOSABLE:
            case rw::BASERESOURCE_UNINITIALIZED:
            case rw::BASERESOURCE_DISPOSABLE_UNINITIALIZED:
                // A block of this allocator (Free finds out whether the container holds it).
                Free(resource.GetBaseResource(i), 0);

                break;

            // PC port: BASERESOURCE_PHYSICAL is an alias of DISPOSABLE there (no physical memory,
            // rw::BASERESOURCE_PHYSICAL_IS_SEPARATE false), so this label names a class past the
            // last one and the block takes the plain-memory case above.
            case rw::BASERESOURCE_PHYSICAL_IS_SEPARATE ? rw::BASERESOURCE_PHYSICAL
                                                       : rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES:
                {
                    // Physical memory goes back to the heap as a resource of just this base
                    // resource, the way DoAllocate got it.



                    rw::Resource physicalResource;
                    physicalResource.GetBaseResource(i) = resource.GetBaseResource(i);
                    mHeap->Free(physicalResource);
                }
                break;
            default:
                XCORE_ASSERT_MSG(false, "Unknown resource memory type %d\n", i);
            }
        }
    }
};

/// The front end's movie player: plays a movie file (EA chunk or FLV VP6, AVI, WMV) through rwmovie's
/// player, decoders and renderers, full screen or at a position, with pause and a running time.
class MoviePlayer
{
public:
    /// Playback state of a movie.
    enum eMOVIEPLAYER_STATUS
    {
        eMOVIEPLAYER_COMPLETED = 0,
        eMOVIEPLAYER_INTERRUPTED = 1,
        eMOVIEPLAYER_ERROR = 2,
        eMOVIEPLAYER_PLAYING = 3,
        eMOVIEPLAYER_NONE = 4,
    };

    /// Container and codec of a movie file.
    enum eMOVIEPLAYER_MOVIE_TYPES
    {
        eMOVIEPLAYER_TYPE_EACHUNK_VP6 = 0,
        eMOVIEPLAYER_TYPE_FLV_VP6 = 1,
        eMOVIEPLAYER_TYPE_AVI_VP6FLIPPED = 2,
        eMOVIEPLAYER_TYPE_WMV = 3,
    };

    /// What to play and how: movie type (eMOVIEPLAYER_MOVIE_TYPES), source, flipping, full screen or
    /// position, file name.
    class Settings
    {
    public:
        int mType;
        bool mIsNetworkFile;
        bool mFlipVideo;
        bool mFullScreen;
        float mPositionX;
        float mPositionY;
        char mFileName[256];

        Settings()
        : mType(0),
              mIsNetworkFile(false),
              mFlipVideo(false),
              mFullScreen(true)
        {
            mFileName[0] = 0;
            mPositionX = 0.0f;
            mPositionY = 0.0f;
        }

        ~Settings()
        {
        }
    };

    /// Which of Update and Render the player expects next.
    enum NextCall
    {
        NextCall_UPDATE = 0,
        NextCall_RENDER = 1,
    };

private:
    MoviePlayer::Settings mSettings;
    MoviePlayer::eMOVIEPLAYER_STATUS mStatus;
    bool mMoviePaused;
    unsigned int mMilliseconds;
    rw::movie::MoviePlayer *mRWMoviePlayer;
    rw::movie::IAudioDecoder *mRWAudioDecoder;
    rw::movie::IAudioRenderer *mRWAudioRenderer;
    rw::movie::IVideoDecoder *mRWVideoDecoder;
    VideoRenderer_RwTexture *mRWVideoRenderer;
    rw::movie::IVideoRenderableOperations *mRWRenderableOperations;
    MoviePlayer::NextCall mNextCall;
    float mRenderDepth;
    xcore::StopWatch mTimeSinceLastFrame;
    MoviePlayerAllocator mMoviePlayerAllocator;

public:
    MoviePlayer();

    ~MoviePlayer();

    void Play();

    void Stop();

    void Init(MoviePlayer::Settings &settings);

    void Update(unsigned int deltaTime);

    void Render();

    void Pause();

    void UnPause();

    void ResetTimer();

    unsigned int GetRunningTime() const;

    bool IsPaused();

    bool IsPlaying()
    {
        return mStatus == eMOVIEPLAYER_PLAYING;
    }

    bool IsInterrupted()
    {
        return mStatus == eMOVIEPLAYER_INTERRUPTED;
    }

    bool IsBuffering();

    bool IsBufferFilling();

    MoviePlayer::Settings GetSettings();

    int GetStatus()
    {
        return mStatus;
    }

    char *const GetMovieFilename();

    void SetRenderDepth(float d);

    float GetRenderDepth() const;

    void SetVolume(float volume);

private:
    void HandleFatalError();

    void UpdateRunningTime(unsigned int deltaTime);
};

#endif // FE_MOVIEPLAYER_MOVIEPLAYER_HPP
