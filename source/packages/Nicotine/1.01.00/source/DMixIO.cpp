// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DMixIO and DMix3DIO: a sound object's mixer ID and the input and output blocks it shares with the mixer.
/// The library shipped without debug info, so this file was rebuilt from the binary (names of locals are
/// reconstructions; the layout follows the Skate 2 PDB's lines, Nicotine 1.02.00).

#include "nicotine/dmixio.hpp"
#include "nicotine/NFSMixerDefines.hpp"
#include "nicotine/nfsmixshape.hpp"
#include "mixermembase.hpp"

namespace Nicotine {

/// Bit fields of a mixer ID: state, SFX object and instance number (SFXIN_OBJ_INDEX_MASK covers both).
enum
{
    kStateIDShift = 16,
    kStateIDMask = 0xFF,
    kSFXIDShift = 4,
    kSFXIDMask = 0x7F,
    kInstanceShift = 11,
    kInstanceMask = 0x1F,
    kOutputEnableSlot = 15     ///< Output block slot the mixer reads to mute (0) or play (1) the object.
};

// 0x831C0F40
DMixIO::DMixIO()
{
    m_pDMixInputBlock = NULL;
    m_pDMixOutputBlock = NULL;
}

// 0x831C0F70
DMixIO::~DMixIO()
{
}

/**
  \brief Sets one mix input of the object.
  \param idx    Input slot.
  \param input  Input value.
*/
// 0x831C0F80
void DMixIO::SetDMixInput(int idx, int input)
{
    if (m_pDMixInputBlock)
    {
        m_pDMixInputBlock[idx] = input;
    }
}

/**
  \brief Sets one mix input of the object from a float (truncated).
*/
// 0x831C0F98
void DMixIO::SetDMixInput(int idx, float input)
{
    SetDMixInput(idx, (int)input);
}

/**
  \brief Gets one mix input of the object.
  \return  The input, or 0 when the object has no input block.
*/
// 0x831C0FD8
int DMixIO::GetDMixInput(int idx)
{
    if (m_pDMixInputBlock)
    {
        return m_pDMixInputBlock[idx];
    }

    return 0;
}

/**
  \brief Gets one mix output of the object; two 16-bit outputs share each word of the output block.
  \param idx    Output slot.
  \param etype  What the output is: volumes, frequencies and depths are Q15 levels, pitch is in cents
                (returned as a 4.12 fixed-point multiplier), azimuth is 16 bits.
  \return       The output, or 0 when the object has no output block.
*/
// 0x831C0FF8
int DMixIO::GetDMixOutput(int idx, DMixIO::DMX_PRESET_TYPE etype)
{
    if (m_pDMixOutputBlock)
    {
        // Even slots are the low half of the word, odd slots the high half.
        int shift = (idx & 1) << 4;
        int outputs = m_pDMixOutputBlock[idx >> 1];

        switch (etype)
        {
        case DMX_VOL:
        case DMX_FREQ:
        case DMX_DEPTH:
            return (outputs >> shift) & 0x7FFF;

        case DMX_PITCH:
            return NFSMixShape::GetIntPitchMultFromCents((outputs >> shift) & 0xFFFF);

        case DMX_AZIM:
            return (outputs >> shift) & 0xFFFF;
        }
    }

    return 0;
}

// 0x831C1078
void DMixIO::TurnOffMixOutput()
{
    if (m_pDMixOutputBlock)
    {
        m_pDMixOutputBlock[kOutputEnableSlot] = 0;
    }
}

// 0x831C1090
void DMixIO::TurnOnMixOutput()
{
    if (m_pDMixOutputBlock)
    {
        m_pDMixOutputBlock[kOutputEnableSlot] = 1;
    }
}

// 0x831C10A8
unsigned int DMixIO::GetDMixID()
{
    return m_ID;
}

// 0x831C10B0
void DMixIO::SetDMixID(int nid)
{
    m_ID = nid;
}

// 0x831C10B8
int DMixIO::GetStateID()
{
    return (unsigned char)(m_ID >> kStateIDShift);
}

// 0x831C10C8
int DMixIO::GetSFX_ID()
{
    return (m_ID >> kSFXIDShift) & kSFXIDMask;
}

// 0x831C10D8
int DMixIO::GetInstanceNum()
{
    return (m_ID >> kInstanceShift) & kInstanceMask;
}

// 0x831C10E8
bool DMixIO::IsSFXObj()
{
    return (m_ID & MIX_OBJ_TYPE_MASK) == MIX_OBJ_TYPE_SFX;
}

// 0x831C1108
bool DMixIO::IsSFXControl()
{
    return (m_ID & MIX_OBJ_TYPE_MASK) != MIX_OBJ_TYPE_SFX;
}

// 0x831C1128
DMix3DIO::DMix3DIO()
{
}

// 0x831C1148
DMix3DIO::~DMix3DIO()
{
}

/**
  \brief Sets one 3D input: distances and velocity deltas are stored in hundredths, the rest truncated.
*/
// 0x831C1158
void DMix3DIO::SetDMixInput(int index, float value)
{
    switch (index)
    {
    case DIST_TO_PLAYER:
    case DIST_TO_CAMERA:
    case VEL_DELTA_CAR:
    case VEL_DELTA_CAM:
        DMixIO::SetDMixInput(index, (int)(value * 100.0f));
        break;

    case AZIM_TO_PLAYER:
    case AZIM_TO_CAMERA:
    case AZIM_UNUSED_04:
    case AZIM_UNUSED_05:
    case AZIM_UNUSED_06:
    case PREV_AZIM_TO_PLAYER:
    case PREV_AZIM_TO_CAMERA:
    case PREV_AZIM_TO_CAMDIR_CARPOS:
    case ROT_TO_CAMERA:
    case PLAYER_CAR_REF:
    case MAX_ROLLOFF_DIST:
    case RELATIVE_PARMS:
        DMixIO::SetDMixInput(index, (int)value);
        break;

    default:
        DMixIO::SetDMixInput(index, (int)value);
        break;
    }
}

} // namespace Nicotine
