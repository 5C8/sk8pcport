// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ReplayManager: Juice replay recording, playback and desync verification of game data channels.

#ifndef REPLAY_JUICEREPLAYMANAGER_H
#define REPLAY_JUICEREPLAYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juicecomstreamreader.h"
#include "juicecore/juicemsgwriter.h"
#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;

/// Singleton processor for Juice replays: records game data entries per ReplayChannel into a
/// complete-game stream and a segment stream sent to the server, plays recorded data back in place
/// of the game's values, and reports values that differ from the recording (desync).
class ReplayManager : public Processor
{
public:
    /// Which replay a ReplaySettings entry describes: the complete game or the current segment.
    enum ReplayType
    {
        NONE = 0,
        COMPLETE = 1,
        SEGMENT = 2,
        NUM_TOTAL_TYPES = 3,
    };

    static ReplayManager *(*Instance)();
private:
    bool mIsReplaying;
    bool mIsRecording;
    bool mSaveGame;
    bool mForceCompletion;
    ReplayManager::ReplayType mPlaybackType;
    int mPlaybackMask;
    int mCurrentRecordMask;
    bool mDeactivateSystem;
    bool mResetPlaybackType;
    bool mInternalUpdate;
    int mNumRepeatEntries;
    static const unsigned int SEGMENT_PROGRESS_INTERVAL = 500;
    static const unsigned int REPLAY_BUFFER_SIZE = 1024;
    static const unsigned int SEGMENT_BUFFER_SIZE = 1024;
    static const int BUFFER_SEND_THRESHOLD = 100;
    unsigned int mSegmentIntervalStart;
    unsigned int mSegmentIntervalCurrent;
    ReplaySettings *mSettings[NUM_TOTAL_TYPES];
    JuiceComStreamReader mReplayStreamer;
    JuiceComStreamReader mSegmentStreamer;
    JuiceMsgWriter mReplayWriter;
    JuiceMsgWriter mSegmentWriter;
    char mReplayBuff[REPLAY_BUFFER_SIZE];
    char mSegmentBuff[SEGMENT_BUFFER_SIZE];

public:
    virtual void Initialize(cJuiceCom *communicator);

    virtual void ProcessMessage(const int message);

    virtual void Update();

    virtual void Disable();

    virtual void Flush();

    virtual const bool IsReplayEnabled();

    virtual const bool IsPlayingBackEnabled();

    virtual const bool IsRecordEnabled();

    const bool RequestToSaveGame();

    virtual void Begin();

    virtual void DisableReplayMgr();

    const bool IsNormalMode();

    const bool IsDebugMode();

    const bool IsForceSyncMode();

    virtual void Suspend();

    virtual void Resume();

    void StopReplaying();

    virtual void StartCapturing();

    virtual void StopCapturing();

    void Save();

    virtual const bool IsReplaying();

    virtual unsigned int GetData(int data_size, ReplayChannel channel_number);

    virtual float GetData(ReplayChannel channel_number);

    virtual void GetData(void *data, int data_size_bytes, ReplayChannel channel_number);

    virtual int GetSignedData(int data_size, ReplayChannel channel_number);

    virtual const bool CheckNextEntry(ReplayChannel channel_num);

    virtual const bool IsCapturing();

    virtual void AddData(int data, int data_size, ReplayChannel channel_number);

    virtual void AddData(float data, ReplayChannel channel_number);

    virtual void AddData(const void *data, int data_size_bytes, ReplayChannel channel_number);

    virtual unsigned int AddOrGetData(unsigned int data, int data_size, ReplayChannel channel_number, const char *fileName, int lineNumber);

    virtual float AddOrGetData(float data, ReplayChannel channel_number, const char *fileName, int lineNumber);

    virtual void AddOrGetData(char *string, ReplayChannel channel_number, const char *fileName, int lineNumber);

    virtual void AddOrGetData(unsigned short *string, ReplayChannel channel_number, const char *fileName, int lineNumber);

    virtual void AddOrGetData(char *data, int length, ReplayChannel channel_number, const char *fileName, int lineNumber);

    virtual int AddOrGetSignedData(int data, int data_size, ReplayChannel channel_number, const char *fileName, int lineNumber);

    virtual const bool CheckPlaybackMask(ReplayChannel channel_num);

    virtual const bool CheckRecordMask(ReplayChannel channel_num);

    virtual const bool CheckVerifyMask(ReplayChannel channel_num);

    virtual const bool CheckOverWriteMask(ReplayChannel channel_num);

    virtual const bool CheckMask(int mask, ReplayChannel channel_num);

    virtual void HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, char game_val, char file_val);

    virtual void HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, int game_val, int file_val);

    virtual void HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, unsigned int game_val, unsigned int file_val);

    virtual void HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, float game_val, float file_val);

    virtual void HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, unsigned short game_val, unsigned short file_val);

private:
    ReplayManager();

    virtual ~ReplayManager()
    {
    }

    static ReplayManager *InstanceFunction();

    void SetSegmentState(SegmentState change, int mask, int fileSize);

    const bool IsPlayBackComplete();

    void Init();

    void InitReplaySettings(ReplaySettings *setting);

    void SendReplayCommand(Command cmd, int val);

    void SendReplayCommand(Command cmd);

    void SendReplayEntry(char *entry, int length, ReplayChannel channel_num);

    const bool CheckForData(int length);

    unsigned char GetReplayHeader();

    const unsigned char *GetReplayBody(int length);

    void ProcessHeader();

    void SendVerifyResult(const char *fileName, int lineNumber, int result, int channel);

    unsigned int GetEntry(int channel_number);

    void AddEntry(int data, int data_size, int channel_number);

    void DecodeReplayEntry(ReplayEntry &entry);

    void IncrementPos(int amountRead, ReplayManager::ReplayType settingType);

    int GetWStrLen(unsigned short *string);

    void CloseFile();

    void NotifyDesync();
};

} // namespace Juice

#endif // REPLAY_JUICEREPLAYMANAGER_H
