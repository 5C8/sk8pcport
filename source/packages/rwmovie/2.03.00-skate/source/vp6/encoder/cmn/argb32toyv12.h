// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::ARGB32ToYV12: the ARGB32 to YV12 frame converter of the VP6 video encoder.
/// The rwmovie library shipped without debug info, so this header was rebuilt from the binary (Skate 2, rwmovie
/// 3.01.01, lists it next to argb32toyv12.cpp; class layout from the Skate 2 PDB, 44 bytes, which the Skate 1 code
/// uses at the same offsets).

#ifndef RWMOVIE_VP6_ENCODER_ARGB32TOYV12_H
#define RWMOVIE_VP6_ENCODER_ARGB32TOYV12_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/comp_interface.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace rw {
namespace movie {

struct ARGB32;
struct VideoFrame;

/// Converts ARGB32 video frames to the YV12 frame the VP6 encoder takes: it is that frame (its YUV_INPUT_BUFFER_CONFIG
/// base describes the three planes of one buffer it allocates for the frame size it is created with).
class ARGB32ToYV12 : public YUV_INPUT_BUFFER_CONFIG
{
    EA::Allocator::ICoreAllocator *mAllocator;
    unsigned char *mYUVBuffer;

public:
    ARGB32ToYV12(EA::Allocator::ICoreAllocator *allocator, unsigned int width, unsigned int height);

    ~ARGB32ToYV12();

    void Convert(VideoFrame &frame);

private:
    void AllocateBuffers(unsigned int width, unsigned int height);

    void FreeBuffers();

    void CC_RGB32toYV12_C(ARGB32 *RGBABuffer, int ImageWidth, int ImageHeight, unsigned char *YBuffer, unsigned char *UBuffer,
                          unsigned char *VBuffer, int SrcPitch, int DstPitch);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_VP6_ENCODER_ARGB32TOYV12_H
