// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path::IPathTrack: the interface Path drives a playing track through (implemented over the audio
/// library by PathTrackRWAudioCore), and the channel sets that route a track's channels.

#ifndef PATH_IPATHTRACK_H
#define PATH_IPATHTRACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>         // va_list, va_arg (ChannelSet::MapChannels)
#include "path.h"           // PATHSTATUS, PATHSUBBANKSTATUS

struct PATHTRACKINFO;       // map data (source/cmn/pathi.h); IPathTrack only keeps a pointer

namespace Path {

/// How the panner scales the gains of a channel set's output channels (AddChannelSet).
enum ChannelNormalization
{
    CHANNELNORM_UNIT = 0,
    CHANNELNORM_ADDITIVE = 1,
    CHANNELNORM_SQRT = 2,
};

/// One channel set of a track: which source channels are routed to which target channels
/// (MapChannels, from the RouteChannels argument list), with the front and rear speaker angles and
/// the gain normalization of its panner. The audio implementation derives Pan2D1ChannelSet from it.
class ChannelSet
{
public:
    short channelset;
    unsigned char numsourcechannels;
    unsigned char numtargetchannels;
    unsigned char sourcechannels[64];
    unsigned char targetchannels[64];
    float frontAngle;
    float rearAngle;
    ChannelNormalization normalization;

    ChannelSet()
    : channelset(-1),
          frontAngle(45.0),
          rearAngle(135.0),
          numsourcechannels(0),
          numtargetchannels(0),
          normalization(CHANNELNORM_UNIT)
    {
    }

    virtual ~ChannelSet()
    {
    }

    virtual void Release()
    {
    }

    virtual void Reset()
    {
        numsourcechannels = 0;
        sourcechannels[0] = 0;
        targetchannels[0] = 0;
    }

    /**
      \brief Sets the channel routing from a RouteChannels argument list.
      \param channel        First source channel; a negative one routes nothing.
      \param channels_list  The rest of the list: for each source channel its target channel, then
                            the next source channel, up to a negative source channel.
    */
    void MapChannels(int channel, va_list channels_list)
    {
        // channelset marks the set as in use (RouteChannels counts a set with a negative one as
        // new): it takes the first source channel, negative when the list routes nothing.
        channelset = channel;
        for (numsourcechannels = 0; channel >= 0; ++numsourcechannels)
        {
            sourcechannels[numsourcechannels] = channel;
            targetchannels[numsourcechannels] = va_arg(channels_list, int);
            channel = va_arg(channels_list, int);
        }
    }
};

/// A track as Path's player sees it: one stream or bank voice set with its requests, status,
/// volume, gain, sends and channel sets. Path keeps the levels here; the sound implementation
/// (IPathToSnd::CreateStreamTrack / CreateBankTrack) applies them. The sub-bank functions are for
/// bank tracks; the defaults here report none (-8).
class IPathTrack
{
protected:
    int mHandle;
    int mStatusCode;
    int mFXSendLevel;
    float mGain;
    int mDryLevel;
    int mVolume;
    int mMaxRequests;
    int mActiveRequests;
    int mUpdateStatus;
    void *mPlayOpts;
    PATHSTATUS mStatus;
    PATHTRACKINFO *mTrackInfo;
    int mMaxSubBanks;
    PATHSUBBANKSTATUS *mSubBanks;

public:
    IPathTrack();

    virtual ~IPathTrack();

    virtual void SetTrackInfo(PATHTRACKINFO *info)
    {
        mTrackInfo = info;
    }

    virtual void UpdateStatus() = 0;

    virtual int Stop() = 0;

    virtual int Pause(int) = 0;

    virtual void CheckStatus() = 0;

    virtual int GetPathStatus(PATHSTATUS *) = 0;

    virtual int ReadyForNewRequest() = 0;

    virtual int TimeRemaining(int) = 0;

    virtual int TimeBuffered() = 0;

    virtual int Play(int, unsigned int, int, int, unsigned int) = 0;

    virtual float GetGain()
    {
        return mGain;
    }

    virtual int SetGain(float) = 0;

    virtual int GetVolume()
    {
        return mVolume;
    }

    virtual int SetVolume(int) = 0;

    virtual void GetChannelsVolume(short, int &, int &, int &, int &) = 0;

    virtual void GetChannelsPosition(short, int &, int &, int &, int &) = 0;

    virtual int SetChannelsVolume(short, int, int, int, int) = 0;

    virtual int SetChannelsPosition(short, int, int, int, int) = 0;

    virtual void RouteChannels(short, int, ...) = 0;

    virtual void RemoveChannelSet(short) = 0;

    virtual void AddChannelSet(short, short, float, float, ChannelNormalization) = 0;

    virtual int GetDryLevel()
    {
        return mDryLevel;
    }

    virtual int SetDryLevel(int) = 0;

    virtual int GetFXSendLevel(int bus)
    {
        return mFXSendLevel;
    }

    virtual int SetFXSendLevel(int, int) = 0;

    virtual int GetPitchMult() = 0;

    virtual int SetPitchMult(int) = 0;

    virtual int GetStretchMult() = 0;

    virtual int SetStretchMult(int) = 0;

    virtual int GetHandle()
    {
        return mHandle;
    }

    virtual void *GetPlayOpts()
    {
        return mPlayOpts;
    }

    virtual void SetName(const char *) = 0;

    virtual void SetFilePath(char *path)
    {
    }

    virtual void StreamCache(char *, int) = 0;

    virtual void GetStreamCache(char *&, int &, int &) = 0;

    virtual int ModifyHold(int) = 0;

    virtual int GetNumSubBanks();

    virtual int GetMaxSubBanks();

    virtual PATHSUBBANKSTATUS *GetSubBankPtr(int subbanknum);

    virtual PATHSUBBANKSTATUS *GetAvailSubBankPtr();

    virtual int AddSubBank(int subbanknum, void *pbank);

    virtual int AddSubBankDone(int subbanknum);

    virtual int DetachSubBankHeader(int subbanknum, int status);

    virtual int RemoveSubBank(int subbanknum);
};

} // namespace Path

#endif // PATH_IPATHTRACK_H
