// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Nicotine snapshot mixer: mix snapshots (per master channel target volumes) that the game turns on and off,
/// and the per-channel lerp toward the winning snapshot's volume.
/// The library shipped without debug info, so this header was rebuilt from the binary (layout from the
/// code, names from the Skate 2 PDB, Nicotine 1.02.00, which has the same classes).

#ifndef NICOTINE_SNAPSHOTMIXER_H
#define NICOTINE_SNAPSHOTMIXER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "nicotine/NFSMixerDefines.hpp"
#include "mixermembase.hpp"

class NFSMixMap;
class NFSLiveLink;

namespace Nicotine {

/// Header of the snapshot data the game loads (IDynamicMixer::InitSnapshots): the number of snapshots and
/// channels, followed by each snapshot's SnapshotChannelData for every channel.
class SnapshotHeader
{
    int miNumSnapshots;
    int miNumChannels;
    int maiPad[2];

public:
    // 0x831C15F0
    int GetNumSnapshots() const
    {
        return miNumSnapshots;
    }

    // 0x831C15F8
    int GetNumChannels() const
    {
        return miNumChannels;
    }
};

/// One snapshot's target for one master channel: the channel's mix channel ID, its dominance (high half of
/// miParams) and volume (low half), and the attack time of the lerp toward it.
class SnapshotChannelData
{
    int miMasterId;
    int miParams;
    float mfAttackTime;
    int miReserved0;

public:
    // 0x831C1600
    int GetMasterId() const
    {
        return miMasterId;
    }

    // 0x831C1608
    short GetDominance() const
    {
        return (short)(miParams >> 16);
    }

    // 0x831C1610
    short GetVolume() const
    {
        return (short)miParams;
    }

    // 0x831C1620
    float GetAttackTime() const
    {
        return mfAttackTime;
    }
};

/// Whether a snapshot is on (with an optional time left), was on last frame, and was on before the
/// override (SnapshotMixer::SetSnapshotOverride) saved it.
class SnapshotStatus : public MixerMemBase
{
public:
    /// Bits of mu8Flags.
    enum eStatus
    {
        E_STATUS_ENABLED = 0,
        E_STATUS_ENABLED_PREV_FRAME = 1,
        E_STATUS_ENABLED_PRE_OVERRIDE = 2,
    };

private:
    float mfTimeRemaining;
    unsigned char mu8Flags;

public:
    void Construct();

    void Update(float lfTimeStep);

    // 0x831C1D40
    bool HasChanged() const
    {
        bool lbPrevFrameEnabled = false;

        if (mu8Flags & (1 << E_STATUS_ENABLED_PREV_FRAME))
        {
            lbPrevFrameEnabled = true;
        }

        return IsEnabled() != lbPrevFrameEnabled;
    }

    // 0x831C16D8
    void SetEnabled(float lfTime)
    {
        mfTimeRemaining = lfTime;
        mu8Flags |= 1 << E_STATUS_ENABLED;
    }

    // 0x831C1640
    void SetEnabled(bool lbValue)
    {
        if (lbValue)
        {
            mu8Flags |= 1 << E_STATUS_ENABLED;
        }
        else
        {
            mu8Flags &= ~(1 << E_STATUS_ENABLED);
        }

        mfTimeRemaining = -1.0f;
    }

    // 0x831C16F0
    bool IsEnabled() const
    {
        return (mu8Flags & (1 << E_STATUS_ENABLED)) != 0;
    }

    /**
      \brief Saves the state before an override: a timed snapshot is turned off first.
    */
    // 0x831C1700
    void Store()
    {
        if (mfTimeRemaining > 0.0f)
        {
            SetEnabled(false);
        }

        SetPreOverrideEnabled(IsEnabled());
    }

    /**
      \brief Restores the state saved by Store (untimed).
    */
    // 0x831C1758
    void Restore()
    {
        bool lbPreOverrideEnabled = false;

        if (mu8Flags & (1 << E_STATUS_ENABLED_PRE_OVERRIDE))
        {
            lbPreOverrideEnabled = true;
        }

        SetEnabled(lbPreOverrideEnabled);
    }

private:
    // 0x831C1678
    void SetPrevFrameEnabled(bool lbValue)
    {
        if (lbValue)
        {
            mu8Flags |= 1 << E_STATUS_ENABLED_PREV_FRAME;
        }
        else
        {
            mu8Flags &= ~(1 << E_STATUS_ENABLED_PREV_FRAME);
        }
    }

    // 0x831C16A8
    void SetPreOverrideEnabled(bool lbValue)
    {
        if (lbValue)
        {
            mu8Flags |= 1 << E_STATUS_ENABLED_PRE_OVERRIDE;
        }
        else
        {
            mu8Flags &= ~(1 << E_STATUS_ENABLED_PRE_OVERRIDE);
        }
    }
};

/// A master channel under snapshot control: the channel's mixer volume, the snapshot's (lerped) volume
/// and the target being lerped toward; the sum is written to the channel's map data.
class SnapshotChannel : public MixerMemBase
{
    stMasterMixChProc *mpChProc;
    const SnapshotChannelData *mpCurrentTarget;
    float mfTimeThroughLerp;
    short mi16NicotineVolume;
    short mi16SnapshotVolume;
    short mi16LerpStartVolume;

public:
    void Construct();

    void SetNewTarget(const SnapshotChannelData *lpTarget);

    void Update(float lfTimeStep);

    void SetMasterMixChProc(stMasterMixChProc *lpChProc);

    // 0x831C2568
    short GetSnapshotVolume() const
    {
        return mi16SnapshotVolume;
    }

    // 0x831C2570
    stMasterMixChProc *GetMasterChProc() const
    {
        return mpChProc;
    }
};

/// The snapshot mixer (one instance, sMixer): the loaded snapshot data, one SnapshotStatus per snapshot and
/// one SnapshotChannel per channel. Each update picks, for every channel, the target of the active
/// snapshots (dominant ones first) and lerps the channel toward it.
class SnapshotMixer : public MixerMemBase
{
public:
    enum eState
    {
        E_STATE_INVALID = 0,
        E_STATE_NOT_INITIALISED = 1,
        E_STATE_INITIALISED = 2,
    };

    // NFSLiveLink::RefreshMap reads mpSnapshotHdr (the PDB has no accessor for it; friends are not in the PDB).
    friend class ::NFSLiveLink;

private:
    static const int KI_MAX_SNAPSHOTS = 64;
    static const int KI_CHANNEL_NOT_FOUND = -1;
    static SnapshotMixer *sMixer;

    SnapshotHeader *mpSnapshotHdr;
    SnapshotMixer::eState meState;
    SnapshotChannel *mpChannels;
    SnapshotStatus *mpStatuses;
    int miNumChannels;
    int miNumStatuses;
    bool mbForceUpdate;
    bool mbSnapshotOverride;

public:
    void Construct();

    void Update(float lfTimeStep);

    void InitSnapshots(SnapshotHeader *lpSnapshotHdr);

    void DestroySnapshots();

    void TurnOffAllSnapshots();

    void SetSnapshot(int liSnapshot, bool lbValue);

    void SetSnapshotTimed(int liSnapshot, float lfTime);

    void SetSnapshotOverride(bool lbValue);

    void TurnOnSnapshot(int liSnapshot);

    void UpdateSnapshotChannelData(int liSnapshot, const SnapshotChannelData *lpData);

    void AttachToMixMap(NFSMixMap *lpMixMap);

    // 0x831C2548
    int GetNumSnapshots() const
    {
        return miNumStatuses;
    }

    // 0x831C2550
    int GetNumChannels() const
    {
        return miNumChannels;
    }

    const SnapshotChannel *const GetChannel(int liChannel) const;

    // 0x831C2558
    static SnapshotMixer *GetInstance()
    {
        return sMixer;
    }

    bool IsSnapshotActive(int liSnapshot) const;

private:
    bool ActiveSnapshotsChanged() const;

    void UpdateMixerTargets();

    SnapshotChannelData *GetSnapshot(int liSnapshot) const;

    SnapshotChannelData *const GetSnapshotChannel(int liSnapshot, int liMasterId) const;

    int GetSnapshotChannelIndex(int liSnapshot, int liMasterId) const;

    /**
      \brief The mix channel input ID of a master channel: its state (bits 8-15 of the mix channel ID,
             moved to 16-23), its channel type bit and the channel's index.
    */
    // 0x831C1628
    int GenerateMixchinFromMixchid(int liMixchid, int liIndex) const
    {
        return MIX_OBJ_TYPE_MIXCH | ((liMixchid << 8) & MIXCHIN_STATE_MASK) | (liMixchid & MIXCHID_MIXCH_TYPE_MASK) | liIndex;
    }
};

} // namespace Nicotine

#endif // NICOTINE_SNAPSHOTMIXER_H
