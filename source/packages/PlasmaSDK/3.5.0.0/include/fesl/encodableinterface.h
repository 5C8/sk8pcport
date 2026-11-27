// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Encodable, the interface of objects that write themselves to an EncodingBuffer and read themselves back.

#ifndef FESL_ENCODABLEINTERFACE_H
#define FESL_ENCODABLEINTERFACE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class DecodingBuffer;
class EncodingBuffer;

/// An object the game manager can send in its messages (addresses, attribute maps): ToBuffer encodes it into an
/// EncodingBuffer, FromBuffer decodes it from a DecodingBuffer; both return the buffer's error code.
class Encodable
{
public:
    // 0x83256F70
    virtual ~Encodable()
    {
    }

    virtual int ToBuffer(EncodingBuffer &buf) const = 0;

    virtual int FromBuffer(const DecodingBuffer &buf) = 0;
};

} // namespace Fesl

#endif // FESL_ENCODABLEINTERFACE_H
