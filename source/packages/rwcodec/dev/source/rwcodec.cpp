// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Implementation of rw::core::codec::ICodec, the base class of the streaming codecs.

#include "rw/core/codec/icodec.h"

#include <stddef.h>     // NULL

namespace rw {
namespace core {
namespace codec {

// 0x833F7028
ICodec::ICodec(EA::Allocator::ICoreAllocator *allocator, unsigned int level)
: mAllocator(allocator), mReady(false), mLevel(level), mInputBytesAvailable(0),
  mOutputBytesAvailable(0), mOutputBytes(0), mInputBuffer(NULL),
  mOutputBuffer(NULL)
{
}

// 0x833F7068
ICodec::~ICodec()
{
    mInputBuffer = NULL;
    mOutputBuffer = NULL;
}

// 0x833F7088
void ICodec::SetInputBuffer(const void *in, unsigned int InputBufSize)
{
    mInputBuffer = in;
    mInputBytesAvailable = InputBufSize;
}

// 0x833F7098
void ICodec::SetOutputBuffer(void *out, unsigned int OuputBufSize)
{
    mOutputBuffer = out;
    mOutputBytesAvailable = OuputBufSize;
}

// 0x833F70A8
void ICodec::Reset()
{
    End();
    Init(mLevel);
}

// Clear all the base class values to 0.
// 0x833F70F8
void ICodec::ClearValues()
{
    mInputBytesAvailable = 0;
    mOutputBytesAvailable = 0;
    mOutputBytes = 0;

    mInputBuffer = NULL;
    mOutputBuffer = NULL;
}

} // namespace codec
} // namespace core
} // namespace rw
