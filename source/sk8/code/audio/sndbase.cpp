// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::SndBase: run-time type info and the dynamic-mixer I/O of the audio sound objects.
#include "sndbase.hpp"

#include "audio/States/state_base.hpp"
#include "nicotine/nfsmixshape.hpp"

namespace Sk8 {
namespace Audio {

SndBase::TypeInfo SndBase::s_TypeInfo = { -1, "SndBase", NULL, NULL };
float SndBase::m_fDeltaTime;
float SndBase::m_fRunningTime;

/**
  \brief Returns the run-time type record of the object's class.
*/
// 0x828C1A20
SndBase::TypeInfo *SndBase::GetTypeInfo() const
{
    return &SndBase::s_TypeInfo;
}

/**
  \brief Makes an unconnected, disabled sound object and resets the shared frame times.
*/
// 0x828C1A30
SndBase::SndBase()
{
    m_refCount = 0;
    m_pStateBase = NULL;
    m_pDMixIO = NULL;
    m_pNextSFX = NULL;
    m_bIsEnabled = false;
    SndBase::m_fDeltaTime = 0.0;
    SndBase::m_fRunningTime = 0.0;
}

// 0x828C1B08
SndBase::~SndBase()
{
}

/**
  \brief Sets the dynamic-mixer I/O block the object drives.
*/
// 0x828C1B20
void SndBase::SetDMixIOPtr(Nicotine::DMixIO *pdmio)
{
    m_pDMixIO = pdmio;
}

/**
  \brief Returns whether the object has a mixer I/O with an input block.
*/
// 0x828C1B30
bool SndBase::IsMixInConnected()
{
    if (m_pDMixIO == NULL)
        return false;
    return m_pDMixIO->GetDMixInputPtr() != NULL;
}

/**
  \brief Returns whether the object has a mixer I/O with an output block.
*/
// 0x828C1B68
bool SndBase::IsMixOutConnected()
{
    if (m_pDMixIO == NULL)
        return false;
    return m_pDMixIO->GetDMixOutputPtr() != NULL;
}

/**
  \brief Reads one mixer output value of the object.
  \param idx    Output index; two 16-bit outputs share a word, the odd index in the high half.
  \param etype  What the output is: volume, frequency and depth are 15-bit values, pitch is given in
                cents and returned as an integer pitch multiplier, azimuth is a 16-bit angle.
  \return       The value, or 0 when the object has no output block.
*/
// 0x828C1BA0
int SndBase::GetDMixOutput(int idx, Nicotine::DMixIO::DMX_PRESET_TYPE etype)
{
    Nicotine::DMixIO *dmixIO = m_pDMixIO;
    if (dmixIO == NULL)
        return 0;

    int *mixOutputs = dmixIO->GetDMixOutputPtr();
    if (mixOutputs == NULL)
        return 0;

    int shift = (idx & 1) << 4;
    int outputWord = mixOutputs[idx >> 1];
    switch (etype)
    {
        case Nicotine::DMixIO::DMX_VOL:
        case Nicotine::DMixIO::DMX_FREQ:
        case Nicotine::DMixIO::DMX_DEPTH:
            return (outputWord >> shift) & kDMixInputMax;
        case Nicotine::DMixIO::DMX_PITCH:
            return NFSMixShape::GetIntPitchMultFromCents((unsigned short)(outputWord >> shift));
        case Nicotine::DMixIO::DMX_AZIM:
            return (unsigned short)(outputWord >> shift);
        default:
            return 0;
    }
}

/**
  \brief Returns the name of the object's class.
*/
// 0x828C1C50
const char *SndBase::GetTypeName() const
{
    return SndBase::s_TypeInfo.typeName;
}

/**
  \brief Returns whether the object's class is exactly the given one.
*/
// 0x828C1C68
bool SndBase::IsOfExactType(const SndBase::TypeInfo *typeInfo) const
{
    return typeInfo == GetTypeInfo();
}

/**
  \brief Returns whether the object's class is the given one or derives from it.
*/
// 0x828C1CC0
bool SndBase::IsOfType(const SndBase::TypeInfo *typeInfo) const
{
    const SndBase::TypeInfo *objectType = GetTypeInfo();
    while (objectType != typeInfo)
    {
        objectType = objectType->baseTypeInfo;
        if (objectType == NULL)
            return false;
    }
    return true;
}

/**
  \brief Sets the audio state the object belongs to.
*/
// 0x828C1D40
void SndBase::SetupSFX(CSTATE_Base *StateBase)
{
    m_pStateBase = StateBase;
}

} // namespace Audio
} // namespace Sk8
