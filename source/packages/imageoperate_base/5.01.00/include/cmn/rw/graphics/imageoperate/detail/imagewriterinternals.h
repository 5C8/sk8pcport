// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::WriterHandle: the state of an open image writer.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGEWRITERINTERNALS_H
#define RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGEWRITERINTERNALS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/psdmeta.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An open image writer: the writer module's id and function table, the output stream, the module's
/// own state, and the frame count and current frame of a multi-frame image.
class WriterHandle
{
    unsigned int mId;
    rw::core::filesys::IFileStream *mStream;
    void *mModuleState;
    unsigned int mCurrentFrame;
    unsigned int mFrameCount;
    ImageWriterVTable mVTable;

public:
    unsigned int GetModuleID() const;

    void SetModuleID(unsigned int id)
    {
        mId = id;
    }

    rw::core::filesys::IFileStream *GetStream() const
    {
        return mStream;
    }

    void SetStream(rw::core::filesys::IFileStream *stream)
    {
        mStream = stream;
    }

    ImageWriterVTable *GetVTable()
    {
        return &mVTable;
    }

    void *GetModuleState() const
    {
        return mModuleState;
    }

    void SetModuleState(void *state)
    {
        mModuleState = state;
    }

    unsigned int GetFrameCount() const
    {
        return mFrameCount;
    }

    void SetFrameCount(unsigned int framecount)
    {
        mFrameCount = framecount;
    }

    unsigned int GetCurrentFrame() const
    {
        return mCurrentFrame;
    }

    void SetCurrentFrame(unsigned int frame)
    {
        mCurrentFrame = frame;
    }
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DETAIL_IMAGEWRITERINTERNALS_H
