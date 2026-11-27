// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ReplayManager: Juice game replays. Records the game's replay data per ReplayChannel into a
/// complete-game stream and a segment stream sent to the server, plays a recording back in place
/// of the game's values, and reports values that differ from the recording (desync).

#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "replay/juicereplaymanager.h"
#include "system/juicesystemmanager.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <stdio.h>
#include <string.h>

namespace Juice {

ReplayManager *(*ReplayManager::Instance)() = ReplayManager::InstanceFunction;

/// Fill level from which the replay and segment writers warn (half their buffer).
enum { kWriterWarningLevel = 512 };

/**
  \brief Starts disabled, with nothing recording or playing back, and registers itself in
         JuiceMgrAccess. The complete and segment settings live in function-local statics.
*/
// 0x83707528
ReplayManager::ReplayManager()
: mIsReplaying(false),
  mIsRecording(false),
  mSaveGame(false),
  mForceCompletion(false),
  mPlaybackType(NONE),
  mPlaybackMask(0),
  mCurrentRecordMask(0),
  mDeactivateSystem(false),
  mResetPlaybackType(false),
  mInternalUpdate(false),
  mNumRepeatEntries(0)
{
    static ReplaySettings complete;
    static ReplaySettings segments;

    mEnabled = false;
    mInitialized = false;
    InitReplaySettings(&complete);
    InitReplaySettings(&segments);
    mSettings[COMPLETE] = &complete;
    mSettings[SEGMENT] = &segments;
    mSegmentIntervalStart = 0;
    mSegmentIntervalCurrent = 0;
    JuiceMgrAccess::pJuiceReplayMgr = this;
}

/**
  \brief Clears a settings block (nothing recording or playing back, empty masks).
  \param setting  The settings.
*/
// 0x83707698
void ReplayManager::InitReplaySettings(ReplaySettings *setting)
{
    setting->CurrentPos = 0;
    setting->FileSize = 0;
    setting->IsCapturing = false;
    setting->IsPlayingback = false;
    setting->ModeDebug = false;
    setting->ModeIgnoreError = false;
    setting->ModeNormal = false;
    setting->OverWriteMask = 0;
    setting->RecordMask = 0;
    setting->VerifyMask = 0;
}

/**
  \brief Returns the replay manager, constructing it on first use.
*/
// 0x83707720
ReplayManager *ReplayManager::InstanceFunction()
{
    static ReplayManager replayManagerInstance;

    return &replayManagerInstance;
}

/**
  \brief Handles a message from the server.

  REPLAY_INCOMING_DATA and SEGMENT_INCOMING_DATA feed the playback streams; REPLAY_INIT carries
  the complete replay's settings (record and playback switches, file size, masks, modes, enable);
  REPLAY_END_OF_FILE forces the playback to complete, REPLAY_SAVE_GAME asks for a save (see
  RequestToSaveGame); REPLAY_SEGMENT_STATE_REQUEST switches the segment state.

  \param message  A Command of the replay block.
*/
// 0x83707790
void ReplayManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case REPLAY_INCOMING_DATA:
            mReplayStreamer.Receive();
            break;

        case SEGMENT_INCOMING_DATA:
            mSegmentStreamer.Receive();
            break;

        case REPLAY_END_OF_FILE:
            mForceCompletion = true;
            break;

        case REPLAY_SAVE_GAME:
            mSaveGame = true;
            break;

        case REPLAY_INIT:
            mIsRecording = static_cast<bool>(mCom->GetInt());
            mIsReplaying = static_cast<bool>(mCom->GetInt());
            mSettings[COMPLETE]->IsCapturing = mIsRecording;
            mSettings[COMPLETE]->IsPlayingback = mIsReplaying;
            mSettings[COMPLETE]->FileSize = mCom->GetInt();
            mSettings[COMPLETE]->RecordMask = mCom->GetInt();
            mSettings[COMPLETE]->VerifyMask = mCom->GetInt();
            mSettings[COMPLETE]->OverWriteMask = mCom->GetInt();
            mSettings[COMPLETE]->ModeNormal = static_cast<bool>(mCom->GetInt());
            mSettings[COMPLETE]->ModeDebug = static_cast<bool>(mCom->GetInt());
            mSettings[COMPLETE]->ModeIgnoreError = static_cast<bool>(mCom->GetInt());
            mEnabled = static_cast<bool>(mCom->GetInt());
            mInitialized = true;
            mSettings[COMPLETE]->CurrentPos = 0;
            break;

        case REPLAY_SEGMENT_STATE_REQUEST:
        {
            int mode = mCom->GetInt();
            int mask = mCom->GetInt();
            int size = mCom->GetInt();
            SetSegmentState(static_cast<SegmentState>(mode), mask, size);
            break;
        }

        default:
            // 183 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(183, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Replay Manager.");
            break;
    }
}

/**
  \brief Takes the communicator, sets up the replay and segment streams (each stream's reader and
         writer share one buffer) and asks the server for the replay settings (REPLAY_REQUEST_INIT)
         unless the replay manager was disabled.
  \param communicator  The Juice communicator.
*/
// 0x83707B10
void ReplayManager::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mReplayStreamer.InitReader(mReplayBuff, REPLAY_BUFFER_SIZE, mCom, REPLAY_GET_NEXT_DATA);
    mReplayWriter.InitWriter(mReplayBuff, REPLAY_BUFFER_SIZE, kWriterWarningLevel);
    mSegmentStreamer.InitReader(mSegmentBuff, SEGMENT_BUFFER_SIZE, mCom, SEGMENT_GET_NEXT_DATA);
    mSegmentWriter.InitWriter(mSegmentBuff, SEGMENT_BUFFER_SIZE, kWriterWarningLevel);

    if (!mDeactivateSystem)
        SendReplayCommand(REPLAY_REQUEST_INIT);
}

/**
  \brief Switches replays off for good and tells the server (REPLAY_DISABLE).
*/
// 0x83707BE0
void ReplayManager::DisableReplayMgr()
{
    mInitialized = true;
    mDeactivateSystem = true;
    mEnabled = true;
    SendReplayCommand(REPLAY_DISABLE);
}

/**
  \brief Tells whether the server asked for the complete replay to be played back.
  \return  mIsReplaying.
*/
// 0x83707C30
const bool ReplayManager::IsPlayingBackEnabled()
{
    return mIsReplaying;
}

/**
  \brief Tells whether the server enabled replays.
  \return  mEnabled.
*/
// 0x83707C40
const bool ReplayManager::IsReplayEnabled()
{
    return mEnabled;
}

/**
  \brief Tells whether the server asked for the complete replay to be recorded.
  \return  mIsRecording.
*/
// 0x83707C50
const bool ReplayManager::IsRecordEnabled()
{
    return mIsRecording;
}

/**
  \brief Returns, and clears, the server's request to save the game (REPLAY_SAVE_GAME).
  \return  true once per request.
*/
// 0x83707C60
const bool ReplayManager::RequestToSaveGame()
{
    if (mSaveGame == true)
    {
        mSaveGame = false;
        return true;
    }

    return false;
}

/**
  \brief Advances a replay's file position.
  \param amountRead   Bytes read or written.
  \param settingType  COMPLETE or SEGMENT.
*/
// 0x83707C90
void ReplayManager::IncrementPos(int amountRead, ReplayManager::ReplayType settingType)
{
    JUICE_ASSERT(settingType == COMPLETE || settingType == SEGMENT);
    mSettings[settingType]->CurrentPos += amountRead;
}

/**
  \brief Tells the server to close the file being played back (REPLAY_CLOSE_FILE or
         SEGMENT_CLOSE_FILE).
*/
// 0x83707D10
void ReplayManager::CloseFile()
{
    Command cmd;

    switch (mPlaybackType)
    {
        case COMPLETE:
            cmd = REPLAY_CLOSE_FILE;
            break;

        case SEGMENT:
            cmd = SEGMENT_CLOSE_FILE;
            break;

        default:
            DebugSystem::Break();
            cmd = NO_MESSAGE;
            break;
    }

    SendReplayCommand(cmd);
}

/**
  \brief Tells the server the playback went out of sync (REPLAY_DESYNC or SEGMENT_DESYNC).
*/
// 0x83707D88
void ReplayManager::NotifyDesync()
{
    Command cmd;

    switch (mPlaybackType)
    {
        case COMPLETE:
            cmd = REPLAY_DESYNC;
            break;

        case SEGMENT:
            cmd = SEGMENT_DESYNC;
            break;

        default:
            DebugSystem::Break();
            cmd = NO_MESSAGE;
            break;
    }

    SendReplayCommand(cmd);
}

/**
  \brief Tells whether the playback has reached the end of its file (or the server ended it).
  \return  true when complete.
*/
// 0x83707E00
const bool ReplayManager::IsPlayBackComplete()
{
    JUICE_ASSERT(mPlaybackType == COMPLETE || mPlaybackType == SEGMENT);

    if (mForceCompletion || mSettings[mPlaybackType]->CurrentPos >= mSettings[mPlaybackType]->FileSize)
        return true;

    return false;
}

/**
  \brief Switches the segment state as the server asks and answers with the state taken
         (SEGMENT_STATE_REPLY): a segment cannot start playing while another playback runs.
  \param change    The state asked for.
  \param mask      Channels to record (RECORDING) or to play back and overwrite (PLAYING).
  \param fileSize  Size of the segment to play back.
*/
// 0x83707EA0
void ReplayManager::SetSegmentState(SegmentState change, int mask, int fileSize)
{
    if (change == PLAYING && mPlaybackType != NONE)
        change = IDLE;

    mCom->NewMsg(SEGMENT_STATE_REPLY);
    mCom->PutInt(change);
    mCom->EndMsg();

    switch (change)
    {
        case IDLE:
            // Send what is left of the segment being recorded and stop any segment playback.
            if (mSettings[SEGMENT]->IsCapturing == true && mSegmentWriter.WriteBufferConsumed() > 0)
            {
                mCom->NewMsg(SEGMENT_OUTGOING_DATA);
                mCom->PutBytes(mSegmentWriter.WriteBufferConsumed(), mSegmentWriter.GetDataWriteBuffer());
                mCom->EndMsg();
                mSegmentWriter.ResetWriteBuffer();
            }

            if (mPlaybackType == SEGMENT)
            {
                StopReplaying();
                mPlaybackMask = 0;
                IExtension::ActiveExtension()->ResetGamePad();
            }

            mSettings[SEGMENT]->IsPlayingback = false;
            mSettings[SEGMENT]->IsCapturing = false;
            mCurrentRecordMask = mSettings[COMPLETE]->RecordMask;
            break;

        case PLAYING:
            mPlaybackType = SEGMENT;
            mSettings[SEGMENT]->IsPlayingback = true;
            mSettings[SEGMENT]->IsCapturing = false;
            mSettings[SEGMENT]->CurrentPos = 0;
            mSettings[SEGMENT]->FileSize = fileSize;
            mSettings[SEGMENT]->OverWriteMask = mask;
            mPlaybackMask = mask;
            mSegmentIntervalStart = SystemManager::Instance()->GetCurrentSystemTime();
            mSegmentStreamer.ResetReadBuffer();
            mSegmentStreamer.Enable();
            break;

        case RECORDING:
            mSettings[SEGMENT]->IsCapturing = true;
            mSettings[SEGMENT]->IsPlayingback = false;
            mSettings[SEGMENT]->RecordMask = mask;
            mSettings[SEGMENT]->CurrentPos = 0;
            mCurrentRecordMask = mSettings[SEGMENT]->RecordMask | mSettings[COMPLETE]->RecordMask;
            break;

        default:
            DebugSystem::Break();
            break;
    }
}

/**
  \brief Starts the replay the server set up (Init) and records or checks the file header.
*/
// 0x83708158
void ReplayManager::Begin()
{
    Init();
    ProcessHeader();
}

/**
  \brief Queues a message with no payload.
  \param cmd  The command.
*/
// 0x83708188
void ReplayManager::SendReplayCommand(Command cmd)
{
    mCom->NewMsg(cmd);
    mCom->EndMsg();
}

/**
  \brief Queues a message carrying one int.
  \param cmd  The command.
  \param val  The int.
*/
// 0x837081C8
void ReplayManager::SendReplayCommand(Command cmd, int val)
{
    mCom->NewMsg(cmd);
    mCom->PutInt(val);
    mCom->EndMsg();
}

/**
  \brief Writes an encoded entry to the replay streams that record its channel (the file header
         always goes to the complete replay), sending a stream's buffer to the server when fewer
         than BUFFER_SEND_THRESHOLD bytes are left.
  \param entry        The encoded entry.
  \param length       Its length in bytes.
  \param channel_num  Its channel.
*/
// 0x83708220
void ReplayManager::SendReplayEntry(char *entry, int length, ReplayChannel channel_num)
{
    if (mSettings[COMPLETE]->IsCapturing && (CheckMask(mSettings[COMPLETE]->RecordMask, channel_num) || channel_num == REPLAY_CHANNEL_FILE_HEADER))
    {
        mReplayWriter.PutRawBytes(length, entry);

        if (mReplayWriter.WriteBufferRemaining() < BUFFER_SEND_THRESHOLD)
        {
            mCom->NewMsg(REPLAY_OUTGOING_DATA);
            mCom->PutBytes(mReplayWriter.WriteBufferConsumed(), mReplayWriter.GetDataWriteBuffer());
            mCom->EndMsg();
            mReplayWriter.ResetWriteBuffer();
        }

        IncrementPos(length, COMPLETE);
    }

    if (mSettings[SEGMENT]->IsCapturing && CheckMask(mSettings[SEGMENT]->RecordMask, channel_num))
    {
        mSegmentWriter.PutRawBytes(length, entry);

        if (mSegmentWriter.WriteBufferRemaining() < BUFFER_SEND_THRESHOLD)
        {
            mCom->NewMsg(SEGMENT_OUTGOING_DATA);
            mCom->PutBytes(mSegmentWriter.WriteBufferConsumed(), mSegmentWriter.GetDataWriteBuffer());
            mCom->EndMsg();
            mSegmentWriter.ResetWriteBuffer();
        }

        IncrementPos(length, SEGMENT);
    }
}

/**
  \brief Reads the header byte of the next entry from the stream being played back.
  \return  The header (size << 4 | channel); '0' (channel REPLAY_CHANNEL_NONE) when nothing is
           playing back.
*/
// 0x83708410
unsigned char ReplayManager::GetReplayHeader()
{
    if (mSettings[SEGMENT]->IsPlayingback == true)
        return mSegmentStreamer.GetChar();
    else if (mSettings[COMPLETE]->IsPlayingback == true)
        return mReplayStreamer.GetChar();

    DebugSystem::Break();
    return '0';
}

/**
  \brief Reads the data bytes of the next entry from the stream being played back.
  \param length  Number of bytes.
  \return        The bytes, or NULL when nothing is playing back.
*/
// 0x83708488
const unsigned char *ReplayManager::GetReplayBody(int length)
{
    if (mSettings[SEGMENT]->IsPlayingback == true)
        return reinterpret_cast<const unsigned char *>(mSegmentStreamer.GetNBytes(length));
    else if (mSettings[COMPLETE]->IsPlayingback == true)
        return reinterpret_cast<const unsigned char *>(mReplayStreamer.GetNBytes(length));

    DebugSystem::Break();
    return NULL;
}

/**
  \brief Saves when the server asked for it, reports the segment playback position every
         SEGMENT_PROGRESS_INTERVAL milliseconds (SEGMENT_UPDATE_FILE_POS) and finishes a stopped
         playback. Does nothing while the replay manager itself pumps Juice (CheckForData).
*/
// 0x83708508
void ReplayManager::Update()
{
    if (!mInternalUpdate)
    {
        if (RequestToSaveGame())
            Save();

        if (mSettings[SEGMENT]->IsPlayingback)
        {
            mSegmentIntervalCurrent += SystemManager::Instance()->GetTimeElapsed(mSegmentIntervalStart);

            if (mSegmentIntervalCurrent > SEGMENT_PROGRESS_INTERVAL)
            {
                SendReplayCommand(SEGMENT_UPDATE_FILE_POS, mSettings[SEGMENT]->CurrentPos);
                mSegmentIntervalCurrent = 0;
                mSegmentIntervalStart = SystemManager::Instance()->GetCurrentSystemTime();
            }
        }

        if (mResetPlaybackType)
        {
            mResetPlaybackType = false;
            mPlaybackType = NONE;
        }
    }
}

/**
  \brief Does nothing.
*/
// 0x83708600
void ReplayManager::Disable()
{
}

/**
  \brief Sends what the replay and segment writers hold (REPLAY_OUTGOING_DATA,
         SEGMENT_OUTGOING_DATA).
*/
// 0x83708608
void ReplayManager::Flush()
{
    if (mSettings[COMPLETE]->IsCapturing && mReplayWriter.WriteBufferConsumed() > 0)
    {
        mCom->NewMsg(REPLAY_OUTGOING_DATA);
        mCom->PutBytes(mReplayWriter.WriteBufferConsumed(), mReplayWriter.GetDataWriteBuffer());
        mCom->EndMsg();
        mReplayWriter.ResetWriteBuffer();
    }

    if (mSettings[SEGMENT]->IsCapturing && mSegmentWriter.WriteBufferConsumed() > 0)
    {
        mCom->NewMsg(SEGMENT_OUTGOING_DATA);
        mCom->PutBytes(mSegmentWriter.WriteBufferConsumed(), mSegmentWriter.GetDataWriteBuffer());
        mCom->EndMsg();
        mSegmentWriter.ResetWriteBuffer();
    }
}

/**
  \brief Tells whether the playback stops at the first value that differs from the recording.
  \return  The playback's ModeNormal.
*/
// 0x83708730
const bool ReplayManager::IsNormalMode()
{
    JUICE_ASSERT(mPlaybackType == COMPLETE || mPlaybackType == SEGMENT);
    return mSettings[mPlaybackType]->ModeNormal;
}

/**
  \brief Tells whether every verification result is sent to the server.
  \return  The playback's ModeDebug.
*/
// 0x83708790
const bool ReplayManager::IsDebugMode()
{
    JUICE_ASSERT(mPlaybackType == COMPLETE || mPlaybackType == SEGMENT);
    return mSettings[mPlaybackType]->ModeDebug;
}

/**
  \brief Tells whether verification errors are ignored.
  \return  The playback's ModeIgnoreError.
*/
// 0x837087F0
const bool ReplayManager::IsForceSyncMode()
{
    JUICE_ASSERT(mPlaybackType == COMPLETE || mPlaybackType == SEGMENT);
    return mSettings[mPlaybackType]->ModeIgnoreError;
}

/**
  \brief Queues a verification result for the server (REPLAY_VERIFY_RESULT).
  \param fileName    Source file of the replayed value.
  \param lineNumber  Its line.
  \param result      1 if the value matched the recording.
  \param channel     Its channel.
*/
// 0x83708850
void ReplayManager::SendVerifyResult(const char *fileName, int lineNumber, int result, int channel)
{
    mCom->NewMsg(REPLAY_VERIFY_RESULT);
    mCom->PutString(fileName);
    mCom->PutInt(lineNumber);
    mCom->PutInt(result);
    mCom->PutInt(channel);
    mCom->EndMsg();
}

/**
  \brief Replays or records an unsigned value: while playing back the channel, the recorded value
         is read, verified against the game's and (if the channel is overwritten) returned instead;
         while recording, the value is written with as many bytes as it needs.
  \param data            The game's value.
  \param data_size       Its size in bits (for playback).
  \param channel_number  Its channel.
  \param fileName        Source file of the value (for verification messages).
  \param lineNumber      Its line.
  \return                The value the game should use.
*/
// 0x837088E0
unsigned int ReplayManager::AddOrGetData(unsigned int data, int data_size, ReplayChannel channel_number, const char *fileName, int lineNumber)
{
    if (IsReplaying() && CheckPlaybackMask(channel_number))
    {
        unsigned int temp_data = GetData(data_size, channel_number);

        if (CheckVerifyMask(channel_number))
        {
            int result = 1;
            if (data != temp_data)
                result = 0;

            HandleVerifyResult(fileName, lineNumber, result, channel_number, data, temp_data);
        }

        if (CheckOverWriteMask(channel_number))
            data = temp_data;
    }

    if (IsCapturing() && CheckRecordMask(channel_number))
    {
        // Recorded with only the bits it needs (the 32 is overwritten, as shipped).
        int data_size = 32;
        data_size = JuiceHook::Instance()->CalculateUsedBytes(data) * 8;
        AddData(data, data_size, channel_number);
    }

    return data;
}

/**
  \brief Signed version of AddOrGetData (see there).
  \param data            The game's value.
  \param data_size       Its size in bits (for playback).
  \param channel_number  Its channel.
  \param fileName        Source file of the value (for verification messages).
  \param lineNumber      Its line.
  \return                The value the game should use.
*/
// 0x83708AD8
int ReplayManager::AddOrGetSignedData(int data, int data_size, ReplayChannel channel_number, const char *fileName, int lineNumber)
{
    if (IsReplaying() && CheckPlaybackMask(channel_number))
    {
        int temp_data = GetData(data_size, channel_number);

        if (CheckVerifyMask(channel_number))
        {
            int result = 1;
            if (data != temp_data)
                result = 0;

            HandleVerifyResult(fileName, lineNumber, result, channel_number, data, temp_data);
        }

        if (CheckOverWriteMask(channel_number))
            data = temp_data;
    }

    if (IsCapturing() && CheckRecordMask(channel_number))
    {
        // Recorded with only the bits it needs (the 32 is overwritten, as shipped).
        int data_size = 32;
        data_size = JuiceHook::Instance()->CalculateUsedBytes(data) * 8;
        AddData(data, data_size, channel_number);
    }

    return data;
}

/**
  \brief Float version of AddOrGetData (see there); the value is stored as its 32 bits.
  \param data            The game's value.
  \param channel_number  Its channel.
  \param fileName        Source file of the value (for verification messages).
  \param lineNumber      Its line.
  \return                The value the game should use.
*/
// 0x83708CD0
float ReplayManager::AddOrGetData(float data, ReplayChannel channel_number, const char *fileName, int lineNumber)
{
    if (IsReplaying() && CheckPlaybackMask(channel_number))
    {
        float temp_data = GetData(channel_number);

        if (CheckVerifyMask(channel_number))
        {
            int result = 1;
            if (data != temp_data)
                result = 0;

            HandleVerifyResult(fileName, lineNumber, result, channel_number, data, temp_data);
        }

        if (CheckOverWriteMask(channel_number))
            data = temp_data;
    }

    if (IsCapturing() && CheckRecordMask(channel_number))
        AddData(data, channel_number);

    return data;
}

/**
  \brief String version of AddOrGetData: the length (16 bits), then one 8-bit entry per char.
         While playing back, the recorded string is verified char by char and, if the channel
         is overwritten, copied over the game's (which must be big enough).
  \param string          The game's string.
  \param channel_number  Its channel.
  \param fileName        Source file of the value (for verification messages).
  \param lineNumber      Its line.
*/
// 0x83708E88
void ReplayManager::AddOrGetData(char *string, ReplayChannel channel_number, const char *fileName, int lineNumber)
{
    if (IsReplaying() && CheckPlaybackMask(channel_number))
    {
        int temp_len = GetData(16, channel_number);
        int len = strlen(string);
        int result = 1;

        if (CheckVerifyMask(channel_number))
        {
            if (len != temp_len)
                result = 0;

            HandleVerifyResult(fileName, lineNumber, result, channel_number, len, temp_len);
            result = 1;
        }

        // The recorded string replaces the game's from here on.
        len = temp_len;
        result = 1;

        if (IsReplaying())
        {
            int n;
            char temp_char;

            for (n = 0; n < len; ++n)
            {
                temp_char = GetData(8, channel_number);

                if (CheckVerifyMask(channel_number))
                {
                    if (temp_char != string[n])
                        result = 0;

                    HandleVerifyResult(fileName, lineNumber, result, channel_number, string[n], temp_char);
                    result = 1;
                }

                if (CheckOverWriteMask(channel_number))
                    string[n] = temp_char;
            }

            string[n] = '\0';
        }
    }

    if (IsCapturing() && CheckRecordMask(channel_number))
    {
        int len = strlen(string);
        int data_size = 32;
        data_size = JuiceHook::Instance()->CalculateUsedBytes(len) * 8;
        AddData(len, data_size, channel_number);

        for (int n = 0; n < len; ++n)
            AddData(string[n], 8, channel_number);
    }
}

/**
  \brief Wide string version of AddOrGetData: the length (16 bits), then one 16-bit entry per
         char (see the char version).
  \param string          The game's string.
  \param channel_number  Its channel.
  \param fileName        Source file of the value (for verification messages).
  \param lineNumber      Its line.
*/
// 0x83709220
void ReplayManager::AddOrGetData(unsigned short *string, ReplayChannel channel_number, const char *fileName, int lineNumber)
{
    if (IsReplaying() && CheckPlaybackMask(channel_number))
    {
        int temp_len = GetData(16, channel_number);
        int len = GetWStrLen(string);
        int result = 1;

        if (CheckVerifyMask(channel_number))
        {
            if (len != temp_len)
                result = 0;

            HandleVerifyResult(fileName, lineNumber, result, channel_number, len, temp_len);
        }

        // The recorded string replaces the game's from here on.
        len = temp_len;
        result = 1;

        if (IsReplaying())
        {
            int n;
            unsigned short temp_short;

            for (n = 0; n < len; ++n)
            {
                temp_short = GetData(16, channel_number);

                if (CheckVerifyMask(channel_number))
                {
                    if (temp_short != string[n])
                        result = 0;

                    HandleVerifyResult(fileName, lineNumber, result, channel_number, string[n], temp_short);
                    result = 1;
                }

                if (CheckOverWriteMask(channel_number))
                    string[n] = temp_short;
            }

            string[n] = 0;
        }
    }

    if (IsCapturing() && CheckRecordMask(channel_number))
    {
        int len = GetWStrLen(string);
        int data_size = 32;
        data_size = JuiceHook::Instance()->CalculateUsedBytes(len) * 8;
        AddData(len, data_size, channel_number);

        for (int n = 0; n < len; ++n)
            AddData(string[n], 16, channel_number);
    }
}

/**
  \brief Byte buffer version of AddOrGetData: the length (16 bits), then one 8-bit entry per
         byte (see the char string version; no terminator is written on playback).
  \param data            The game's bytes.
  \param length          Their number.
  \param channel_number  Their channel.
  \param fileName        Source file of the value (for verification messages).
  \param lineNumber      Its line.
*/
// 0x837095C8
void ReplayManager::AddOrGetData(char *data, int length, ReplayChannel channel_number, const char *fileName, int lineNumber)
{
    if (IsReplaying() && CheckPlaybackMask(channel_number))
    {
        int temp_len = GetData(16, channel_number);
        int result = 1;

        if (CheckVerifyMask(channel_number))
        {
            if (length != temp_len)
                result = 0;

            HandleVerifyResult(fileName, lineNumber, result, channel_number, length, temp_len);
            result = 1;
        }

        // The recorded length replaces the game's from here on.
        length = temp_len;
        result = 1;

        if (IsReplaying())
        {
            int n;
            char temp_char;

            for (n = 0; n < length; ++n)
            {
                temp_char = GetData(8, channel_number);

                if (CheckVerifyMask(channel_number))
                {
                    if (temp_char != data[n])
                        result = 0;

                    HandleVerifyResult(fileName, lineNumber, result, channel_number, data[n], temp_char);
                    result = 1;
                }

                if (CheckOverWriteMask(channel_number))
                    data[n] = temp_char;
            }
        }
    }

    if (IsCapturing() && CheckRecordMask(channel_number))
    {
        int data_size = 32;
        data_size = JuiceHook::Instance()->CalculateUsedBytes(length) * 8;
        AddData(length, data_size, channel_number);

        for (int n = 0; n < length; ++n)
            AddData(data[n], 8, channel_number);
    }
}

/**
  \brief Counts the chars of a wide string.
  \param string  The string (may be NULL).
  \return        Its length.
*/
// 0x83709938
int ReplayManager::GetWStrLen(unsigned short *string)
{
    int len = 0;

    if (string != NULL)
    {
        while (string[len] != 0)
            ++len;
    }

    return len;
}

/**
  \brief Starts the complete replay as the server set it up (REPLAY_INIT): opens the recording to
         play back (REPLAY_OPEN_FILE) and/or creates the file to record (REPLAY_CREATE_FILE).
*/
// 0x83709988
void ReplayManager::Init()
{
    if (mEnabled)
    {
        mSettings[COMPLETE]->IsPlayingback = false;
        mSettings[COMPLETE]->IsCapturing = false;
        JuiceHook::Instance()->LogText("Juice: REPLAY ENABLED!\n");

        if (mIsReplaying)
        {
            JuiceHook::Instance()->LogText("JOYLOG: PLAYINGBACK!\n");
            SendReplayCommand(REPLAY_OPEN_FILE);
            mPlaybackType = COMPLETE;
            mSettings[mPlaybackType]->IsPlayingback = true;
            mReplayStreamer.ResetReadBuffer();
            mReplayStreamer.Enable();
        }

        if (mIsRecording)
        {
            SendReplayCommand(REPLAY_CREATE_FILE);
            mSettings[COMPLETE]->IsCapturing = true;
            mCurrentRecordMask = mSettings[COMPLETE]->RecordMask | mSettings[SEGMENT]->RecordMask;
        }
    }
}

/**
  \brief Stops recording the complete replay and has the server close its file.
*/
// 0x83709AD8
void ReplayManager::Save()
{
    StopCapturing();
    SendReplayCommand(REPLAY_CLOSE_FILE);
}

/**
  \brief Ends the playback: closes the file (a segment only when it was played to its end),
         stops its stream; the playback type is reset by the next Update.
*/
// 0x83709B20
void ReplayManager::StopReplaying()
{
    if (IsReplaying())
    {
        mIsReplaying = false;
        mSettings[mPlaybackType]->IsPlayingback = false;

        if ((mPlaybackType == SEGMENT && IsPlayBackComplete()) || mPlaybackType == COMPLETE)
            CloseFile();

        if (mPlaybackType == COMPLETE)
            mReplayStreamer.Disable();
        else if (mPlaybackType == SEGMENT)
            mSegmentStreamer.Disable();

        mResetPlaybackType = true;
        JuiceHook::Instance()->LogText("JUICE: STOP REPLAY!\n");
    }
}

/**
  \brief Pauses the playback.
*/
// 0x83709C40
void ReplayManager::Suspend()
{
    JUICE_ASSERT(mPlaybackType == COMPLETE || mPlaybackType == SEGMENT);
    mSettings[mPlaybackType]->IsPlayingback = false;
}

/**
  \brief Resumes the playback.
*/
// 0x83709CA8
void ReplayManager::Resume()
{
    JUICE_ASSERT(mPlaybackType == COMPLETE || mPlaybackType == SEGMENT);
    mSettings[mPlaybackType]->IsPlayingback = true;
}

/**
  \brief Resumes recording the complete replay.
*/
// 0x83709D10
void ReplayManager::StartCapturing()
{
    mSettings[COMPLETE]->IsCapturing = true;
}

/**
  \brief Pauses recording the complete replay.
*/
// 0x83709D28
void ReplayManager::StopCapturing()
{
    mSettings[COMPLETE]->IsCapturing = false;
}

/**
  \brief Tells whether a replay is playing back.
  \return  true while playing back.
*/
// 0x83709D40
const bool ReplayManager::IsReplaying()
{
    if (mPlaybackType == NONE)
        return false;

    return mSettings[mPlaybackType]->IsPlayingback;
}

/**
  \brief Waits until the stream being played back holds length bytes, pumping Juice for up to the
         extension's heartbeat time-out; if they do not come, Juice is disconnected and disabled.
  \param length  Number of bytes needed.
  \return        true if they are there (false also once the playback is complete).
*/
// 0x83709D80
const bool ReplayManager::CheckForData(int length)
{
    bool result = true;
    unsigned int timeToWait = IExtension::ActiveExtension()->GetHeartBeatTimeOut();

    if (IsPlayBackComplete())
        return false;

    // Update is skipped while the streams pump Juice from here.
    mInternalUpdate = true;

    if (mSettings[SEGMENT]->IsPlayingback == true)
        result = mSegmentStreamer.HasNBytes(length, timeToWait);
    else if (mSettings[COMPLETE]->IsPlayingback == true)
        result = mReplayStreamer.HasNBytes(length, timeToWait);
    else
        DebugSystem::Break();

    mInternalUpdate = false;

    if (!result)
    {
        JuiceHook::Instance()->DisconnectJuice();
        JuiceHook::Instance()->DisableJuice();
    }

    return result;
}

/**
  \brief Reads the next entry of the playback: a header byte (size in bytes << 4 | channel), then
         the data, least significant byte first.
  \param entry  Receives the channel, size and data.
*/
// 0x83709EA8
void ReplayManager::DecodeReplayEntry(ReplayEntry &entry)
{
    if (!CheckForData(1))
        return;

    unsigned char header = GetReplayHeader();
    IncrementPos(1, mPlaybackType);
    entry.DataSize = header >> 4;
    entry.ChannelNumber = header & 0xF;
    JUICE_ASSERT(entry.ChannelNumber != REPLAY_CHANNEL_NONE);

    const int size = entry.DataSize;

    if (!CheckForData(size))
        return;

    const unsigned char *buf = GetReplayBody(size);
    IncrementPos(size, mPlaybackType);

    unsigned int data = 0;

    for (int byte_num = 0; byte_num < size; ++byte_num)
    {
        data <<= 8;
        data |= buf[size - byte_num - 1];
    }

    entry.Data = data;
}

/**
  \brief Reads the next entry of the playback, which must be on the given channel; otherwise the
         playback is out of sync and stops. The playback also stops at the end of the file.
  \param channel_number  The channel expected.
  \return                The entry's data.
*/
// 0x83709FF8
unsigned int ReplayManager::GetEntry(int channel_number)
{
    ReplayEntry entry;

    DecodeReplayEntry(entry);

    if (entry.ChannelNumber != channel_number)
    {
        JuiceHook::Instance()->LogText("JOYLOG: DESYNC!\n");
        NotifyDesync();
        StopReplaying();
    }
    else if (IsPlayBackComplete())
    {
        JuiceHook::Instance()->LogText("JOYLOG: END OF FILE!\n");
        StopReplaying();
    }

    return entry.Data;
}

/**
  \brief Reads the next recorded value of a channel.
  \param channel_number  The channel.
  \return                The value.
*/
// 0x8370A0C0
unsigned int ReplayManager::GetData(int, ReplayChannel channel_number)
{
    unsigned int data = GetEntry(channel_number);
    return data;
}

/**
  \brief Reads the next recorded value of a channel, keeping its low data_size bits. The shifts
         are unsigned, so the value is not sign-extended (as shipped).
  \param data_size       Size of the value in bits.
  \param channel_number  The channel.
  \return                The value.
*/
// 0x8370A100
int ReplayManager::GetSignedData(int data_size, ReplayChannel channel_number)
{
    return GetEntry(channel_number) << (32 - data_size) >> (32 - data_size);
}

/**
  \brief Reads the next recorded float of a channel (stored as its 32 bits).
  \param channel_number  The channel.
  \return                The float.
*/
// 0x8370A150
float ReplayManager::GetData(ReplayChannel channel_number)
{
    union ReplayPayload
    {
        int i;
        float f;
    };

    ReplayPayload payload;
    payload.i = GetSignedData(32, channel_number);
    return payload.f;
}

/**
  \brief Reads recorded bytes of a channel. As shipped, each byte is read with the float GetData
         and converted, which does not undo AddData's 8-bit entries.
  \param data             Receives the bytes.
  \param data_size_bytes  Their number.
  \param channel_number   The channel.
*/
// 0x8370A1A0
void ReplayManager::GetData(void *data, int data_size_bytes, ReplayChannel channel_number)
{
    for (int n = 0; n < data_size_bytes; ++n)
        static_cast<char *>(data)[n] = static_cast<char>(GetData(channel_number));
}

/**
  \brief Tells whether the complete replay or a segment is recording.
  \return  true while recording.
*/
// 0x8370A230
const bool ReplayManager::IsCapturing()
{
    return mSettings[COMPLETE]->IsCapturing || mSettings[SEGMENT]->IsCapturing;
}

/**
  \brief Encodes an entry (header byte size << 4 | channel, then the data bytes, least significant
         first) and writes it to the recording streams.
  \param data            The value.
  \param data_size       Its size in bits.
  \param channel_number  Its channel.
*/
// 0x8370A278
void ReplayManager::AddEntry(int data, int data_size, int channel_number)
{
    static char MessageBuf[8];

    ReplayEntry entry;
    entry.Data = data;
    entry.DataSize = (data_size + 7) >> 3;
    entry.ChannelNumber = channel_number;

    char *pbuf = MessageBuf;
    JUICE_ASSERT(entry.ChannelNumber != REPLAY_CHANNEL_NONE);
    *pbuf = (entry.DataSize << 4) + entry.ChannelNumber;
    ++pbuf;

    unsigned int value = entry.Data;
    int byte_num = 0;

    for (byte_num = 0; byte_num < entry.DataSize; ++byte_num)
    {
        pbuf[byte_num] = static_cast<char>(value);
        value >>= 8;
    }

    pbuf += byte_num;
    SendReplayEntry(MessageBuf, byte_num + 1, static_cast<ReplayChannel>(channel_number));
}

/**
  \brief Records a value. After more entries in a row than the extension allows for the channel
         (NumberOfRepeatedReplayEntries), each further one yields the thread first.
  \param data            The value.
  \param data_size       Its size in bits.
  \param channel_number  Its channel.
*/
// 0x8370A390
void ReplayManager::AddData(int data, int data_size, ReplayChannel channel_number)
{
    int max_repeat = IExtension::ActiveExtension()->NumberOfRepeatedReplayEntries(channel_number);

    if (max_repeat > 0)
    {
        ++mNumRepeatEntries;

        if (mNumRepeatEntries > max_repeat)
            IExtension::ActiveExtension()->ThreadYield(1);
    }
    else
    {
        mNumRepeatEntries = 0;
    }

    AddEntry(data, data_size, channel_number);
}

/**
  \brief Records a float as its 32 bits.
  \param data            The float.
  \param channel_number  Its channel.
*/
// 0x8370A460
void ReplayManager::AddData(float data, ReplayChannel channel_number)
{
    AddData(*reinterpret_cast<int *>(&data), 32, channel_number);
}

/**
  \brief Records bytes, one 8-bit entry each.
  \param data             The bytes.
  \param data_size_bytes  Their number.
  \param channel_number   Their channel.
*/
// 0x8370A4B0
void ReplayManager::AddData(const void *data, int data_size_bytes, ReplayChannel channel_number)
{
    for (int n = 0; n < data_size_bytes; ++n)
        AddData(static_cast<const char *>(data)[n], 8, channel_number);
}

/**
  \brief Tells whether the next entry of the playback is on the given channel, without reading it.
  \param channel_num  The channel.
  \return             true if it is.
*/
// 0x8370A538
const bool ReplayManager::CheckNextEntry(ReplayChannel channel_num)
{
    if (!CheckForData(1))
        return false;

    unsigned char header = '0';

    if (mSettings[SEGMENT]->IsPlayingback == true)
        header = mSegmentStreamer.PeekChar();
    else if (mSettings[COMPLETE]->IsPlayingback == true)
        header = mReplayStreamer.PeekChar();

    int current_channel = header & 0xF;

    if (current_channel != channel_num)
        return false;

    return true;
}

/**
  \brief Tells whether a channel is played back.
  \param channel_num  The channel.
  \return             true if it is.
*/
// 0x8370A5F8
const bool ReplayManager::CheckPlaybackMask(ReplayChannel channel_num)
{
    return CheckMask(mPlaybackMask, channel_num);
}

/**
  \brief Tells whether a channel is recorded.
  \param channel_num  The channel.
  \return             true if it is.
*/
// 0x8370A640
const bool ReplayManager::CheckRecordMask(ReplayChannel channel_num)
{
    return CheckMask(mCurrentRecordMask, channel_num);
}

/**
  \brief Tells whether a channel's played back values are verified.
  \param channel_num  The channel.
  \return             true if they are.
*/
// 0x8370A688
const bool ReplayManager::CheckVerifyMask(ReplayChannel channel_num)
{
    if (mPlaybackType == NONE)
        return false;

    return CheckMask(mSettings[mPlaybackType]->VerifyMask, channel_num);
}

/**
  \brief Tells whether a channel's played back values replace the game's.
  \param channel_num  The channel.
  \return             true if they do.
*/
// 0x8370A700
const bool ReplayManager::CheckOverWriteMask(ReplayChannel channel_num)
{
    if (mPlaybackType == NONE)
        return false;

    return CheckMask(mSettings[mPlaybackType]->OverWriteMask, channel_num);
}

/**
  \brief Tests a channel's bit (1 << channel) in a mask.
  \param mask         The mask.
  \param channel_num  The channel.
  \return             true if the bit is set.
*/
// 0x8370A778
const bool ReplayManager::CheckMask(int mask, ReplayChannel channel_num)
{
    int bit_mask = 1;
    bit_mask <<= channel_num;

    if ((bit_mask & mask) > 0)
        return true;

    return false;
}

/**
  \brief Handles the file header (REPLAY_CHANNEL_FILE_HEADER): when playing back, reads the
         recorded channel mask, which limits the playback, verify and overwrite masks; when
         recording, writes the record mask. Then the platform, title, build and changelist go
         through Replay_AddOrGetData.
*/
// 0x8370A7C0
void ReplayManager::ProcessHeader()
{
    char game_platform[256];
    char game_title[256];
    char game_build[256];
    char game_changelist[256];

    strcpy(game_platform, "XBOX360");
    strcpy(game_title, IExtension::ActiveExtension()->GetTitleName());
    strcpy(game_build, IExtension::ActiveExtension()->GetBuildName());
    strcpy(game_changelist, IExtension::ActiveExtension()->GetChangeList());

    if (IsReplaying())
    {
        mSettings[mPlaybackType]->RecordMask = GetData(32, REPLAY_CHANNEL_FILE_HEADER);
        mPlaybackMask = mSettings[mPlaybackType]->RecordMask;
        mSettings[mPlaybackType]->VerifyMask &= mSettings[mPlaybackType]->RecordMask;
        mSettings[mPlaybackType]->OverWriteMask &= mSettings[mPlaybackType]->RecordMask;
    }

    if (mSettings[COMPLETE]->IsCapturing)
        AddData(mSettings[COMPLETE]->RecordMask, 32, REPLAY_CHANNEL_FILE_HEADER);

    JuiceHook::Instance()->Replay_AddOrGetData(game_platform, REPLAY_CHANNEL_FILE_HEADER, "", 0);
    JuiceHook::Instance()->Replay_AddOrGetData(game_title, REPLAY_CHANNEL_FILE_HEADER, "", 0);
    JuiceHook::Instance()->Replay_AddOrGetData(game_build, REPLAY_CHANNEL_FILE_HEADER, "", 0);
    JuiceHook::Instance()->Replay_AddOrGetData(game_changelist, REPLAY_CHANNEL_FILE_HEADER, "", 0);
}

/**
  \brief Handles a verification of a char: in debug mode the result goes to the server; in
         normal mode a mismatch is logged as a desync and ends the playback.
  \param fileName    Source file of the value.
  \param lineNumber  Its line.
  \param result      1 if the value matched the recording.
  \param channel     Its channel.
  \param game_val    The game's value.
  \param file_val    The recorded value.
*/
// 0x8370AAC8
void ReplayManager::HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, char game_val, char file_val)
{
    if (IsDebugMode())
    {
        SendVerifyResult(fileName, lineNumber, result, channel);
    }
    else if (IsNormalMode() && result == 0)
    {
        char buffer[256];
        sprintf(buffer, "Verification Fail - Mis-match between data has been found! %c game value does not equal %c replay file value", game_val, file_val);
        JuiceHook::Instance()->AssertLog(lineNumber, "HandleVerifyResult", fileName, "Desync", buffer);
        CloseFile();
        StopReplaying();
    }
}

/**
  \brief Handles a verification of an int (see the char version).
  \param fileName    Source file of the value.
  \param lineNumber  Its line.
  \param result      1 if the value matched the recording.
  \param channel     Its channel.
  \param game_val    The game's value.
  \param file_val    The recorded value.
*/
// 0x8370ABC0
void ReplayManager::HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, int game_val, int file_val)
{
    if (IsDebugMode())
    {
        SendVerifyResult(fileName, lineNumber, result, channel);
    }
    else if (IsNormalMode() && result == 0)
    {
        char buffer[256];
        sprintf(buffer, "Verification Fail - Mis-match between data has been found! %d game value does not equal %d replay file value", game_val, file_val);
        JuiceHook::Instance()->AssertLog(lineNumber, "HandleVerifyResult", fileName, "Desync", buffer);
        CloseFile();
        StopReplaying();
    }
}

/**
  \brief Handles a verification of an unsigned int (see the char version).
  \param fileName    Source file of the value.
  \param lineNumber  Its line.
  \param result      1 if the value matched the recording.
  \param channel     Its channel.
  \param game_val    The game's value.
  \param file_val    The recorded value.
*/
// 0x8370ACB0
void ReplayManager::HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, unsigned int game_val, unsigned int file_val)
{
    if (IsDebugMode())
    {
        SendVerifyResult(fileName, lineNumber, result, channel);
    }
    else if (IsNormalMode() && result == 0)
    {
        char buffer[256];
        sprintf(buffer, "Verification Fail - Mis-match between data has been found! %u game value does not equal %u replay file value", game_val, file_val);
        JuiceHook::Instance()->AssertLog(lineNumber, "HandleVerifyResult", fileName, "Desync", buffer);
        CloseFile();
        StopReplaying();
    }
}

/**
  \brief Handles a verification of a float (see the char version).
  \param fileName    Source file of the value.
  \param lineNumber  Its line.
  \param result      1 if the value matched the recording.
  \param channel     Its channel.
  \param game_val    The game's value.
  \param file_val    The recorded value.
*/
// 0x8370ADA0
void ReplayManager::HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, float game_val, float file_val)
{
    if (IsDebugMode())
    {
        SendVerifyResult(fileName, lineNumber, result, channel);
    }
    else if (IsNormalMode() && result == 0)
    {
        char buffer[256];
        sprintf(buffer, "Verification Fail - Mis-match between data has been found! %0.7e game value does not equal %0.7e replay file value", game_val, file_val);
        JuiceHook::Instance()->AssertLog(lineNumber, "HandleVerifyResult", fileName, "Desync", buffer);
        CloseFile();
        StopReplaying();
    }
}

/**
  \brief Handles a verification of an unsigned short (see the char version).
  \param fileName    Source file of the value.
  \param lineNumber  Its line.
  \param result      1 if the value matched the recording.
  \param channel     Its channel.
  \param game_val    The game's value.
  \param file_val    The recorded value.
*/
// 0x8370AEA0
void ReplayManager::HandleVerifyResult(const char *fileName, int lineNumber, int result, ReplayChannel channel, unsigned short game_val, unsigned short file_val)
{
    if (IsDebugMode())
    {
        SendVerifyResult(fileName, lineNumber, result, channel);
    }
    else if (IsNormalMode() && result == 0)
    {
        char buffer[256];
        sprintf(buffer, "Verification Fail - Mis-match between data has been found! %hu game value does not equal %hu replay file value", game_val, file_val);
        JuiceHook::Instance()->AssertLog(lineNumber, "HandleVerifyResult", fileName, "Desync", buffer);
        CloseFile();
        StopReplaying();
    }
}

} // namespace Juice
