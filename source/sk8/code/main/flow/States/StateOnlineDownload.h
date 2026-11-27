// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineDownload: the online flow state that downloads a file (blob, URL or content slot).

#ifndef MAIN_FLOW_STATES_STATEONLINEDOWNLOAD_H
#define MAIN_FLOW_STATES_STATEONLINEDOWNLOAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"
#include "rw/core/filesys/async.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// Downloads one file for an IDownloadable: from a blob id, a URL or a content type and slot (the transaction
/// gets the URL and headers, then the file is read in chunks through an rw async file operation); errors
/// end in ErrorState with the error code.
class StateOnlineDownload : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 5,
    };

private:
    Sk8::Net::ContentType mType;
    int mSlot;
    __int64 mBlobId;
    eastl::basic_string<char,eastl::allocator> mUrl;
    int mError;
    void *mBuffer;
    unsigned int mSize;
    Sk8::Net::Ptr<Sk8::Net::IDownloadable> mDownloadable;
    Sk8::Net::Ptr<Sk8::Net::ITransaction> mTransaction;
    rw::core::filesys::Handle *mHandle;
    rw::core::filesys::AsyncOp mAsyncOp;
    unsigned int mReadPos;
    unsigned int mReadSize;

public:
    // 0x82C61188
    virtual StateType GetType() const
    {
        return STATE_OnlineDownload;
    }

    virtual const char *GetName() const
    {
        return "StateOnlineDownload";
    }

    StateOnlineDownload(Manager *manager);

    void DoFileDownload(__int64 blobId, const Sk8::Net::Ptr<Sk8::Net::IDownloadable> &downloadable);

    void DoFileDownload(const char *url, const Sk8::Net::Ptr<Sk8::Net::IDownloadable> &downloadable);

    void DoFileDownload(Sk8::Net::ContentType type, int slot, const Sk8::Net::Ptr<Sk8::Net::IDownloadable> &downloadable);

private:
    // 0x82C611A8
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
    {
        return false;
    }

    // 0x82C611B8
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
    {
        return FR_NotFiltered;
    }

    // Never entered by message (the binary's assert reports line 32 of the original header).
    // 0x82C611C8
#line 32
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnLeaveState();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    void Reset();

    void GetBlobState(EventType event);

    void GetUrlState(EventType event);

    void GetHeadersState(EventType event);

    void WaitState(EventType event);

    void GetFileState(EventType event);

    void OpenFileState(EventType event);

    void ReadFileState(EventType event);

    void TransitionToError(int errorCode);

    void ErrorState(EventType event);

    void ReadNextChunk();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEDOWNLOAD_H
