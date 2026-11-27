// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::AudioRenderable: construction and destruction of a block of decoded audio.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (the
/// constructor starts on Skate 2's line, rwmovie 3.01.01, which has the same file).

#include "rwmovie/renderable.h"
#include <stddef.h>

namespace rw {
namespace movie {



/// \brief Creates an empty block: no data, no samples, no sample format yet.
// 0x839CA980
AudioRenderable::AudioRenderable()
    : mData(NULL)
    , mSize(0)
    , mNumChannels(0)
    , mNumSamples(0)
    , mFormat(AUDIOFORMAT_MAXNUM)
{
}


/// \brief Destroys the block (the data belongs to the decoder that filled it).
// 0x839CA9A0
AudioRenderable::~AudioRenderable()
{
}

} // namespace movie
} // namespace rw
