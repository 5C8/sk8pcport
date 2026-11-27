// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TexelBlock iterators: locking an image and setting up the iteration state, stepping over
/// surfaces (volume slices, cube faces, mipmap levels) and random access positioning.

#include "rw/core/base/ostypes.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/result.h"
#include "rw/math/fpu/scalar.h"




namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Locks an image (top mipmap level, first cube face) and sets the iterator to its first
         texel; without an image the iterator is an end iterator.
  \param image          The image, or NULL.
  \param lockType       How to lock it (Image::LOCK_READ, LOCK_WRITE, LOCK_READWRITE).
  \param traversalType  The boundaries the iterator steps over (TexelBlock::TraversalType flags).
*/
// 0x83470AC0
TexelBlock::IteratorBase::IteratorBase(Image *image, int lockType, int traversalType)
    : mData(), mImageLock(), mTraversalType(traversalType)
{
    if (image != NULL)
    {
        // The lock gives the pixels of all surfaces: the iteration state walks them from the top
        // mipmap level of the first cube face.
        const int result = image->Lock(lockType, mImageLock, 0, Image::CUBEFACES_FIRST);


        rwASSERT(RW_SUCCEEDED(result));
        ConstructIteratorData(&mData, mImageLock);
    }
    else
    {
        mData.image = NULL;
    }
}



/**
  \brief Constructs an iterator from an iteration state and a lock without owning the lock (the
         destructor does not unlock).
  \param data           The iteration state.
  \param imageLock      The lock of the image.
  \param traversalType  The boundaries the iterator steps over (TexelBlock::TraversalType flags).
*/
// 0x834497F8
TexelBlock::IteratorBase::IteratorBase(const TexelBlock::IteratorData &data, const Image::Locked &imageLock, int traversalType)
    : mData(data), mImageLock(imageLock), mTraversalType(traversalType)
{
    mData.image = NULL;
}



/**
  \brief Copies an iterator; the copy does not own the lock (its destructor does not unlock).
  \param other  The iterator to copy.
*/
// 0x83449868
TexelBlock::IteratorBase::IteratorBase(const TexelBlock::IteratorBase &other)
    : mData(other.mData), mImageLock(other.mImageLock), mTraversalType(other.mTraversalType)
{
    mData.image = NULL;
}


/**
  \brief Unlocks the image if the iterator owns its lock.
*/
// 0x834498F0
TexelBlock::IteratorBase::~IteratorBase()
{
    if (mData.image != NULL)
    {
        mData.image->Unlock(mImageLock);
        mData.image = NULL;
    }
}

/**
  \brief Sets up the iteration state (outData) of a locked image (lock): sizes in texel blocks, pitches.
*/
// 0x8345E0B0
void TexelBlock::IteratorBase::ConstructIteratorData(TexelBlock::IteratorData *outData, Image::Locked &lock)
{
    // The top mipmap level's size in pixels; the format's texel block size (4 x 4 for DXT).
    unsigned int width;
    unsigned int height;
    ImageFormatInfo::BlockDesc blockInfo;

    rwASSERT(outData != NULL);
    rwASSERT(lock.image != NULL);

    width = lock.image->GetWidth();
    height = lock.image->GetHeight();
    ImageFormatInfo::GetBlockDescription(&blockInfo, lock.image->GetFormat());

    outData->pixel = static_cast<unsigned char *>(lock.pixels);
    outData->palette = static_cast<unsigned char *>(lock.palette);
    outData->image = lock.image;
    outData->texelSize = blockInfo.sizeInBytes;
    outData->texelWidth = blockInfo.numHorizontalPixels;
    outData->texelHeight = blockInfo.numVerticalPixels;
    outData->x = 0;
    outData->y = 0;
    outData->volumeSlice = 0;
    outData->cubeFace = 0;
    outData->mipmapLevel = 0;
    outData->rowStart = outData->pixel;
    outData->volumeSliceStart = outData->pixel;
    outData->cubeFaceStart = outData->pixel;
    outData->mipmapLevelStart = outData->pixel;

    // The size in texel blocks, a partial block counted as a whole one.
    outData->width = width;
    if (outData->texelWidth != 1)
    {
        outData->width = (outData->width + outData->texelWidth - 1) / outData->texelWidth;
    }

    outData->height = height;
    if (outData->texelHeight != 1)
    {
        outData->height = (outData->height + outData->texelHeight - 1) / outData->texelHeight;
    }

    outData->numVolumeSlices = lock.image->GetNumVolumeSlices();
    outData->numCubeFaces = lock.image->GetNumCubeFaces(0);
    outData->numMipmapLevels = lock.image->GetNumMipmapLevels();
    outData->rowPitch = lock.pitch;
    // The lock's slice offset is overwritten at once (the binary stores both): the slice pitch is
    // taken as the rows of a slice times the row pitch.
    outData->volumeSlicePitch = lock.sliceOffset;
    outData->volumeSlicePitch = outData->height * lock.pitch;
    outData->cubeFacePitch = outData->height * lock.pitch * lock.image->GetNumVolumeSlices();
}



/**
  \brief Gets the iteration state.
*/
// 0x83449930
const TexelBlock::IteratorData &TexelBlock::IteratorBase::GetIteratorData() const
{
    return mData;
}

/**
  \brief Steps to the next volume slice, else cube face, else mipmap level, as the traversal type
         allows (counters wrap to 0); returns true when no surface is left (the iteration is done).
*/
// 0x83470BB0
bool TexelBlock::IteratorBase::IncrementSurface()
{
    if (mTraversalType & TRAVERSE_VOLUMESLICE)
    {
        if (++mData.volumeSlice < mData.numVolumeSlices)
        {
            mData.volumeSliceStart += mData.volumeSlicePitch;
            mData.rowStart = mData.volumeSliceStart;
            return false;
        }
        mData.volumeSlice = 0;
    }

    if (mTraversalType & TRAVERSE_CUBEFACE)
    {
        if (++mData.cubeFace < mData.numCubeFaces)
        {
            mData.cubeFaceStart += mData.cubeFacePitch;
            mData.volumeSliceStart = mData.cubeFaceStart;
            mData.rowStart = mData.cubeFaceStart;
            return false;
        }
        mData.cubeFace = 0;
    }

    if (mTraversalType & TRAVERSE_MIPMAPLEVEL)
    {
        if (++mData.mipmapLevel < mData.numMipmapLevels)
        {
            // The next level starts after all cube faces of this one, aligned to the image's
            // alignment; its sizes halve (at least 1 block) and its pitches are recomputed.
            Image *image = mData.image;

            mData.mipmapLevelStart += rw::SizeAlign(mData.numCubeFaces * mData.cubeFacePitch, image->GetAlignment());
            mData.cubeFaceStart = mData.mipmapLevelStart;
            mData.volumeSliceStart = mData.mipmapLevelStart;
            mData.rowStart = mData.mipmapLevelStart;

            mData.width >>= 1;
            if (mData.width < 1)
            {
                mData.width = 1;
            }
            mData.height >>= 1;
            if (mData.height < 1)
            {
                mData.height = 1;
            }
            if (image->GetType() == Image::VOLUME)
            {
                mData.numVolumeSlices >>= 1;
                if (mData.numVolumeSlices < 1)
                {
                    mData.numVolumeSlices = 1;
                }
            }

            mData.rowPitch = image->GetPitch(mData.mipmapLevel);
            mData.volumeSlicePitch = mData.height * mData.rowPitch;
            mData.cubeFacePitch = mData.numVolumeSlices * mData.volumeSlicePitch;
            return false;
        }
        mData.mipmapLevel = 0;
    }

    return true;
}

// (Blank lines: the PDB puts the next function on line 249.)








/**
  \brief Constructs an iterator that is attached to no image.
*/
// 0x83470DA0
TexelBlock::RandomIterator::RandomIterator()
    : IteratorBase(NULL, 0, TRAVERSE_NONE)
{
}


/// Locks an image (lockType: Image::LOCK_READ, LOCK_WRITE or LOCK_READWRITE); starts at its first texel.
// 0x83470E90
TexelBlock::RandomIterator::RandomIterator(Image *image, int lockType)
    : IteratorBase(image, lockType, TRAVERSE_NONE)
{
}


/// Destroys the iterator; the base destructor unlocks the image.
// 0x83449938
TexelBlock::RandomIterator::~RandomIterator()
{
}



/// Moves the iterator to the first texel of a mipmap level (from a second iterator stepped there).
// 0x834879A8
void TexelBlock::RandomIterator::SetMipmapLevel(int mipmapLevel)
{

    rwASSERT(mipmapLevel >= 0 && mipmapLevel < NumMipmapLevels());

    TexelBlock::GeneralIterator iterator(mData.image, Image::LOCK_READ, TRAVERSE_MIPMAPLEVEL);
    while (iterator.MipmapLevel() != mipmapLevel)
    {
        ++iterator;
    }
    mData = iterator.GetIteratorData();
}

/**
  \brief Moves the iterator to texel block (x, y) of the current mipmap level, clamped to its size.
*/
// 0x83470ED0
void TexelBlock::RandomIterator::Set(int x, int y, int volumeSlice, int cubeFace)
{
    mData.x = rw::math::fpu::Clamp(x, 0, mData.width - 1);
    mData.y = rw::math::fpu::Clamp(y, 0, mData.height - 1);
    mData.volumeSlice = rw::math::fpu::Clamp(volumeSlice, 0, mData.numVolumeSlices - 1);
    mData.cubeFace = rw::math::fpu::Clamp(cubeFace, 0, mData.numCubeFaces - 1);
    mData.pixel = mData.mipmapLevelStart
                + mData.cubeFace * mData.cubeFacePitch
                + mData.volumeSlice * mData.volumeSlicePitch
                + mData.y * mData.rowPitch
                + mData.x * mData.texelSize;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
