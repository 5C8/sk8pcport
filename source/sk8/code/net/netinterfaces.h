// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net interfaces of the online layer (event listeners and broadcasters, Plasma transactions,
/// uploads and downloads, Play Now filters and preferences, online tests, presence handles), the
/// enums they use, and NetUserData.

#ifndef NET_NETINTERFACES_H
#define NET_NETINTERFACES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"    // ContentType
#include "netforwards.h"
#include "netmemory.h"
#include "NetPtr.h"

namespace Fesl {

class Transaction;

} // namespace Fesl

namespace xcore {

class Allocator;

} // namespace xcore

namespace Sk8 {
namespace Net {

class IEventListener;
class Message;
class OutputEvent;
class PresenceManager;

/// How an upload ended (IUploadable::Close).
enum UploadResult
{
    UR_SUCCESS = 0,
    UR_CANCEL = 1,
    UR_NO_SERVER = 2,
    UR_ERROR = 3,
};

/// The stages of an upload (IUploadable::UploadStateChanged).
enum UploadState
{
    US_FINDING_SERVERS = 0,
    US_WAITING_FOR_NEXT_ATTEMPT = 1,
    US_CONNECTING = 2,
    US_PREPARING_UPLOAD = 3,
    US_UPLOADING = 4,
    US_WAITING_FOR_RESPONSE = 5,
    US_POSTING_BLOB = 6,
    US_ERROR = 7,
};

/// Whether an online user takes part in a game or watches it (NetUserData).
enum UserInGameStatus
{
    UIGS_Info_Not_Available = 0,
    UIGS_Participant = 1,
    UIGS_Observer = 2,
};

/// The online status a user shows (NetUserData).
enum UserOnlineStatus
{
    UOS_Unknown = 0,
    UOS_Busy = 1,
    UOS_Away = 2,
};

/// The rich presence of a local user: where in the game they are (IPresenceHandle::SetPresence).
enum NetPresence
{
    NP_SkatingIn = 0,
    NP_InSideKick = 1,
    NP_InBackpack = 2,
    NP_InMainMenu = 3,
    NP_InPauseMenu = 4,
    NP_InSkateShop = 5,
    NP_OnlineFreeSkatingIn = 6,
    NP_RankedTrickChallengeIn = 7,
    NP_RankedRaceEventIn = 8,
    NP_UnrankedTrickChallengeIn = 9,
    NP_UnrankedRaceEventIn = 10,
    NP_SkateTV = 11,
    NP_CAC = 12,
    NP_Inactive = 13,
};

// The reference-counted interfaces below are allocated from the online heap: their operator new
// takes a debug name and calls OnlineAlloc, operator delete calls OnlineFree.

/// A download target: makes the buffer the data is downloaded into, hears progress and the result.
class IDownloadable : public PtrBase
{
public:
    virtual void *CreateBuffer(unsigned int) = 0;

    virtual void DownloadProgress(int) = 0;

    virtual void DownloadComplete(int, void *, unsigned int) = 0;

    // 0x82CD1A08
    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    // 0x82CD6080
    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);
};

/// Sends output events and messages (with the id of their source) to the registered listeners.
class IEventBroadcaster
{
public:
    // 0x82CBC3E0
    virtual ~IEventBroadcaster()
    {
    }

    virtual void BroadcastEvent(const OutputEvent &, IEventListener *) = 0;

    virtual void BroadcastMessage(const Ptr<Message> &, __int64) = 0;
};

/// Receives the online layer's output events and messages (with the id of their source).
class IEventListener
{
public:
    // 0x829B1B20
    virtual ~IEventListener()
    {
    }

    virtual void OnEvent(const OutputEvent &) = 0;

    virtual void OnMessage(const Ptr<Message> &, __int64) = 0;
};

/// A test of the online layer: Execute starts it (reporting to a listener), IsActive while it runs.
class IOnlineTest : public PtrBase
{
public:
    virtual const char *GetName() = 0;

    virtual void Execute(IEventListener *) = 0;

    virtual bool IsActive() = 0;

    virtual void OnEvent(const OutputEvent &) = 0;

    // 0x82CBC458
    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    // 0x82CD0620
    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);
};

/// A Play Now (quick match) filter: a game attribute, its possible values and the chosen one.
class IPlayNowFilter : public PtrBase
{
public:
    virtual const char *GetAttributeName() = 0;

    virtual const char **GetPossibleValues() = 0;

    virtual unsigned int GetPossibleValuesCount() = 0;

    virtual const char *GetValue() = 0;

    // 0x82C1A900
    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    // 0x82C34840
    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);
};

/// A Play Now integer preference: attribute, weight and scale of the match fit, the value.
class IPlayNowIntegerPreference : public PtrBase
{
public:
    virtual const char *GetAttributeName() = 0;

    virtual unsigned int GetWeight() = 0;

    virtual unsigned int GetScale() = 0;

    virtual bool GetShouldSetOnServer() = 0;

    virtual int GetValue() = 0;

    // 0x82C1A908
    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    // 0x82C349D0
    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);
};

/// A Play Now string preference: attribute, weight, the value labels and their fit table, the value.
class IPlayNowStringPreference : public PtrBase
{
public:
    virtual const char *GetAttributeName() = 0;

    virtual unsigned int GetWeight() = 0;

    virtual const char **GetLabels() = 0;

    virtual unsigned int GetLabelCount() = 0;

    virtual float *GetFitTable() = 0;

    virtual unsigned int GetFitTableCount() = 0;

    virtual bool GetShouldSetOnServer() = 0;

    virtual const char *GetValue() = 0;

    // 0x82C1A910
    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    // 0x82C34908
    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);
};

/// A handle on a local user's rich presence: SetPresence sets it, the private Commit applies it
/// through a PresenceManager.
class IPresenceHandle : public PtrBase
{
public:
    // 0x82CD5D50
    virtual ~IPresenceHandle()
    {
    }

    virtual void SetPresence(NetPresence) = 0;

    virtual const char *GetName() const = 0;

    // 0x82CBC460
    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    // 0x82CCFB08
    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);

private:
    friend class PresenceStack;     // PresenceStack::Update commits the handles

    virtual bool Commit(PresenceManager &) = 0;
};

/// A transaction with the Plasma (Fesl) servers: started on a Fesl transaction with a completion
/// callback, cancelable; type, ids, error state, and whether it ends a chain of transactions.
class ITransaction : public PtrBase
{
public:
    virtual int OnStart(Fesl::Transaction *, void (*)(Fesl::Transaction *, void *), void *) = 0;

    virtual void OnCompleted(Fesl::Transaction *) = 0;

    virtual void Cancel() = 0;

    virtual unsigned int GetType() const = 0;

    virtual int GetTransactionId() const = 0;

    virtual int GetPlasmaTransactionId() const = 0;

    virtual bool HasError() const = 0;

    virtual int GetErrorCode() const = 0;

    virtual bool IsEndOfTransactionChain() = 0;

    // 0x82C1A8F0
    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    // 0x82C3DDF8
    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);
};

/// Content to upload: slot, type, size, extension and thumbnail of the content, reads of its data, and
/// the upload's progress and result.
class IUploadable : public PtrBase
{
public:
    virtual int GetContentSlot() const = 0;

    virtual ContentType GetContentType() const = 0;

    virtual unsigned int GetContentSize() const = 0;

    virtual const char *GetContentExtension() const = 0;

    virtual bool GetThumbnailData(void **, unsigned int *, xcore::Allocator &) = 0;

    virtual bool Open() = 0;

    virtual bool Read(unsigned int, unsigned int, void *) = 0;

    virtual void Close(UploadResult) = 0;

    virtual void UploadComplete(__int64) = 0;

    virtual void UploadStateChanged(UploadState, int) = 0;

    // 0x82C1A8F8
    static void *operator new(unsigned int size, const char *debugName)
    {
        return OnlineAlloc(size, debugName);
    }

    // 0x82C37FB8
    static void operator delete(void *ptr)
    {
        OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);
};

/// An online user as the friends and players lists show them: index, user id and name, whether they
/// play Skate and are online, rich presence text, joinability, in-game and online status, platform id.
struct NetUserData
{
    int index;
    __int64 userId;
    char name[32];
    bool isPlayingSkate;
    bool isOnline;
    char richPresence[128];
    bool isJoinable;
    UserInGameStatus userInGameStatus;
    UserOnlineStatus userOnlineStatus;
    PlatformData platformData;

    // 0x82C32448
    // (platformData is set by its own constructor; name and userOnlineStatus stay uninitialized.)
    NetUserData()
        : index(-1), userId(-1), isPlayingSkate(false), isOnline(false), isJoinable(false),
          userInGameStatus(UIGS_Info_Not_Available)
    {
        richPresence[0] = '\0';
    }
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETINTERFACES_H
