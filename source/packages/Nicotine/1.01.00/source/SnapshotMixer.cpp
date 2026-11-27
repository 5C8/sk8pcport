// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Nicotine snapshot mixer: snapshot states, the choice of each channel's target and the volume lerps.
/// The library shipped without debug info, so this file was rebuilt from the binary (names of locals are
/// reconstructions or the Skate 2 PDB's; the definition order follows the Skate 2 PDB's lines, Nicotine 1.02.00).

#include "SnapshotMixer.h"
#include "mixermembase.hpp"
#include "NFSMixMap.hpp"
#include "nicotine/NFSMixerDefines.hpp"
#include "rw/core/stdc/string.h"

namespace Nicotine {

SnapshotMixer *SnapshotMixer::sMixer;

/// Bytes of a SnapshotChannelData that UpdateSnapshotChannelData copies (all but the reserved word).
enum { kSnapshotChannelDataCopySize = 12 };

// 0x831C17B8
void SnapshotMixer::Construct()
{
    meState = E_STATE_NOT_INITIALISED;
    mpSnapshotHdr = NULL;
    mpChannels = NULL;
    mpStatuses = NULL;
    miNumChannels = 0;
    miNumStatuses = 0;
    mbForceUpdate = false;
    sMixer = this;
    mbSnapshotOverride = false;
}

/**
  \brief Per-frame update: picks new channel targets when the active snapshots changed (or the data was
         edited), counts down timed snapshots and lerps the channels.
  \param lfTimeStep  Frame time.
*/
// 0x831C2210
void SnapshotMixer::Update(float lfTimeStep)
{
    if (meState == E_STATE_INITIALISED)
    {
        if (mbForceUpdate || ActiveSnapshotsChanged())
        {
            UpdateMixerTargets();
        }

        mbForceUpdate = false;

        for (int i = 0; i < miNumStatuses; ++i)
        {
            mpStatuses[i].Update(lfTimeStep);
        }

        for (int i = 0; i < miNumChannels; ++i)
        {
            mpChannels[i].Update(lfTimeStep);
        }
    }
}

/**
  \brief Takes the game's snapshot data: makes one status per snapshot and one channel per channel.
  \param lpSnapshotHdr  The snapshot data (a SnapshotHeader, then the snapshots' channel data).
*/
// 0x831C2330
void SnapshotMixer::InitSnapshots(SnapshotHeader *lpSnapshotHdr)
{
    if (meState == E_STATE_INITIALISED)
    {
        DestroySnapshots();
    }

    mpSnapshotHdr = lpSnapshotHdr;
    miNumChannels = lpSnapshotHdr->GetNumChannels();
    miNumStatuses = lpSnapshotHdr->GetNumSnapshots();

    if (miNumChannels > 0)
    {
        mpChannels = new ("SnapshotChannels") SnapshotChannel[miNumChannels]();

        for (int i = 0; i < miNumChannels; ++i)
        {
            mpChannels[i].Construct();
        }
    }

    if (miNumStatuses > 0)
    {
        mpStatuses = new ("SnapshotStatuses") SnapshotStatus[miNumStatuses]();

        for (int i = 0; i < miNumStatuses; ++i)
        {
            mpStatuses[i].Construct();
        }
    }

    meState = E_STATE_INITIALISED;
}

// 0x831C1D78
void SnapshotMixer::DestroySnapshots()
{
    if (meState == E_STATE_INITIALISED)
    {
        if (miNumChannels > 0)
        {
            delete[] mpChannels;
        }

        if (miNumStatuses > 0)
        {
            delete[] mpStatuses;
        }

        mpChannels = NULL;
        mpStatuses = NULL;
        miNumChannels = 0;
        miNumStatuses = 0;
        mpSnapshotHdr = NULL;
    }

    meState = E_STATE_NOT_INITIALISED;
}

// 0x831C17F0
void SnapshotMixer::TurnOffAllSnapshots()
{
    for (int i = 0; i < miNumStatuses; ++i)
    {
        mpStatuses[i].SetEnabled(false);
    }
}

/**
  \brief Turns a snapshot on or off (untimed); ignored while the override is on.
*/
// 0x831C1840
void SnapshotMixer::SetSnapshot(int liSnapshot, bool lbValue)
{
    if (!mbSnapshotOverride && meState == E_STATE_INITIALISED && liSnapshot < miNumStatuses)
    {
        mpStatuses[liSnapshot].SetEnabled(lbValue);
    }
}

/**
  \brief Turns a snapshot on for a time; ignored while the override is on.
*/
// 0x831C18B8
void SnapshotMixer::SetSnapshotTimed(int liSnapshot, float lfTime)
{
    if (!mbSnapshotOverride && meState == E_STATE_INITIALISED && liSnapshot < miNumStatuses)
    {
        mpStatuses[liSnapshot].SetEnabled(lfTime);
    }
}

// 0x831C1E10
bool SnapshotMixer::ActiveSnapshotsChanged() const
{
    bool lbChanged = false;

    for (int i = 0; i < miNumStatuses && !lbChanged; ++i)
    {
        if (mpStatuses[i].HasChanged())
        {
            lbChanged = true;
        }
    }

    return lbChanged;
}

/**
  \brief Gives every channel the target of the active snapshots: the loudest dominant one, or the quietest
         one when none of them is dominant for that channel.
*/
// 0x831C1E80
void SnapshotMixer::UpdateMixerTargets()
{
    int laiSnapshots[KI_MAX_SNAPSHOTS];
    int liNumActive = 0;

    for (int i = 0; i < miNumStatuses; ++i)
    {
        if (mpStatuses[i].IsEnabled())
        {
            laiSnapshots[liNumActive++] = i;
        }
    }

    if (liNumActive == 0)
    {
        return;
    }

    for (int liChannel = 0; liChannel < miNumChannels; ++liChannel)
    {
        int liBest = 0;
        bool lbDominant = false;

        for (int i = 0; i < liNumActive; ++i)
        {
            const SnapshotChannelData &lData = GetSnapshot(laiSnapshots[i])[liChannel];

            if (lbDominant)
            {
                if (lData.GetDominance() > 0 && lData.GetVolume() > GetSnapshot(laiSnapshots[liBest])[liChannel].GetVolume())
                {
                    liBest = i;
                }
            }
            else if (lData.GetDominance() > 0)
            {
                lbDominant = true;
                liBest = i;
            }
            else if (lData.GetVolume() < GetSnapshot(laiSnapshots[liBest])[liChannel].GetVolume())
            {
                liBest = i;
            }
        }

        mpChannels[liChannel].SetNewTarget(&GetSnapshot(laiSnapshots[liBest])[liChannel]);
    }
}

/**
  \brief The channel data of a snapshot (one SnapshotChannelData per channel, after the header).
*/
// 0x831C1900
SnapshotChannelData *SnapshotMixer::GetSnapshot(int liSnapshot) const
{
    return reinterpret_cast<SnapshotChannelData *>(mpSnapshotHdr + 1) + liSnapshot * miNumChannels;
}

// 0x831C2030
SnapshotChannelData *const SnapshotMixer::GetSnapshotChannel(int liSnapshot, int liMasterId) const
{
    int liIndex = GetSnapshotChannelIndex(liSnapshot, liMasterId);

    if (liIndex == KI_CHANNEL_NOT_FOUND)
    {
        return NULL;
    }

    return &GetSnapshot(liSnapshot)[liIndex];
}

/**
  \brief Finds a master channel in a snapshot.
  \return  The channel's index, or KI_CHANNEL_NOT_FOUND.
*/
// 0x831C1920
int SnapshotMixer::GetSnapshotChannelIndex(int liSnapshot, int liMasterId) const
{
    const SnapshotChannelData *lpData = GetSnapshot(liSnapshot);
    int liIndex = KI_CHANNEL_NOT_FOUND;

    if (lpData)
    {
        for (int i = 0; liIndex == KI_CHANNEL_NOT_FOUND && i < miNumChannels; ++i, ++lpData)
        {
            if (lpData->GetMasterId() == liMasterId)
            {
                liIndex = i;
            }
        }
    }

    return liIndex;
}

/**
  \brief Connects every channel to its master mix channel in the mix map (the first snapshot names them).
*/
// 0x831C2090
void SnapshotMixer::AttachToMixMap(NFSMixMap *lpMixMap)
{
    if (meState == E_STATE_INITIALISED && lpMixMap && miNumStatuses != 0)
    {
        const SnapshotChannelData *lpData = GetSnapshot(0);

        for (int i = 0; i < miNumChannels; ++i, ++lpData)
        {
            mpChannels[i].SetMasterMixChProc(lpMixMap->GetMasterMixChProc(GenerateMixchinFromMixchid(lpData->GetMasterId(), i)));
        }
    }
}

// 0x831C1978
bool SnapshotMixer::IsSnapshotActive(int liSnapshot) const
{
    if (meState == E_STATE_INITIALISED && miNumStatuses > 0 && mpStatuses[liSnapshot].IsEnabled())
    {
        return true;
    }

    return false;
}

/**
  \brief Turns the override on (saves every snapshot's state; SetSnapshot is then ignored) or off
         (restores the saved states).
*/
// 0x831C19B8
void SnapshotMixer::SetSnapshotOverride(bool lbValue)
{
    if (mbSnapshotOverride != lbValue)
    {
        if (lbValue)
        {
            for (int i = 0; i < miNumStatuses; ++i)
            {
                mpStatuses[i].Store();
            }
        }
        else
        {
            for (int i = 0; i < miNumStatuses; ++i)
            {
                mpStatuses[i].Restore();
            }
        }

        mbSnapshotOverride = lbValue;
    }
}

/**
  \brief Turns a snapshot on, also while the override is on.
*/
// 0x831C1AD0
void SnapshotMixer::TurnOnSnapshot(int liSnapshot)
{
    if (meState == E_STATE_INITIALISED && liSnapshot < miNumStatuses)
    {
        mpStatuses[liSnapshot].SetEnabled(true);
    }
}

/**
  \brief Replaces a snapshot's data for one channel (live editing) and forces new targets.
*/
// 0x831C2140
void SnapshotMixer::UpdateSnapshotChannelData(int liSnapshot, const SnapshotChannelData *lpData)
{
    SnapshotChannelData *lpChannelData = GetSnapshotChannel(liSnapshot, lpData->GetMasterId());

    if (lpChannelData)
    {
        rw::core::stdc::MemCopy(lpChannelData, lpData, kSnapshotChannelDataCopySize);
    }

    mbForceUpdate = true;
}

// 0x831C1B10
const SnapshotChannel *const SnapshotMixer::GetChannel(int liChannel) const
{
    if (miNumChannels > 0)
    {
        return &mpChannels[liChannel];
    }

    return NULL;
}

// 0x831C1B40
void SnapshotChannel::Construct()
{
    mfTimeThroughLerp = 0.0f;
    mi16NicotineVolume = 0;
    mi16SnapshotVolume = 0;
    mi16LerpStartVolume = 0;
    mpCurrentTarget = NULL;
    mpChProc = NULL;
}

/**
  \brief Starts a lerp from the current snapshot volume toward a new target.
*/
// 0x831C1B68
void SnapshotChannel::SetNewTarget(const SnapshotChannelData *lpTarget)
{
    mpCurrentTarget = lpTarget;
    mi16LerpStartVolume = mi16SnapshotVolume;
    mfTimeThroughLerp = 0.0f;
}

/**
  \brief Advances the lerp toward the target and writes the channel's volume (mixer volume plus snapshot
         volume, in the high half) to its map data; the target is dropped once its attack time has passed.
*/
// 0x831C1B88
void SnapshotChannel::Update(float lfTimeStep)
{
    if (mpCurrentTarget)
    {
        mfTimeThroughLerp += lfTimeStep;

        short li16Volume = mpCurrentTarget->GetVolume();
        float lfAttackTime = mpCurrentTarget->GetAttackTime();

        if (lfAttackTime > 0.0f)
        {
            li16Volume = (short)((li16Volume - mi16LerpStartVolume) * (mfTimeThroughLerp / lfAttackTime)) + mi16LerpStartVolume;
        }

        mi16SnapshotVolume = li16Volume;

        if (mpChProc)
        {
            mpChProc->pMixChData_S->pMapParams->MixData = (mi16NicotineVolume + mi16SnapshotVolume) << 16;
        }

        if (mfTimeThroughLerp > mpCurrentTarget->GetAttackTime())
        {
            mfTimeThroughLerp = 0.0f;
            mpCurrentTarget = NULL;
        }
    }
}

/**
  \brief Connects the channel to its master mix channel and takes the channel's mixer volume.
*/
// 0x831C1C50
void SnapshotChannel::SetMasterMixChProc(stMasterMixChProc *lpChProc)
{
    mpChProc = lpChProc;
    mi16NicotineVolume = (short)(lpChProc->pMixChData_S->pMapParams->MixData >> 16);
}

// 0x831C1C68
void SnapshotStatus::Construct()
{
    mfTimeRemaining = -1.0f;
    mu8Flags = 0;
}

/**
  \brief Per-frame update: remembers this frame's state and counts down a timed snapshot.
*/
// 0x831C1C80
void SnapshotStatus::Update(float lfTimeStep)
{
    SetPrevFrameEnabled(IsEnabled());

    if (mfTimeRemaining > 0.0f)
    {
        mfTimeRemaining -= lfTimeStep;

        if (mfTimeRemaining <= 0.0f)
        {
            SetEnabled(false);
        }
    }
}

} // namespace Nicotine
