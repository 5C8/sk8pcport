// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inline members of the rw::graphics::imageoperate::TexelBlock iterators: comparison, position and
/// extent accessors, stepping over texels, rows and surfaces, the tiled iterators' tile copies, the
/// typed iterators, and random access by position.
///
/// Fill and Extract assert with __LINE__, so they sit on their lines of the original header (the
/// PDB's); the other members are padded to their PDB lines wherever their comments leave room.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DETAIL_TEXELBLOCK_INL_H
#define RW_GRAPHICS_IMAGEOPERATE_DETAIL_TEXELBLOCK_INL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/core/string.h" // RwMemcpy, rwcore's checked memcpy
#include "rw/graphics/imageoperate/texelblock.h"
#include "rw/math/fpu/scalar.h"     // Clamp
#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {














/**
  \brief Tests whether two iterators are at the same texel.
  \param other  The iterator to compare with.
  \return       true when both point at the same texel (or both are past the end).
*/
// 0x83445218
inline bool TexelBlock::IteratorBase::operator==(const TexelBlock::IteratorBase &other) const
{
    return other.mData.pixel == mData.pixel;
}

/**
  \brief Tests whether two iterators are at different texels.
  \param other  The iterator to compare with.
  \return       true when they point at different texels.
*/
// 0x83445230
inline bool TexelBlock::IteratorBase::operator!=(const TexelBlock::IteratorBase &other) const
{
    return other.mData.pixel != mData.pixel;
}

// X, Y, VolumeSlice and CubeFace were defined here; the binary has no copy of them.






































/**
  \brief Gets the mipmap level the iterator is in.
  \return  The mipmap level.
*/
// 0x83445250
inline int TexelBlock::IteratorBase::MipmapLevel() const
{
    return mData.mipmapLevel;
}

/**
  \brief Gets the width of the current mipmap level, in texel blocks.
  \return  The width.
*/
// 0x83445258
inline int TexelBlock::IteratorBase::WidthInBlocks() const
{
    return mData.width;
}

/**
  \brief Gets the height of the current mipmap level, in texel blocks.
  \return  The height.
*/
// 0x83445260
inline int TexelBlock::IteratorBase::HeightInBlocks() const
{
    return mData.height;
}

// NumVolumeSlices and NumCubeFaces were defined here; the binary has no copy of them.



















/**
  \brief Gets the number of mipmap levels of the image.
  \return  The number of mipmap levels.
*/
// 0x83445268
inline int TexelBlock::IteratorBase::NumMipmapLevels() const
{
    return mData.numMipmapLevels;
}

/**
  \brief Gets the current texel.
  \return  The address of the current texel; NULL past the end.
*/
// 0x83445270
inline void *TexelBlock::IteratorBase::CurrentPointer()
{
    return mData.pixel;
}










/**
  \brief Steps to the next texel: along the row, then down to the next row, then on to the next
         surface (volume slice, cube face, mipmap level), as far as the traversal type allows.
*/
// 0x83486888
inline void TexelBlock::IteratorBase::IncrementTexel()
{
    if (mTraversalType & TRAVERSE_TEXEL)
    {
        if (++mData.x < mData.width)
        {
            mData.pixel += mData.texelSize;
            return;
        }
        mData.x = 0;
    }

    if (mTraversalType & TRAVERSE_ROW)
    {
        if (++mData.y < mData.height)
        {
            mData.rowStart += mData.rowPitch;
            mData.pixel = mData.rowStart;
            return;
        }
        mData.y = 0;
    }

    // IncrementSurface returns true once the last surface is done: the iterator is then the end
    // iterator (no current texel).
    mData.pixel = IncrementSurface() ? NULL : mData.rowStart;
}



















/**
  \brief Constructs an iterator that is attached to no image (it compares equal to an end iterator).
*/
// 0x83486958
inline TexelBlock::GeneralIterator::GeneralIterator()
    : IteratorBase(NULL, 0, TRAVERSE_NONE)
{
}

/**
  \brief Locks an image and constructs an iterator at its first texel.
  \param image          The image.
  \param lockType       How to lock it (Image::LOCK_READ, LOCK_WRITE, LOCK_READWRITE).
  \param traversalType  The boundaries the iterator steps over (TexelBlock::TraversalType flags).
*/
// 0x83486A48
inline TexelBlock::GeneralIterator::GeneralIterator(Image *image, int lockType, int traversalType)
    : IteratorBase(image, lockType, traversalType)
{
}

/**
  \brief Destroys the iterator; the base destructor unlocks the image.
*/
// 0x8345BBF0
inline TexelBlock::GeneralIterator::~GeneralIterator()
{
}

// operator= and operator== were defined here; the binary has no copy of them.














/**
  \brief Tests whether two iterators are at different texels.
  \param other  The iterator to compare with.
  \return       true when they point at different texels.
*/
// 0x83445278
inline bool TexelBlock::GeneralIterator::operator!=(const TexelBlock::GeneralIterator &other) const
{
    return other.mData.pixel != mData.pixel;
}

/**
  \brief Steps to the next texel.
  \return  This iterator.
*/
// 0x83486A88
inline TexelBlock::GeneralIterator &TexelBlock::GeneralIterator::operator++()
{
    IncrementTexel();
    return *this;
}






/**
  \brief Locks an image and constructs an iterator at its first tile.
  \param image          The image.
  \param lockType       How to lock it (Image::LOCK_READ, LOCK_WRITE, LOCK_READWRITE).
  \param traversalType  The boundaries the iterator steps over (TexelBlock::TraversalType flags).
*/
// 0x83486128: TiledIterator<2, 2>
// 0x834862C0: TiledIterator<4, 4>
template <int W, int H>
inline TexelBlock::TiledIterator<W, H>::TiledIterator(Image *image, int lockType, int traversalType)
    : IteratorBase(image, lockType, traversalType)
{
}

/**
  \brief Destroys the iterator; the base destructor unlocks the image.
*/
// 0x8345A558: TiledIterator<2, 2>
// 0x8345ACE0: TiledIterator<4, 4>
template <int W, int H>
inline TexelBlock::TiledIterator<W, H>::~TiledIterator()
{
}










/**
  \brief Copies a packed tile of W x H texels into the image at the current tile; the parts of the
         tile past the right or bottom edge of the image are skipped.
  \param sourceTexelBlocks  The tile: H rows of W texels.
*/
// 0x8345AD20: TiledIterator<4, 4>
template <int W, int H>
inline void TexelBlock::TiledIterator<W, H>::Fill(const void *sourceTexelBlocks)
{
    const int numTexelsToCopyPerRow = (mData.width - mData.x > TileWidth) ? TileWidth : mData.width - mData.x;
    const int numBytesToCopyPerRow = numTexelsToCopyPerRow * mData.texelSize;
    int numRowsToCopy = (mData.height - mData.y > TileHeight) ? TileHeight : mData.height - mData.y;
    int dataOffset = 0;
    const uint8_t *source = static_cast<const uint8_t *>(sourceTexelBlocks);

    while (numRowsToCopy-- > 0)
    {
        RwMemcpy(mData.pixel + dataOffset, source, numBytesToCopyPerRow);
        dataOffset += mData.rowPitch;
        source += TileWidth * mData.texelSize;
    }
}

/** \brief Copies the current tile into destinationTexelBlocks (H rows of W texels), clipped as Fill. */
// 0x8345A598: TiledIterator<2, 2>
template <int W, int H>
inline void TexelBlock::TiledIterator<W, H>::Extract(void *destinationTexelBlocks) const
{
    const int numTexelsToCopyPerRow = (mData.width - mData.x > TileWidth) ? TileWidth : mData.width - mData.x;
    const int numBytesToCopyPerRow = numTexelsToCopyPerRow * mData.texelSize;
    int numRowsToCopy = (mData.height - mData.y > TileHeight) ? TileHeight : mData.height - mData.y;
    int dataOffset = 0;
    uint8_t *dest = static_cast<uint8_t *>(destinationTexelBlocks);

    while (numRowsToCopy-- > 0)
    {
        RwMemcpy(dest, mData.pixel + dataOffset, numBytesToCopyPerRow);
        dataOffset += mData.rowPitch;
        dest += TileWidth * mData.texelSize;
    }
}

// operator++ was defined here; the binary has no copy of it.






/**
  \brief Tests whether two iterators are at the same tile.
  \param other  The iterator to compare with.
  \return       true when both point at the same tile (or both are past the end).
*/
// 0x8345AF50: TiledIterator<4, 4>
template <int W, int H>
inline bool TexelBlock::TiledIterator<W, H>::operator==(const TexelBlock::TiledIterator<W, H> &other) const
{
    return other.mData.pixel == mData.pixel;
}

/**
  \brief Tests whether two iterators are at different tiles.
  \param other  The iterator to compare with.
  \return       true when they point at different tiles.
*/
// 0x8345AEE8: TiledIterator<2, 2>
// 0x8345AF68: TiledIterator<4, 4>
template <int W, int H>
inline bool TexelBlock::TiledIterator<W, H>::operator!=(const TexelBlock::TiledIterator<W, H> &other) const
{
    return other.mData.pixel != mData.pixel;
}


/**
  \brief Steps to the next tile: W texels along the row, then H rows down, then on to the next
         surface, as far as the traversal type allows.
*/
// 0x834861E8: TiledIterator<2, 2>
// 0x83486380: TiledIterator<4, 4>
template <int W, int H>
inline void TexelBlock::TiledIterator<W, H>::IncrementTexel()
{
    if (mTraversalType & TRAVERSE_TEXEL)
    {
        mData.x += TileWidth;
        if (mData.x < mData.width)
        {
            mData.pixel += TileWidth * mData.texelSize;
            return;
        }
        mData.x = 0;
    }

    if (mTraversalType & TRAVERSE_ROW)
    {
        mData.y += TileHeight;
        if (mData.y < mData.height)
        {
            mData.rowStart += TileHeight * mData.rowPitch;
            mData.pixel = mData.rowStart;
            return;
        }
        mData.y = 0;
    }

    // IncrementSurface returns true once the last surface is done: the iterator is then the end
    // iterator (no current tile).
    mData.pixel = IncrementSurface() ? NULL : mData.rowStart;
}

/**
  \brief Constructs an iterator that is attached to no image (it compares equal to an end iterator).
*/
// 0x83481668: Iterator<DXT1Base, IteratorBase>
// 0x83481798: Iterator<DXT3Base, IteratorBase>
// 0x834818C8: Iterator<DXT5Base, IteratorBase>
// 0x834819F8: Iterator<unsigned char, IteratorBase>
// 0x83481B28: Iterator<A8R8G8B8, IteratorBase>
// 0x83481C58: Iterator<A32R32G32B32F, IteratorBase>
// 0x83481D88: Iterator<rw::math::fpu::Vector4Template<unsigned char>, IteratorBase>
// 0x83481EB8: Iterator<rw::math::fpu::Vector4Template<float>, IteratorBase>
// 0x83482088: Iterator<rw::math::vpu::Vector4, IteratorBase>
// 0x834825F8: Iterator<R8G8B8, IteratorBase>
// 0x83482728: Iterator<A32B32G32R32F, IteratorBase>
// 0x834843D8: Iterator<DXNBase, IteratorBase>
// 0x83486518: Iterator<unsigned int, IteratorBase>
// 0x8348D5B8: Iterator<unsigned char, TiledIterator<2, 2>>
// 0x8348D748: Iterator<A8R8G8B8, TiledIterator<2, 2>>
// 0x8348D8D8: Iterator<A32R32G32B32F, TiledIterator<2, 2>>
// 0x8349AF18: Iterator<A8R8G8B8, TiledIterator<4, 4>>
template <typename T, typename Base>
inline TexelBlock::Iterator<T, Base>::Iterator()
    : Base(NULL, 0, TRAVERSE_NONE)
{
}

/**
  \brief Locks an image and constructs an iterator at its first texel (or tile).
  \param image          The image.
  \param lockType       How to lock it (Image::LOCK_READ, LOCK_WRITE, LOCK_READWRITE).
  \param traversalType  The boundaries the iterator steps over (TexelBlock::TraversalType flags).
*/
// 0x834815A8: Iterator<DXT1Base, IteratorBase>
// 0x834816D8: Iterator<DXT3Base, IteratorBase>
// 0x83481808: Iterator<DXT5Base, IteratorBase>
// 0x83481938: Iterator<unsigned char, IteratorBase>
// 0x83481A68: Iterator<A8R8G8B8, IteratorBase>
// 0x83481B98: Iterator<A32R32G32B32F, IteratorBase>
// 0x83481CC8: Iterator<rw::math::fpu::Vector4Template<unsigned char>, IteratorBase>
// 0x83481DF8: Iterator<rw::math::fpu::Vector4Template<float>, IteratorBase>
// 0x83481FC8: Iterator<rw::math::vpu::Vector4, IteratorBase>
// 0x83482538: Iterator<R8G8B8, IteratorBase>
// 0x83482668: Iterator<A32B32G32R32F, IteratorBase>
// 0x83484318: Iterator<DXNBase, IteratorBase>
// 0x83486458: Iterator<unsigned int, IteratorBase>
// 0x8348D4F8: Iterator<unsigned char, TiledIterator<2, 2>>
// 0x8348D688: Iterator<A8R8G8B8, TiledIterator<2, 2>>
// 0x8348D818: Iterator<A32R32G32B32F, TiledIterator<2, 2>>
// 0x8349AE58: Iterator<A8R8G8B8, TiledIterator<4, 4>>
template <typename T, typename Base>
inline TexelBlock::Iterator<T, Base>::Iterator(Image *image, int lockType, int traversalType)
    : Base(image, lockType, traversalType)
{
}

/**
  \brief Destroys the iterator; the base destructor unlocks the image.
*/
// 0x8345A1D8: Iterator<DXT1Base, IteratorBase>
// 0x8345A240: Iterator<DXT3Base, IteratorBase>
// 0x8345A2A8: Iterator<DXT5Base, IteratorBase>
// 0x8345A6A0: Iterator<unsigned char, TiledIterator<2, 2>>
// 0x8345A6E0: Iterator<unsigned char, IteratorBase>
// 0x8345A728: Iterator<A8R8G8B8, TiledIterator<2, 2>>
// 0x8345A768: Iterator<A8R8G8B8, IteratorBase>
// 0x8345A7D8: Iterator<A32R32G32B32F, TiledIterator<2, 2>>
// 0x8345A818: Iterator<A32R32G32B32F, IteratorBase>
// 0x8345A878: Iterator<rw::math::fpu::Vector4Template<unsigned char>, IteratorBase>
// 0x8345A910: Iterator<rw::math::fpu::Vector4Template<float>, IteratorBase>
// 0x8345A9A8: Iterator<rw::math::vpu::Vector4, IteratorBase>
// 0x8345A9F8: Iterator<R8G8B8, IteratorBase>
// 0x8345AA60: Iterator<A32B32G32R32F, IteratorBase>
// 0x8345AC78: Iterator<DXNBase, IteratorBase>
// 0x8345AE28: Iterator<A8R8G8B8, TiledIterator<4, 4>>
// 0x8345B8D8: Iterator<unsigned int, IteratorBase>
template <typename T, typename Base>
inline TexelBlock::Iterator<T, Base>::~Iterator()
{
}

/**
  \brief Tests whether two iterators are at the same texel.
  \param other  The iterator to compare with.
  \return       true when both point at the same texel (or both are past the end).
*/
// 0x8346D890: Iterator<A8R8G8B8, TiledIterator<4, 4>>
template <typename T, typename Base>
inline bool TexelBlock::Iterator<T, Base>::operator==(const TexelBlock::Iterator<T, Base> &other) const
{
    return other.mData.pixel == this->mData.pixel;
}

/**
  \brief Tests whether two iterators are at different texels.
  \param other  The iterator to compare with.
  \return       true when they point at different texels.
*/
// 0x8345A218: Iterator<DXT1Base, IteratorBase>
// 0x8345A280: Iterator<DXT3Base, IteratorBase>
// 0x8345A2E8: Iterator<DXT5Base, IteratorBase>
// 0x8345A7A8: Iterator<A8R8G8B8, IteratorBase>
// 0x8345AA38: Iterator<R8G8B8, IteratorBase>
// 0x8345AAA0: Iterator<A32B32G32R32F, IteratorBase>
// 0x8345ACB8: Iterator<DXNBase, IteratorBase>
// 0x8345AF08: Iterator<unsigned char, IteratorBase>
// 0x8345AF28: Iterator<A32R32G32B32F, IteratorBase>
// 0x8346D5A8: Iterator<unsigned char, TiledIterator<2, 2>>
// 0x8346D5C8: Iterator<A8R8G8B8, TiledIterator<2, 2>>
// 0x8346D5E8: Iterator<A32R32G32B32F, TiledIterator<2, 2>>
// 0x8346D8A8: Iterator<A8R8G8B8, TiledIterator<4, 4>>
template <typename T, typename Base>
inline bool TexelBlock::Iterator<T, Base>::operator!=(const TexelBlock::Iterator<T, Base> &other) const
{
    return other.mData.pixel != this->mData.pixel;
}

/**
  \brief Steps to the next texel (or tile) as Base does.
  \return  This iterator.
*/
// 0x8348D468: Iterator<DXT1Base, IteratorBase>
// 0x8348D498: Iterator<DXT3Base, IteratorBase>
// 0x8348D4C8: Iterator<DXT5Base, IteratorBase>
// 0x8348D628: Iterator<unsigned char, TiledIterator<2, 2>>
// 0x8348D658: Iterator<unsigned char, IteratorBase>
// 0x8348D7B8: Iterator<A8R8G8B8, TiledIterator<2, 2>>
// 0x8348D7E8: Iterator<A8R8G8B8, IteratorBase>
// 0x8348D948: Iterator<A32R32G32B32F, TiledIterator<2, 2>>
// 0x8348D978: Iterator<A32R32G32B32F, IteratorBase>
// 0x8348D9A8: Iterator<rw::math::fpu::Vector4Template<unsigned char>, IteratorBase>
// 0x8348D9D8: Iterator<rw::math::fpu::Vector4Template<float>, IteratorBase>
// 0x8349ADC8: Iterator<rw::math::vpu::Vector4, IteratorBase>
// 0x8349ADF8: Iterator<R8G8B8, IteratorBase>
// 0x8349AE28: Iterator<DXNBase, IteratorBase>
// 0x8349AF88: Iterator<A8R8G8B8, TiledIterator<4, 4>>
// 0x8349AFB8: Iterator<unsigned int, IteratorBase>
template <typename T, typename Base>
inline TexelBlock::Iterator<T, Base> &TexelBlock::Iterator<T, Base>::operator++()
{
    this->IncrementTexel();
    return *this;
}

/**
  \brief Gets the current texel.
  \return  The texel, as a T.
*/
// 0x8345A720: Iterator<unsigned char, IteratorBase>
// 0x8345A7C8: Iterator<A8R8G8B8, IteratorBase>
// 0x8345A858: Iterator<A32R32G32B32F, IteratorBase>
// 0x8345A8B8: Iterator<rw::math::fpu::Vector4Template<unsigned char>, IteratorBase>
// 0x8345A950: Iterator<rw::math::fpu::Vector4Template<float>, IteratorBase>
// 0x8345A9E8: Iterator<rw::math::vpu::Vector4, IteratorBase>
// 0x8345B918: Iterator<unsigned int, IteratorBase>
template <typename T, typename Base>
inline T &TexelBlock::Iterator<T, Base>::operator*()
{
    return *reinterpret_cast<T *>(this->mData.pixel);
}

/**
  \brief Gets the current texel for member access.
  \return  The address of the texel, as a T.
*/
// 0x8345A238: Iterator<DXT1Base, IteratorBase>
// 0x8345A2A0: Iterator<DXT3Base, IteratorBase>
// 0x8345A308: Iterator<DXT5Base, IteratorBase>
// 0x8345A7D0: Iterator<A8R8G8B8, IteratorBase>
// 0x8345A8C0: Iterator<rw::math::fpu::Vector4Template<unsigned char>, IteratorBase>
// 0x8345A9F0: Iterator<rw::math::vpu::Vector4, IteratorBase>
// 0x8345AA58: Iterator<R8G8B8, IteratorBase>
// 0x8345ACD8: Iterator<DXNBase, IteratorBase>
// 0x8345AF48: Iterator<A32R32G32B32F, IteratorBase>
template <typename T, typename Base>
inline T *TexelBlock::Iterator<T, Base>::operator->()
{
    return reinterpret_cast<T *>(this->mData.pixel);
}

/**
  \brief Gets a texel of the current mipmap level; positions outside the level are clamped to its
         edges.
  \param x  The column.
  \param y  The row.
  \return   The address of the texel.
*/
// 0x8346DF30
inline void *TexelBlock::RandomIterator::GetPixel(int x, int y) const
{
    // Positions outside the level are clamped to its edges.
    y = rw::math::fpu::Clamp(y, 0, mData.height - 1);
    x = rw::math::fpu::Clamp(x, 0, mData.width - 1);

    return &mData.mipmapLevelStart[mData.texelSize * x + mData.rowPitch * y];
}

/**
  \brief Gets a texel of the current mipmap level; positions outside the level are clamped to its
         edges.
  \param x            The column.
  \param y            The row.
  \param volumeSlice  The volume slice.
  \param cubeFace     The cube face.
  \return             The address of the texel.
*/
// 0x8346DF98
inline void *TexelBlock::RandomIterator::GetPixel(int x, int y, int volumeSlice, int cubeFace) const
{
    // Positions outside the level are clamped to its edges.
    cubeFace = rw::math::fpu::Clamp(cubeFace, 0, mData.numCubeFaces - 1);
    volumeSlice = rw::math::fpu::Clamp(volumeSlice, 0, mData.numVolumeSlices - 1);
    y = rw::math::fpu::Clamp(y, 0, mData.height - 1);
    x = rw::math::fpu::Clamp(x, 0, mData.width - 1);

    return &mData.mipmapLevelStart[mData.texelSize * x + mData.rowPitch * y +
                                   mData.volumeSlicePitch * volumeSlice + mData.cubeFacePitch * cubeFace];
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DETAIL_TEXELBLOCK_INL_H
