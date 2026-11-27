// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NFSLiveLink: the Nicotine mixer's GameTalk link to the PC mixing tool (live volume edits, channel
/// monitoring, snapshot editing and map refresh).
/// The library shipped without debug info, so this header was rebuilt from the binary (layout from the
/// code, names from the Skate 2 PDB, Nicotine 1.02.00, whose class adds a virtual destructor).

#ifndef NICOTINE_NFSLIVELINK_HPP
#define NICOTINE_NFSLIVELINK_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "mixermembase.hpp"

namespace EA {
namespace GameTalk {
class GameTalkMessage;
}
}

namespace Nicotine {
class IDynamicMixer;
class SnapshotMixer;
}

/// Commands the mixing tool sends (first word of a message's data).
enum eLiveMessages
{
    eLiveMsg_Nothing = 0,
    eLiveMsg_WriteMasterVolumes = 1,
    eLiveMsg_WritePresetVolumes = 2,
    eLiveMsg_WriteMixControlVolumes = 3,
    eLiveMsg_WriteMuteVolume = 4,
    eLiveMsg_MonitorControl = 5,
    eLiveMsg_Ping = 6,
    eLiveMsg_RefreshMap = 7,
    eLiveMsg_WriteSnapshotData = 8,
    eLiveMsg_SetSnapshots = 9,
    eLiveMsg_ActiveSnapshots = 10,
};

/// The live link (one instance, g_NFSLiveLink, made by IDynamicMixer::CreateInstance): GameTalk messages
/// land in the input buffer, replies (monitored channel values, active snapshots) go out through the output buffer.
class NFSLiveLink : public MixerMemBase
{
public:
    Nicotine::IDynamicMixer *mpDynamicMixer;

private:
    bool bMonitorChannel;
    void *mpRefreshedMapData;
    int *CurOutputPtr;
    float mfLastPing;
    int ChunkSize;
    bool bFirstRun;
    static const unsigned int KU_BUFFER_SIZE = 512;
    int mInputSndBuffer[512];
    int mOutputSndBuffer[512];
    static const int KI_DATA_TERMINATOR = 0xFFFF;
    static const int KI_MAX_VOLUME_WRITES = 16;
    float mTime;
    float mfTimeSinceSnapshotDump;
    bool mbPerformSnapShotDump;
    int InstID;
    int ChannelID;
    int InputID[32];
    int miSnapshotChannel;

public:
    NFSLiveLink(Nicotine::IDynamicMixer *lpDynamicMixer);

    ~NFSLiveLink();

    void ProcessLiveLink(const Nicotine::SnapshotMixer *lpSnapshotMixer, float dt);

private:
    static void DynMixReceiveGameTalkMessage(EA::GameTalk::GameTalkMessage *pMessage);

    void CheckInputBuffer(eLiveMessages msg);

    void RefreshMap(const void *lpMapData, int liDataSize);

    void ReceiveData();

    void ClearInputBuffer();

    void ClearOutputBuffer();

    void ReadVolPresets();

    void ReadMasterVolumes();

    void ReadMixControlVolumes();

    void SetupChannelMonitoring();

    void UpdateChannelMonitoring(float dt);

    void UpdateActiveSnapshots(const Nicotine::SnapshotMixer *lpSnapshotMixer, float lfTimeStep);

    void ReadSnapshots() const;

    void ReadSnapshotData() const;
};

/// The live link instance (set by its constructor).
extern NFSLiveLink *g_NFSLiveLink;

#endif // NICOTINE_NFSLIVELINK_HPP
