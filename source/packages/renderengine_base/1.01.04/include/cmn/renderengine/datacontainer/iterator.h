// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::IteratorWrite: a write cursor over a memory range (the state buffers are recorded
/// with it), and rwgConvert/rwgConvertWrite, which store values in a data container.

#ifndef RENDERENGINE_DATACONTAINER_ITERATOR_H
#define RENDERENGINE_DATACONTAINER_ITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>

namespace renderengine {

/**
\brief Convert a value to the form a data container stores: on Xbox 360 a plain copy, the
container having the native byte order.
\param destination  Where the value goes.
\param source       The value.
*/
// 0x833FFE98: unsigned int
// 0x833FFF40: RenderTargetState::TargetID
// 0x833FFF50: StateBuffer::SamplerParameters
// 0x833FFF68: const VertexProgramState *
// 0x833FFF78: const ProgramBuffer *
// 0x833FFF88: StateBuffer::CommandToken
// 0x833FFF98: const RenderTargetState *
// 0x833FFFA8: const BlendState *
// 0x833FFFB8: const DepthStencilState *
// 0x833FFFC8: const RasterizerState *
// 0x833FFFD8: const ProgramVariableState *
template <typename T>
inline void rwgConvert(T &destination, const T &source)
{
    destination = source;
}

/**
\brief Store a value at a write position and step the position past it.
\param ptr     The write position; advanced by sizeof(DestinationType).
\param source  The value.
*/
// 0x833FFF20: unsigned int, unsigned int
// 0x83404D60: RenderTargetState::TargetID, RenderTargetState::TargetID
// 0x83404D80: StateBuffer::SamplerParameters, StateBuffer::SamplerParameters
// 0x83404DA8: const VertexProgramState *, const VertexProgramState *
// 0x83404DC8: const ProgramBuffer *, const ProgramBuffer *
// 0x83404DE8: StateBuffer::CommandToken, StateBuffer::CommandToken
// 0x83404E08: const RenderTargetState *, const RenderTargetState *
// 0x83404E28: const BlendState *, const BlendState *
// 0x83404E48: const DepthStencilState *, const DepthStencilState *
// 0x83404E68: const RasterizerState *, const RasterizerState *
// 0x83404E88: const ProgramVariableState *, const ProgramVariableState *
template <typename DestinationType, typename SourceType>
inline void rwgConvertWrite(void *&ptr, const SourceType &source)
{
    rwgConvert(*static_cast<DestinationType *>(ptr), source);
    ptr = static_cast<DestinationType *>(ptr) + 1;
}

/// A write cursor over a memory range: mLow is the start, mCurrent the next write position, and mHigh
/// the last position a 4-byte word still fits at (the end of the range minus 4).
class IteratorWrite
{
    void *mCurrent;
    void *mHigh;
    void *mLow;

public:
    void GetReadAddresses(const void *&, const void *&) const;

    /**
    \brief The part of the range written so far.
    \param low   Receives the start of the range.
    \param high  Receives the write position (the end of what was written).
    */
    // 0x833F9700
    void GetWriteAddresses(void *&low, void *&high) const
    {
        low = mLow;
        high = mCurrent;
    }

    /**
    \brief Whether the range is full (no room left for another 4-byte word).
    \return true when it is full.
    */
    // 0x833F9718
    bool IsFull() const
    {
        return mHigh < mCurrent;
    }

    void SetReadAddresses(const void *, const void *);

    /**
    \brief Start writing a new range.
    \param low   Start of the range.
    \param high  End of the range.
    */
    // 0x83400058
    void SetWriteAddresses(void *low, void *high)
    {
        mCurrent = low;
        mLow = low;
        mHigh = static_cast<char *>(high) - 4;
    }

    /**
    \brief Write a value at the write position and step past it.
    \param value  The value.
    */
    // 0x83404D08: unsigned int
    // 0x834071C8: RenderTargetState::TargetID
    // 0x834071E0: StateBuffer::SamplerParameters
    // 0x83407200: const VertexProgramState *
    // 0x83407218: const ProgramBuffer *
    // 0x83407230: StateBuffer::CommandToken
    // 0x83407248: const RenderTargetState *
    // 0x83407260: const BlendState *
    // 0x83407278: const DepthStencilState *
    // 0x83407290: const RasterizerState *
    // 0x834072A8: const ProgramVariableState *
    template <typename T>
    void Write(const T &value)
    {
        // Through a local copy of the write position: the binary loads mCurrent once and stores the
        // stepped position back after the value (rwgConvertWrite itself re-reads the position).
        void *current = mCurrent;
        rwgConvertWrite<T, T>(current, value);
        mCurrent = current;
    }

    /**
    \brief Write a block of bytes at the write position and step past it.
    \param source  The bytes.
    \param size    How many there are.
    */
    // 0x83400070
    void Write(const void *source, unsigned int size)
    {
        memcpy(mCurrent, source, size);
        mCurrent = static_cast<char *>(mCurrent) + size;
    }

    void AddOffset(int);
};

} // namespace renderengine

#endif // RENDERENGINE_DATACONTAINER_ITERATOR_H
