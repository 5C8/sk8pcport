// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::EncoderRegistry, the system's list of registered encoder types and the factory that creates encoders by GUID.

#ifndef RW_AUDIO_CORE_ENCODERREGISTRY_H
#define RW_AUDIO_CORE_ENCODERREGISTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class Encoder;
class System;

/// The system's registry of encoder types: a list of EncoderDesc (RegisterAllEncoders adds Xas1Enc and Pcm16BigEnc),
/// looked up by GUID. An encoder handle is the EncoderDesc itself; EncoderFactory and EncoderExtendedFactory create
/// an encoder through it and set the encoder's system, channel count, sample rate and descriptor. Created on demand
/// by System::GetEncoderRegistry.
class EncoderRegistry
{
public:
    typedef void *EncoderHandle;

private:
    ListQueue mEncoderDescList;
    System *mpSystem;

public:
    void RegisterAllEncoders();

    EncoderHandle GetEncoderHandle(unsigned int guid);

    Encoder *EncoderFactory(EncoderHandle encoderHandle, int numChannels, int sampleRate, System *pSystem);

    EncoderExtended *EncoderExtendedFactory(EncoderHandle encoderHandle, int numChannels, int sampleRate, System *pSystem);

    EncoderHandle RegisterEncoder(EncoderDesc *pEncoderDesc);

private:
    friend class System;

    // 0x83128268
    EncoderDesc *GetEncoderDescFromNode(ListNode *pNode)
    {
        // The node is the descriptor's listNode member.
        return reinterpret_cast<EncoderDesc *>(reinterpret_cast<char *>(pNode) - offsetof(EncoderDesc, listNode));
    }

    static EncoderRegistry *CreateInstance(System *pSystem);

    void Release();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_ENCODERREGISTRY_H
