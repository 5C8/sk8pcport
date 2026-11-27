// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Nicotine DMixIO and IDynamicMixer: the mix value blocks a sound object shares with the dynamic mixer, and the mixer's interface.

#ifndef NICOTINE_DMIXIO_HPP
#define NICOTINE_DMIXIO_HPP

#if defined _MSC_VER
    #pragma once
#endif

class NFSLiveLink;
class NFSMixMaster;

namespace rw {
class IResourceAllocator;
}

namespace Nicotine {

class SnapshotMixer;

/// Debug print selection of the dynamic mixer (IDynamicMixer::SetDebugPrintStatus): bit flags.
enum eDMXDEBUGPRINT
{
    DMX_DBG_PRINT_NONE = 0,
    DMX_DBG_PRINT_ALL = -1,
    DMX_DBG_ALLOC = 1,
    DMX_DBG_CREATE_MASTER = 2,
    DMX_DBG_CREATE_SUB = 4,
    DMX_DBG_CREATE_MIXCTL = 8,
    DMX_DBG_CREATE_EVT = 16,
    DMX_DBG_CREATE_3D = 32,
    DMX_DBG_CONNECT = 64,
    DMX_DBG_ALLOC_PARSE = 128,
    DMX_DBG_DMIXIO_PARSE = 256,
};

/// A sound object's (or sound control's) link to the dynamic mixer: its mixer ID (state, SFX and
/// instance numbers) and the blocks of mix input and output values it shares with the mixer.
class DMixIO
{
public:
    enum DMX_PRESET_TYPE
    {
        DMX_VOL = 0,
        DMX_PITCH = 1,
        DMX_FREQ = 2,
        DMX_AZIM = 3,
        DMX_DEPTH = 4,
    };

private:
    unsigned int m_ID;
    int *m_pDMixInputBlock;
    int *m_pDMixOutputBlock;

public:
    DMixIO();

    virtual ~DMixIO();

    unsigned int GetDMixID();

    void SetDMixID(int);

    int GetStateID();

    int GetSFX_ID();

    int GetInstanceNum();

    bool IsSFXObj();

    bool IsSFXControl();

    virtual void SetDMixInput(int, int);

    virtual void SetDMixInput(int, float);

    virtual int GetDMixInput(int);

    virtual int GetDMixOutput(int, DMixIO::DMX_PRESET_TYPE);

    virtual void TurnOffMixOutput();

    virtual void TurnOnMixOutput();

    // 0x831C0F60
    virtual void SetDMixInputPtr(int *ptr)
    {
        m_pDMixInputBlock = ptr;
    }

    // 0x831C0F68
    virtual void SetDMixOutputPtr(int *ptr)
    {
        m_pDMixOutputBlock = ptr;
    }

    // 0x828B8138
    int *GetDMixInputPtr()
    {
        return m_pDMixInputBlock;
    }

    // 0x828B8148
    int *GetDMixOutputPtr()
    {
        return m_pDMixOutputBlock;
    }
};

/// A DMixIO of a positional (3D) sound: SetDMixInput scales its distance and velocity inputs to
/// hundredths before storing them.
class DMix3DIO : public DMixIO
{
public:
    /// Slots of the 3D position inputs the mixer client supplies for a positional voice: distances and
    /// azimuths to the player and camera (with the previous azimuths), rotation to the camera, player car
    /// reference, maximum rolloff distance, velocity deltas and relative parameters.
    enum eTP3DPosInputs
    {
        DIST_TO_PLAYER = 0,
        DIST_TO_CAMERA = 1,
        AZIM_TO_PLAYER = 2,
        AZIM_TO_CAMERA = 3,
        AZIM_UNUSED_04 = 4,
        AZIM_UNUSED_05 = 5,
        AZIM_UNUSED_06 = 6,
        PREV_AZIM_TO_PLAYER = 7,
        PREV_AZIM_TO_CAMERA = 8,
        PREV_AZIM_TO_CAMDIR_CARPOS = 9,
        ROT_TO_CAMERA = 10,
        PLAYER_CAR_REF = 11,
        MAX_ROLLOFF_DIST = 12,
        VEL_DELTA_CAR = 13,
        VEL_DELTA_CAM = 14,
        RELATIVE_PARMS = 15,
    };

    DMix3DIO();

    virtual ~DMix3DIO();

    virtual void SetDMixInput(int, float);
};

/// The dynamic mixer's interface: makes the mix map (master, sub mixes, snapshots), connects the
/// DMixIO of sound objects to it and runs it every frame; the game's mixer derives from it.
class IDynamicMixer
{
public:
    /// What CreateInstance makes the mixer with: debug print selection, number of mix states and
    /// the allocator of the mixer's memory.
    struct MAP_CREATE_PARAMS
    {
        int mPrintSelect;
        int NumMixStates;
        rw::IResourceAllocator *MixerAllocator;

        MAP_CREATE_PARAMS();
    };

    // NFSLiveLink::RefreshMap reads mpSnapshot (the PDB has no accessor for it; friends are not in the PDB).
    friend class ::NFSLiveLink;

protected:
    int miCamState;
    NFSMixMaster *mMixMaster;
    NFSLiveLink *mLiveLink;
    IDynamicMixer::MAP_CREATE_PARAMS mCreateParams;
    SnapshotMixer *mpSnapshot;

public:
    IDynamicMixer();

    virtual ~IDynamicMixer();

    virtual bool ConnectDMixIO(DMixIO *) = 0;

    virtual int GetStateCount(int) = 0;

    virtual int DMixPrintf(const char *, ...) = 0;

    void CreateInstance(IDynamicMixer::MAP_CREATE_PARAMS &);

    void InitMap(int *);

    void ProcessMixMap(float);

    void DestroyMap();

    void InitSnapshots(void *);

    void SetSnapshot(int, bool);

    void SetSnapshotTimed(int, float);

    DMixIO *GetDMixIO(int, int, int, int);

    void SetCameraState(int);

    void SetDebugPrintStatus(eDMXDEBUGPRINT);
};


} // namespace Nicotine

#endif // NICOTINE_DMIXIO_HPP
