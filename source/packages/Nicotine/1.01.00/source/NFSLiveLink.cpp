// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSLiveLink: the Nicotine mixer's GameTalk link to the PC mixing tool (live volume and preset edits,
/// channel monitoring, snapshot editing and map refresh).
/// The library shipped without debug info, so this file was rebuilt from the binary (names of locals are
/// reconstructions or the Skate 2 PDB's; the definition order follows the Skate 2 PDB's lines, Nicotine 1.02.00).

#include "NFSLiveLink.hpp"
#include "NFSMixMaster.hpp"
#include "NFSMixMap.hpp"
#include "NFSMixMapState.hpp"
#include "SnapshotMixer.h"
#include "mixermembase.hpp"
#include "nicotine/dmixio.hpp"
#include "nicotine/NFSMixerDefines.hpp"
#include "nicotine/nfsmixshape.hpp"
#include "gametalk/gametalk.h"
#include "rw/core/stdc/string.h"
#include "rw/core/debug/debug.h"

/// Full scale of a Q15 level.
enum { kQ15FullScale = 0x7FFF };

/// Object type the mixing tool puts in the top four bits of a mix control ID it writes a volume to.
enum
{
    kLiveObjMixCtl = 0,
    kLiveObjEvtMixCtl = 5
};

/// How often (seconds) the active snapshots and snapshot channel volumes are sent to the tool.
static const float KF_SNAPSHOT_DUMP_INTERVAL = 0.25f;

NFSLiveLink *g_NFSLiveLink;

/**
  \brief Makes the live link: clears its buffers and registers the GameTalk handler of the tool's messages.
  \param lpDynamicMixer  The mixer the link edits.
*/
// 0x831C34D0
NFSLiveLink::NFSLiveLink(Nicotine::IDynamicMixer *lpDynamicMixer)
{
    mpDynamicMixer = lpDynamicMixer;
    mpRefreshedMapData = NULL;
    g_NFSLiveLink = this;

    ClearInputBuffer();
    ClearOutputBuffer();

    miSnapshotChannel = 0;
    ChannelID = 0;
    bMonitorChannel = false;
    mbPerformSnapShotDump = false;
    CurOutputPtr = NULL;
    mfTimeSinceSnapshotDump = 0.0f;
    mfLastPing = 0.0f;
    rw::core::stdc::MemFill8(InputID, 0, sizeof(InputID));

    EA::GameTalk::GameTalkManager::GetInstance()->RegisterMessageHandler(DynMixReceiveGameTalkMessage, "Nicotine.Runtime");
}

// 0x831C2578
NFSLiveLink::~NFSLiveLink()
{
}

// The mixing tool's messages (channel "Nicotine.Runtime"; the content of the first key is copied to
// mInputSndBuffer, one int per word, and handled by the key):
//
//   Ping                    no content; answered on "Tool.Nicotine" with the key "Ping" and the platform
//                           name, and it keeps the snapshot dump going (UpdateActiveSnapshots).
//   RefreshMap              a whole new mix map (RefreshMap), not copied to the input buffer.
//   WriteMasterMagnitudes   (master channel ID, attenuation) pairs, ended by a zero ID (ReadMasterVolumes).
//   MuteChannels            the same as WriteMasterMagnitudes, with the mute attenuation.
//   WritePresetMagnitudes   a master channel ID, then a preset ID and volume (ReadVolPresets).
//   MonitorControl          a flag, the channel ID, the instance and the input IDs of the channel to monitor
//                           (SetupChannelMonitoring); reports go back with the key "MonitorControl".
//   WriteMixControlVolumes  (mix control ID, volume) pairs, ended by a zero ID (ReadMixControlVolumes).
//   WriteSnapshotData       a snapshot index, then its channel targets (ReadSnapshotData).
//   SetSnapshots            the snapshots to force on, ended by KI_DATA_TERMINATOR (ReadSnapshots).
//   ActiveSnapshots         a flag: send the active snapshots back (key "ActiveSnapshots") or stop.
//
// Every buffer the link sends back is a whole output buffer (KU_BUFFER_SIZE words); lists in it end with
// KI_DATA_TERMINATOR.
//
// IDs in the buffers keep the map's bit fields (eMIXOBJ_MASK): the state of a mix control in bits 16-23,
// the state of a master channel in bits 8-15 and its index in bits 0-7, and the tool's object type of a
// mix control in the top four bits (kLiveObjMixCtl, kLiveObjEvtMixCtl).
//
// Volumes are hundredths of dB of attenuation (positive numbers); the map keeps them negated in the high
// half of a master channel's map data, and as an offset and a Q15 ratio in a mix control's shared data.
//
// The link is one instance (g_NFSLiveLink): the GameTalk handler is a static function and reaches the
// link through it.
//
// Time (mTime) runs only while a channel is monitored: SetupChannelMonitoring resets it, and
// UpdateChannelMonitoring advances it and sends the output buffer every 0.3 seconds. A ping stores the
// time it came (mfLastPing).
//
// The handler runs from GameTalkManager::Poll, on the thread that polls GameTalk.
//
// Keys are compared in full (rw::core::stdc::StringCompare); an unknown key is copied but not handled.

/**
  \brief GameTalk handler of the "Nicotine.Runtime" channel: answers pings, refreshes the map, or copies the
         message's content to the input buffer and handles it by its key.
  \param message  The received message (its first key names the command).
*/
// 0x831C31A0
void NFSLiveLink::DynMixReceiveGameTalkMessage(EA::GameTalk::GameTalkMessage *message)
{
    if (rw::core::stdc::StringCompare(message->GetKey(0), "Ping") == 0)
    {
        // The tool pings to keep the snapshot dump alive (UpdateActiveSnapshots); answer with the platform.
        g_NFSLiveLink->mfLastPing = g_NFSLiveLink->mTime;

        EA::GameTalk::GameTalkMessage *lpReply = new EA::GameTalk::GameTalkMessage("Tool.Nicotine");
        lpReply->AddKeyContent("Ping", EA::GameTalk::StringFormat, "Nicotine.xenon",
                               rw::core::stdc::StringLength("Nicotine.xenon"));
        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.Nicotine", lpReply);
        delete lpReply;
    }
    else if (rw::core::stdc::StringCompare(message->GetKey(0), "RefreshMap") == 0)
    {
        g_NFSLiveLink->RefreshMap(message->GetContent(0), message->GetSize(0));
    }
    else
    {
        rwASSERT((unsigned int)message->GetSize(0) <= sizeof(g_NFSLiveLink->mInputSndBuffer));
        rw::core::stdc::MemCopy(g_NFSLiveLink->mInputSndBuffer, message->GetContent(0), message->GetSize(0));

        if (rw::core::stdc::StringCompare(message->GetKey(0), "WriteMasterMagnitudes") == 0)
        {
            g_NFSLiveLink->CheckInputBuffer(eLiveMsg_WriteMasterVolumes);
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(0), "WritePresetMagnitudes") == 0)
        {
            g_NFSLiveLink->CheckInputBuffer(eLiveMsg_WritePresetVolumes);
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(0), "MuteChannels") == 0)
        {
            g_NFSLiveLink->CheckInputBuffer(eLiveMsg_WriteMuteVolume);
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(0), "MonitorControl") == 0)
        {
            g_NFSLiveLink->CheckInputBuffer(eLiveMsg_MonitorControl);
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(0), "WriteMixControlVolumes") == 0)
        {
            g_NFSLiveLink->CheckInputBuffer(eLiveMsg_WriteMixControlVolumes);
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(0), "WriteSnapshotData") == 0)
        {
            g_NFSLiveLink->ReadSnapshotData();
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(0), "SetSnapshots") == 0)
        {
            g_NFSLiveLink->ReadSnapshots();
        }
        else if (rw::core::stdc::StringCompare(message->GetKey(0), "ActiveSnapshots") == 0)
        {
            g_NFSLiveLink->CheckInputBuffer(eLiveMsg_ActiveSnapshots);
        }
    }
}

/**
  \brief Per-frame update: sends the monitored channel's values and, with a snapshot mixer, the active snapshots.
  \param lpSnapshotMixer  The snapshot mixer, or NULL.
  \param dt               Frame time in seconds.
*/
// 0x831C3068
void NFSLiveLink::ProcessLiveLink(const Nicotine::SnapshotMixer *lpSnapshotMixer, float dt)
{
    UpdateChannelMonitoring(dt);

    if (lpSnapshotMixer)
    {
        UpdateActiveSnapshots(lpSnapshotMixer, dt);
    }
}

/**
  \brief Handles the command now in the input buffer, then clears the buffer.
  \param msg  The command.
*/
// 0x831C2C10
void NFSLiveLink::CheckInputBuffer(eLiveMessages msg)
{
    if (msg == eLiveMsg_Nothing)
    {
        return;
    }

    switch (msg)
    {
    case eLiveMsg_WriteMasterVolumes:
    case eLiveMsg_WriteMuteVolume:
        ReadMasterVolumes();
        break;

    case eLiveMsg_WriteMixControlVolumes:
        ReadMixControlVolumes();
        break;

    case eLiveMsg_WritePresetVolumes:
        ReadVolPresets();
        break;

    case eLiveMsg_MonitorControl:
        SetupChannelMonitoring();
        break;

    case eLiveMsg_ActiveSnapshots:
        // First word: whether the tool wants the active snapshots sent.
        mbPerformSnapShotDump = mInputSndBuffer[0] != 0;
        break;

    default:
        break;
    }

    ClearInputBuffer();
}

/**
  \brief Writes the tool's volumes to mix controls and event mix controls: (control ID, volume) pairs ended
         by a zero ID. A volume with bit 15 set is a signed attenuation applied without changing the offset;
         otherwise it is the control's new offset in hundredths of dB.
*/
// 0x831C2580
void NFSLiveLink::ReadMixControlVolumes()
{
    int *lpData = mInputSndBuffer;
    NFSMixMaster *lpMixMaster = NFSMixMaster::Get();

    if (lpMixMaster == NULL)
    {
        return;
    }

    while (lpData[0] != 0)
    {
        const int liControlId = *lpData++;
        const int liVolume = *lpData++;
        const int liStateIndex = (liControlId >> 16) & 0xFF;
        NFSMixMap *lpMainMap = lpMixMaster->m_pMainMixMap;

        if (lpMainMap->m_StateRefCount[liStateIndex] == 0)
        {
            continue;
        }

        NFSMixMapState *lpState = lpMainMap->m_pStateProcs[liStateIndex];

        if (lpState == NULL)
        {
            continue;
        }

        // The tool's object type is in the top four bits.
        if ((liControlId >> 28) == kLiveObjMixCtl)
        {
            stMixCtlProc *lpProc = lpState->GetMixCtlProc(liControlId, 0);

            if (lpProc)
            {
                if ((liVolume & 0x8000) == 0)
                {
                    lpProc->psdata->nOffset = liVolume & 0x7FFF;
                    lpProc->psdata->nRatio = kQ15FullScale - NFSMixShape::GetQ15FromHundredthsdB(-lpProc->psdata->nOffset);
                }
                else
                {
                    lpProc->psdata->nRatio = kQ15FullScale - NFSMixShape::GetQ15FromHundredthsdB(liVolume | 0xFFFF0000);
                }
            }
        }
        else if ((liControlId >> 28) == kLiveObjEvtMixCtl)
        {
            stEvtMixCtlProc *lpProc = lpState->GetEvtMixCtlProc(liControlId, 0);

            if (lpProc)
            {
                if ((liVolume & 0x8000) == 0)
                {
                    lpProc->pData_S->nOffset = liVolume & 0x7FFF;
                    lpProc->pData_S->nRatio = kQ15FullScale - NFSMixShape::GetQ15FromHundredthsdB(-lpProc->pData_S->nOffset);
                }
                else
                {
                    lpProc->pData_S->nRatio = kQ15FullScale - NFSMixShape::GetQ15FromHundredthsdB(liVolume | 0xFFFF0000);
                }
            }
        }
    }
}

/**
  \brief Writes the tool's master channel volumes (or mutes): (channel ID, attenuation) pairs ended by a zero
         ID; the negated attenuation goes to the high half of the channel's map data.
*/
// 0x831C26C8
void NFSLiveLink::ReadMasterVolumes()
{
    int *lpData = mInputSndBuffer;
    NFSMixMaster *lpMixMaster = NFSMixMaster::Get();

    if (lpMixMaster == NULL)
    {
        return;
    }

    while (lpData[0] != 0)
    {
        const int liChannelId = *lpData++;
        const int liVolume = *lpData++;
        const int liStateIndex = (liChannelId >> 8) & 0xFF;
        NFSMixMap *lpMainMap = lpMixMaster->m_pMainMixMap;

        if (lpMainMap->m_StateRefCount[liStateIndex] == 0)
        {
            continue;
        }

        NFSMixMapState *lpState = lpMainMap->m_pStateProcs[liStateIndex];

        if (lpState == NULL)
        {
            continue;
        }

        stMasterMixChParams *lpParams =
            lpState->m_pFirstInstance->m_MixStateParams.pMasterMixChProcs[liChannelId & 0xFF].pMixChData_S->pMapParams;
        lpParams->MixData = (lpParams->MixData & 0xFFFF) | (-liVolume << 16);
    }
}

/**
  \brief Starts monitoring a channel: the input buffer holds a flag, the channel ID, the instance and the IDs
         of the inputs; a flag of zero or less stops monitoring.
*/
// 0x831C2760
void NFSLiveLink::SetupChannelMonitoring()
{
    int *lpData = mInputSndBuffer;

    mTime = 0.0f;

    if (*lpData > 0)
    {
        lpData++;
        bMonitorChannel = true;
        ChannelID = *lpData++;
        InstID = *lpData++;
        rw::core::stdc::MemCopy(InputID, lpData, sizeof(InputID));

        CurOutputPtr = mOutputSndBuffer;
        ClearOutputBuffer();

        // The first update measures how many words one report takes (ChunkSize).
        bFirstRun = true;
        ChunkSize = 0;
    }
    else
    {
        bMonitorChannel = false;
    }
}

/**
  \brief Appends the monitored channel's report to the output buffer (channel ID, time stamp, channel output,
         then each input's ID and value, ended by KI_DATA_TERMINATOR) and sends the buffer every 0.3 seconds.
  \param dt  Frame time in seconds.
*/
// 0x831C2CE0
void NFSLiveLink::UpdateChannelMonitoring(float dt)
{
    static float time = 0.0f;

    if (!bMonitorChannel)
    {
        ClearOutputBuffer();
        return;
    }

    mTime += dt;

    if (mTime > 0.3f)
    {
        mTime = 0.0f;

        EA::GameTalk::GameTalkMessage *lpMsg = new EA::GameTalk::GameTalkMessage("Tool.Nicotine");
        lpMsg->AddKeyContent("MonitorControl", EA::GameTalk::BinaryFormat, mOutputSndBuffer, sizeof(mOutputSndBuffer));
        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.Nicotine", lpMsg);
        delete lpMsg;
    }

    // Start over at the beginning of the buffer when another report does not fit.
    if (ChunkSize > (int)((sizeof(mOutputSndBuffer) - ((char *)CurOutputPtr - (char *)mOutputSndBuffer)) / sizeof(int)))
    {
        CurOutputPtr = mOutputSndBuffer;
    }

    const int liStateIndex = (ChannelID >> 8) & 0xFF;
    NFSMixMaster *lpMixMaster = NFSMixMaster::Get();
    NFSMixMap *lpMainMap = lpMixMaster->m_pMainMixMap;

    if (lpMainMap == NULL || lpMainMap->m_StateRefCount[liStateIndex] < InstID)
    {
        return;
    }

    NFSMixMapState *lpState = lpMainMap->m_pStateProcs[liStateIndex];

    if (lpState == NULL)
    {
        return;
    }

    *CurOutputPtr = ChannelID;
    time += 0.015f;
    CurOutputPtr++;
    *CurOutputPtr = (int)(time * 1000.0f);
    CurOutputPtr++;

    const int *lpInputIds;
    int **lppInputs;
    int liNumInputs;

    if (ChannelID & MIXCHID_MIXCH_TYPE_MASK)
    {
        // Sub mix channel: its input IDs follow its map parameters.
        stSubMixChProc *lpProc = lpState->GetSubMixChProc(ChannelID, InstID);
        *CurOutputPtr = lpProc->pMixChData_U->Output;
        CurOutputPtr++;
        lppInputs = (int **)lpProc->pMixChData_U->pInputs;
        liNumInputs = lpProc->pMixChData_S->NumInputs;
        lpInputIds = (const int *)(lpProc->pMixChData_S->pMapParams + 1);
    }
    else
    {
        // Master mix channel: the number of inputs is in its ID, the input IDs follow its map parameters.
        stMasterMixChProc *lpProc = lpState->GetMasterMixChProc(ChannelID, InstID);
        *CurOutputPtr = lpProc->pMixChData_U->Output;
        CurOutputPtr++;
        stMasterMixChParams *lpParams = lpProc->pMixChData_S->pMapParams;
        lppInputs = (int **)lpProc->pMixChData_U->pInputs;
        lpInputIds = (const int *)(lpParams + 1);
        liNumInputs = (lpParams->MIXCHID & MIXCHID_NUM_INPUTS_MASK) >> 16;
    }

    int liInput = 0;

    while (liInput < liNumInputs)
    {
        const int liInputId = *lpInputIds++;

        // 3D mix controls are not reported (and have no input slot here).
        if ((liInputId & MIX_OBJ_TYPE_MASK) == MIX_OBJ_TYPE_3DMIXCTL)
        {
            continue;
        }

        const int liInputState = (liInputId >> 16) & 0xFF;

        if (liInputState == liStateIndex)
        {
            *CurOutputPtr = liInputId;
            liInput++;
            CurOutputPtr++;
            *CurOutputPtr = **lppInputs++;
            CurOutputPtr++;
        }
        else
        {
            // An input from another state has one slot per copy of that state.
            const int liCopies = lpMixMaster->m_pMainMixMap->m_StateRefCount[liInputState];

            for (int liCopy = 0; liCopy < liCopies; ++liCopy)
            {
                *CurOutputPtr = liInputId;
                liInput++;
                CurOutputPtr++;
                *CurOutputPtr = **lppInputs++;
                CurOutputPtr++;
            }
        }
    }

    *CurOutputPtr = KI_DATA_TERMINATOR;
    CurOutputPtr++;

    if (bFirstRun)
    {
        bFirstRun = false;
        ChunkSize = ((char *)CurOutputPtr - (char *)mOutputSndBuffer) / sizeof(int);
    }
}

/**
  \brief Every KF_SNAPSHOT_DUMP_INTERVAL seconds, sends the tool the active snapshots and the snapshot volumes
         of up to KI_MAX_VOLUME_WRITES channels (taken in turn); stops when the tool has not pinged for 10 seconds.
  \param lpSnapshotMixer  The snapshot mixer.
  \param lfTimeStep       Frame time in seconds.
*/
// 0x831C2808
void NFSLiveLink::UpdateActiveSnapshots(const Nicotine::SnapshotMixer *lpSnapshotMixer, float lfTimeStep)
{
    if (!mbPerformSnapShotDump)
    {
        return;
    }

    if (mTime - mfLastPing > 10.0f)
    {
        mbPerformSnapShotDump = false;
        return;
    }

    mfTimeSinceSnapshotDump += lfTimeStep;

    if (mfTimeSinceSnapshotDump > KF_SNAPSHOT_DUMP_INTERVAL)
    {
        int *const lpBufferEnd = &mOutputSndBuffer[KU_BUFFER_SIZE - 1];

        mfTimeSinceSnapshotDump = 0.0f;
        CurOutputPtr = mOutputSndBuffer;

        // The active snapshots' indices.
        const int liNumSnapshots = lpSnapshotMixer->GetNumSnapshots();

        for (int liSnapshot = 0; liSnapshot < liNumSnapshots && CurOutputPtr < lpBufferEnd; ++liSnapshot)
        {
            if (lpSnapshotMixer->IsSnapshotActive(liSnapshot))
            {
                *CurOutputPtr = liSnapshot;
                CurOutputPtr++;
            }
        }

        *CurOutputPtr = KI_DATA_TERMINATOR;
        CurOutputPtr++;

        if (CurOutputPtr > lpBufferEnd)
        {
            return;
        }

        // The next channels' (master channel ID, snapshot volume) pairs.
        const int liNumChannels = lpSnapshotMixer->GetNumChannels();
        int liNumWrites = liNumChannels;

        if (liNumChannels > KI_MAX_VOLUME_WRITES)
        {
            liNumWrites = KI_MAX_VOLUME_WRITES;
        }

        for (int liWrite = 0; liWrite < liNumWrites && CurOutputPtr < lpBufferEnd; ++liWrite)
        {
            const Nicotine::SnapshotChannel *lpChannel = lpSnapshotMixer->GetChannel(miSnapshotChannel);
            miSnapshotChannel = (miSnapshotChannel + 1) % liNumChannels;

            *CurOutputPtr = lpChannel->GetMasterChProc()->pMixChData_S->pMapParams->MIXCHID;
            CurOutputPtr++;
            *CurOutputPtr = lpChannel->GetSnapshotVolume();
            CurOutputPtr++;
        }

        *CurOutputPtr = KI_DATA_TERMINATOR;
        CurOutputPtr++;

        EA::GameTalk::GameTalkMessage lMsg("Tool.Nicotine");
        lMsg.AddKeyContent("ActiveSnapshots", EA::GameTalk::BinaryFormat, mOutputSndBuffer, sizeof(mOutputSndBuffer));
        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.Nicotine", &lMsg);
    }
}

/**
  \brief Turns on the snapshots the tool lists (indices ended by KI_DATA_TERMINATOR) under override, all
         others off; with none listed the override ends.
*/
// 0x831C2A08
void NFSLiveLink::ReadSnapshots() const
{
    bool lbContinue = true;
    unsigned int liNumSnapshots = 0;
    Nicotine::SnapshotMixer *lpMixer = Nicotine::SnapshotMixer::GetInstance();

    lpMixer->SetSnapshotOverride(true);
    lpMixer->TurnOffAllSnapshots();

    for (unsigned int i = 0; lbContinue && i < KU_BUFFER_SIZE; ++i)
    {
        if (mInputSndBuffer[i] == KI_DATA_TERMINATOR)
        {
            lbContinue = false;
        }
        else
        {
            ++liNumSnapshots;
            lpMixer->TurnOnSnapshot(mInputSndBuffer[i]);
        }
    }

    if (liNumSnapshots == 0)
    {
        lpMixer->SetSnapshotOverride(false);
    }
}

/**
  \brief Writes the tool's channel targets into a snapshot: the snapshot index, then (master ID, parameters,
         attack time) triples ended by KI_DATA_TERMINATOR.
*/
// 0x831C2AA0
void NFSLiveLink::ReadSnapshotData() const
{
    const int liSnapshot = mInputSndBuffer[0];
    bool lbContinue = true;
    Nicotine::SnapshotMixer *lpMixer = Nicotine::SnapshotMixer::GetInstance();

    for (unsigned int i = 1; lbContinue && i < KU_BUFFER_SIZE; i += 3)
    {
        const Nicotine::SnapshotChannelData *lpData = (const Nicotine::SnapshotChannelData *)&mInputSndBuffer[i];

        if (mInputSndBuffer[i] == KI_DATA_TERMINATOR)
        {
            lbContinue = false;
        }
        else
        {
            lpMixer->UpdateSnapshotChannelData(liSnapshot, lpData);
        }
    }
}

/**
  \brief Writes the tool's volume to one preset of a master channel: the channel's ID (state in bits 16-23,
         channel index in bits 8-15), then the preset ID (bits 16-20) and volume (low half).
*/
// 0x831C2B10
void NFSLiveLink::ReadVolPresets()
{
    const int liChannelId = mInputSndBuffer[0];
    const int liStateIndex = (liChannelId >> 16) & 0xFF;
    const int liChannelIndex = (liChannelId >> 8) & 0xFF;
    NFSMixMap *lpMainMap = NFSMixMaster::Get()->m_pMainMixMap;
    const int liPresetId = (mInputSndBuffer[1] >> 16) & 0x1F;
    const int liVolume = mInputSndBuffer[1] & 0xFFFF;

    if (lpMainMap->m_StateRefCount[liStateIndex] == 0)
    {
        return;
    }

    NFSMixMapState *lpState = lpMainMap->m_pStateProcs[liStateIndex];

    if (lpState == NULL || lpState->GetNumStateCopies() == 0)
    {
        return;
    }

    NFSMixMapState *lpFirstInstance = lpState->m_pFirstInstance;

    if (lpFirstInstance->GetNumMasterChannelsAdded() < liChannelIndex + 1)
    {
        return;
    }

    // The presets: a count (low five bits), then one word per preset, its ID in bits 16-20 and volume below.
    int *lpPresets = lpFirstInstance->m_MixStateParams.pMasterMixChProcs[liChannelIndex].pMixChData_S->pPRESETS;
    const int liNumPresets = lpPresets[0] & 0x1F;
    int *lpPreset = lpPresets + 1;

    for (int i = 0; i < liNumPresets; ++i, ++lpPreset)
    {
        if (((*lpPreset >> 16) & 0x1F) == liPresetId)
        {
            *lpPreset = (*lpPreset & 0xFFFF0000) | liVolume;
            return;
        }
    }
}

// 0x831C2BE8
void NFSLiveLink::ReceiveData()
{
}

// 0x831C2BF0
void NFSLiveLink::ClearInputBuffer()
{
    rw::core::stdc::MemFill8(mInputSndBuffer, 0, sizeof(mInputSndBuffer));
}

// 0x831C2C00
void NFSLiveLink::ClearOutputBuffer()
{
    rw::core::stdc::MemFill8(mOutputSndBuffer, 0, sizeof(mOutputSndBuffer));
}

/**
  \brief Replaces the mix map with the tool's: copies the data into the link's buffer (allocated once, twice
         the size of the first map so later, bigger maps fit), rebuilds the map and reattaches the snapshots.
  \param lpMapData    The new map data.
  \param liDataSize   Its size in bytes.
*/
// 0x831C30C8
void NFSLiveLink::RefreshMap(const void *lpMapData, int liDataSize)
{
    if (mpRefreshedMapData == NULL)
    {
        mpRefreshedMapData = Alloc(liDataSize * 2, "Nicotine::RefreshedMapData", false);

        if (mpRefreshedMapData == NULL)
        {
            mpDynamicMixer->DMixPrintf("Failed to Allocate memory for Refresh Mix Map");
        }
    }

    Nicotine::SnapshotHeader *lpSnapshotHdr = mpDynamicMixer->mpSnapshot->mpSnapshotHdr;

    mpDynamicMixer->DestroyMap();
    rw::core::stdc::MemCopy(mpRefreshedMapData, lpMapData, liDataSize);
    mpDynamicMixer->InitMap((int *)mpRefreshedMapData);

    if (lpSnapshotHdr)
    {
        mpDynamicMixer->InitSnapshots(lpSnapshotHdr);
    }
}
