// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::EncoderRegistry: the registry of encoder types (a list of EncoderDesc keyed by GUID) and the
/// factory that creates an Encoder of a registered type.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name is the Skate 2 PDB's (rwaudiocore 4.04.00 source\cmn\encoderregistry.cpp); the definition order
/// follows EAAudioCore's encoderregistry.cpp. The functions sit in three emission runs of the unit's alphabetical
/// order (0x83142540, 0x8316CC68, 0x8317E680), each after encoder.cpp's and encoderextendedfactory.cpp's. Names of
/// locals are reconstructions.

#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Creates the encoder registry of a system.
  \param pSystem  The audio system.
  \return         The registry, or 0 when the allocation failed.
*/
// 0x8317E680
EncoderRegistry *EncoderRegistry::CreateInstance(System *pSystem)
{
    EncoderRegistry *pThis;
    pSystem->New2(&pThis, 0);

    if (!pThis)
        return pThis;

    pThis->mpSystem = pSystem;
    return pThis;
}

/**
  \brief Frees the registry. The registered descriptors are static data of the encoders and stay as they are.
*/
// 0x8316CC68
void EncoderRegistry::Release()
{
    mpSystem->Delete(this);
}

/**
  \brief Finds a registered encoder type.
  \param guid  The encoder type's GUID.
  \return      Its descriptor (the handle EncoderFactory takes), or 0 when no type with that GUID is registered.
*/
// 0x83142540
EncoderRegistry::EncoderHandle EncoderRegistry::GetEncoderHandle(unsigned int guid)
{
    ListNode *pNext = mEncoderDescList.GetHead();
    while (pNext)
    {
        EncoderDesc *pEncoderDesc = GetEncoderDescFromNode(pNext);
        pNext = pNext->GetNext();
        if (pEncoderDesc->guid == guid)
            return pEncoderDesc;
    }
    return 0;
}

/**
  \brief Registers an encoder type, unless one with the same GUID is registered already.
  \param pEncoderDesc  The encoder type's descriptor.
  \return              The registered descriptor with that GUID (pEncoderDesc, or the one registered before).
*/
// 0x83142570
EncoderRegistry::EncoderHandle EncoderRegistry::RegisterEncoder(EncoderDesc *pEncoderDesc)
{
    ListNode *pNext = mEncoderDescList.GetHead();
    while (pNext)
    {
        EncoderDesc *pNode = GetEncoderDescFromNode(pNext);
        pNext = pNext->GetNext();
        if (pNode->guid == pEncoderDesc->guid)
            return pNode;
    }

    mEncoderDescList.Push(reinterpret_cast<ListNode *>(&pEncoderDesc->listNode));
    return pEncoderDesc;
}

/**
  \brief Creates an encoder of a registered type and gives it its system, channel count, sample rate and descriptor.
  \param encoderHandle  The encoder type (GetEncoderHandle, RegisterEncoder).
  \param numChannels    Number of channels.
  \param sampleRate     Sample rate in Hz.
  \param pSystem        The audio system.
  \return               The encoder, or 0 when the type's CreateInstance failed.
*/
// 0x831425E0
Encoder *EncoderRegistry::EncoderFactory(EncoderHandle encoderHandle, int numChannels, int sampleRate, System *pSystem)
{
    EncoderDesc *pEncoderDesc = static_cast<EncoderDesc *>(encoderHandle);

    Encoder *pEncoder = pEncoderDesc->CreateInstance(numChannels, sampleRate, pSystem);

    if (!pEncoder)
        return pEncoder;

    pEncoder->SetSystem(pSystem);
    pEncoder->SetChannels(numChannels);
    pEncoder->SetSampleRate(sampleRate);
    pEncoder->SetEncoderDesc(pEncoderDesc);

    return pEncoder;
}

} // namespace core
} // namespace audio
} // namespace rw
