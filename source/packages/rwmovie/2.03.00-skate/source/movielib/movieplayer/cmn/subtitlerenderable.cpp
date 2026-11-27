// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::SubtitleRenderable: construction and destruction of a decoded subtitle.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (Skate It, rwmovie
/// 3.01.01, has the same file).

#include "rwmovie/renderable.h"
#include <stddef.h>

namespace rw {
namespace movie {

/// \brief Creates an empty subtitle: no text, not shown on any frame (frame numbers -1), not ready to render.
// 0x839D4A60
SubtitleRenderable::SubtitleRenderable()
{
    mData = NULL;
    mDataW = NULL;
    mLength = 0;
    mStartFrameNumber = -1;
    mEndFrameNumber = -1;
    mIsReadyToRender = false;
}


/// \brief Destroys the subtitle (the text belongs to the decoder that filled it).
// 0x839D4A88
SubtitleRenderable::~SubtitleRenderable()
{
}

} // namespace movie
} // namespace rw
