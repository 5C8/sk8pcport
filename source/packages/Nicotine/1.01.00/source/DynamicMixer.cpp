// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IDynamicMixer: creates the mixer's master, snapshot mixer and live link and forwards the game's calls to them.
/// The library shipped without debug info, so this file was rebuilt from the binary (names of locals are
/// reconstructions or the Skate 2 PDB's; the definition order follows the Skate 2 PDB's lines, Nicotine 1.02.00).

#include "nicotine/dynamicmixer.hpp"
#include "SnapshotMixer.h"
#include "NFSLiveLink.hpp"
#include "nicotine/NFSMixerDefines.hpp"
#include "NFSMixMaster.hpp"
#include "mixermembase.hpp"

// Storage of the library's in-class constants (the linker map puts all five in DynamicMixer.obj).
const int Nicotine::SnapshotMixer::KI_MAX_SNAPSHOTS;
const int Nicotine::SnapshotMixer::KI_CHANNEL_NOT_FOUND;
const unsigned int NFSLiveLink::KU_BUFFER_SIZE;
const int NFSLiveLink::KI_DATA_TERMINATOR;
const int NFSLiveLink::KI_MAX_VOLUME_WRITES;

namespace Nicotine {

// 0x831C0180
IDynamicMixer::IDynamicMixer()
{
    mMixMaster = NULL;
    mLiveLink = NULL;
    mpSnapshot = NULL;
    miCamState = -1;
}

/**
  \brief Creates the mixer: sets the allocator of its memory, then makes the master, the snapshot mixer and
         the live link.
  \param createparams  Allocator and number of mix states.
*/
// 0x831C0590
void IDynamicMixer::CreateInstance(IDynamicMixer::MAP_CREATE_PARAMS &createparams)
{
    MixerMemBase::SetAllocator(createparams.MixerAllocator);

    mMixMaster = new ("NFSMixMaster") NFSMixMaster;
    mMixMaster->SetNumStates(createparams.NumMixStates);

    mpSnapshot = new ("SnapshotMixer") SnapshotMixer();
    mpSnapshot->Construct();

    mLiveLink = new ("NFSLiveLink") NFSLiveLink(this);
}

/**
  \brief Makes the main mix map from the game's map data and attaches the snapshots to it.
  \param pData  The map data.
*/
// 0x831C01B8
void IDynamicMixer::InitMap(int *pData)
{
    if (mMixMaster)
    {
        mMixMaster->CreateMainMainMap(pData, NULL);
        mMixMaster->AssignSFXCallbacks(this);
        mMixMaster->InitMixMap();

        if (mpSnapshot)
        {
            mpSnapshot->AttachToMixMap(mMixMaster->m_pMainMixMap);
        }
    }
}

/**
  \brief Per-frame update: live link, snapshots, then the mix map.
  \param dt  Frame time.
*/
// 0x831C0220
void IDynamicMixer::ProcessMixMap(float dt)
{
    if (mLiveLink)
    {
        mLiveLink->ProcessLiveLink(mpSnapshot, dt);
    }

    if (mpSnapshot)
    {
        mpSnapshot->Update(dt);
    }

    if (mMixMaster)
    {
        mMixMaster->ProcessMixMap(dt, miCamState);
    }
}

// 0x831C0298
void IDynamicMixer::DestroyMap()
{
    if (mMixMaster)
    {
        mMixMaster->DestroyMainMainMap();
    }

    if (mpSnapshot)
    {
        mpSnapshot->DestroySnapshots();
    }
}

// 0x831C06F0
IDynamicMixer::~IDynamicMixer()
{
    delete mMixMaster;
    delete mpSnapshot;
    delete mLiveLink;
}

/**
  \brief The DMixIO of an object; the game's mixer (AudioSystem) supplies them, the base has none.
*/
// 0x831C02E0
DMixIO *IDynamicMixer::GetDMixIO(int, int, int, int)
{
    return NULL;
}

// 0x831C02E8
void IDynamicMixer::SetCameraState(int camState)
{
    miCamState = camState;
}

// 0x831C02F0
void IDynamicMixer::SetDebugPrintStatus(eDMXDEBUGPRINT printSelect)
{
    dmxdbgprintctl = printSelect;
}

/**
  \brief Takes the game's snapshot data and attaches the snapshots to the main mix map.
  \param lpvSnapshotHdr  The snapshot data (a SnapshotHeader and the snapshots' channel data).
*/
// 0x831C0300
void IDynamicMixer::InitSnapshots(void *lpvSnapshotHdr)
{
    if (mpSnapshot)
    {
        mpSnapshot->InitSnapshots(static_cast<SnapshotHeader *>(lpvSnapshotHdr));

        if (mMixMaster)
        {
            mpSnapshot->AttachToMixMap(mMixMaster->m_pMainMixMap);
        }
    }
}

// 0x831C0350
void IDynamicMixer::SetSnapshot(int liSnapshot, bool lbValue)
{
    if (mpSnapshot)
    {
        mpSnapshot->SetSnapshot(liSnapshot, lbValue);
    }
}

// 0x831C0368
void IDynamicMixer::SetSnapshotTimed(int liSnapshot, float lfTime)
{
    if (mpSnapshot)
    {
        mpSnapshot->SetSnapshotTimed(liSnapshot, lfTime);
    }
}

} // namespace Nicotine
