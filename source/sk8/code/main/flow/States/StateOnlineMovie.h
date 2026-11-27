// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineMovie: the online movie (video) download and playback flow state.

#ifndef MAIN_FLOW_STATES_STATEONLINEMOVIE_H
#define MAIN_FLOW_STATES_STATEONLINEMOVIE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// The online movie state (STATE_OnlineMovie): fetches a video's URL, downloads it (or plays an AVI the server has)
/// and plays it; entered through DoMovieDownload or DoMovieView.
class StateOnlineMovie : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 12,
    };

private:
    __int64 mBlobId;
    eastl::basic_string<char,eastl::allocator> mUrl;
    int mError;
    bool mDisconnected;
    Sk8::Net::Ptr<Sk8::Net::IDownloadable> mDownloadable;
    Sk8::Net::Ptr<Sk8::Net::ITransaction> mTransaction;
    Sk8::Net::Ptr<StateMessage> mMessage;

public:
    // 0x82C62F68, 0x82C62F78 (on one line of the original header)
#line 28
    virtual StateType GetType() const { return STATE_OnlineMovie; } virtual const char *GetName() const { return "StateOnlineMovie"; }

    StateOnlineMovie(Manager *manager);

    void DoMovieDownload(__int64, const Sk8::Net::Ptr<Sk8::Net::IDownloadable> &blobId);

    void DoMovieView(__int64);

private:
#line 36
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

#line 38
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    void Reset();

    void GetUrlState(EventType event);

    void TryGetAviState(EventType event);

    void PlayState(EventType event);

    void DownloadState(EventType event);

    void PlayMovieFailed(EventType event);

    void CleanupMovieState(EventType event);
};

bool IsFlvMovie(const char *url);

void MakeAviName(const char *url, char *buffer, unsigned int bufferSize);

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEMOVIE_H
