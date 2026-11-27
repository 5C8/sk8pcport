// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DecoderRegistry, the system's list of registered decoder types and the factory that creates decoders by GUID.

#ifndef RW_AUDIO_CORE_DECODERREGISTRY_H
#define RW_AUDIO_CORE_DECODERREGISTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class Decoder;
class System;

/// The system's registry of decoder types: a list of DecoderDesc (registered by the runtime, the game and
/// the movie player), looked up by GUID to create Decoder and DecoderExtended instances. Owned by System.
class DecoderRegistry
{
    typedef void *DecoderHandle;
public:
    // In-class value (its storage comes from codegen.obj in the map; 2 read from 0x82002C88).
    static const unsigned int DEFAULT_SAMPLEBUFFER_MAXLOCKS = 2;
private:
    ListQueue mDecoderDescList;
    System *mpSystem;

public:
    void *RegisterDecoder(DecoderDesc *);

    void RegisterStandardRunTimeDecoders();

    void RegisterAllDecoders();

    void *GetDecoderHandle(unsigned int);

    Decoder *DecoderFactory(void *, unsigned int, unsigned int, System *);

    DecoderExtended *DecoderExtendedFactory(void *, unsigned int, unsigned int, System *);

private:
    friend class System;

    // 0x83128180
    DecoderRegistry()
    {
    }

    // not in the binary (inline, as in the rwaudiocore 2.11.00 reference)
    ~DecoderRegistry()
    {
    }

    // 0x83128198
    DecoderDesc *GetDecoderDescFromNode(ListNode *pNode)
    {
        // The node is the descriptor's listNode member.
        return reinterpret_cast<DecoderDesc *>(reinterpret_cast<char *>(pNode) - offsetof(DecoderDesc, listNode));
    }

    static DecoderRegistry *CreateInstance(System *);

    void Release();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERREGISTRY_H
