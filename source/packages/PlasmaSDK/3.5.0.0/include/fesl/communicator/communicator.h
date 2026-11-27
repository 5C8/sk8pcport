// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Communicator, the manager of Plasma's messenger features (friends, blocked users, recent players,
/// text messages, presence), and CommRef, the reference of a text message.

#ifndef FESL_COMMUNICATOR_COMMUNICATOR_H
#define FESL_COMMUNICATOR_COMMUNICATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/manager.h"
#include "fesl/messengertypes.h"

namespace Fesl {

class CommBlockList;
class CommFriendList;
class CommListener;
class CommLocalUser;
class CommMessageList;
class CommRecentPlayersList;
class PlasmaUser;
class ServiceHubImpl;
class Transaction;

/// The reference of a text message (CommTextMessage::GetReference), by which
/// CommMessageList::GetMessageByReference finds it again.
class CommRef
{
    unsigned int mCommRef;

public:
    // 0x833750A8
    CommRef(const CommRef &other)
    : mCommRef(other.mCommRef)
    {
    }

    // 0x83375028
    CommRef(unsigned int refId)
    : mCommRef(refId)
    {
    }

    // 0x833753D8
    bool operator==(const CommRef &other)
    {
        return mCommRef == other.mCommRef;
    }
};

/// The communicator (implemented by CommunicatorImpl, created by CreateCommunicator): its listeners, user
/// search, messages to several users, the friend, block and recent players lists, the local user and the
/// text message lists.
class Communicator : public Manager
{
public:
    virtual ~Communicator();

    virtual void AddListener(CommListener *) = 0;

    virtual void RemoveListener(CommListener *) = 0;

    virtual void FindUsers(const char *, bool, int) = 0;

    virtual void Broadcast(PlasmaUser *[], int, MessengerMessageType, const char *, const char *, int) = 0;

    virtual CommFriendList *GetFriendList() = 0;

    virtual CommBlockList *GetBlockList() = 0;

    virtual void SetMaxRecentPlayersCount(int) = 0;

    virtual int GetMaxRecentPlayersCount() const = 0;

    virtual CommRecentPlayersList *GetRecentPlayersList() = 0;

    virtual CommLocalUser *GetLocalUser() = 0;

    virtual void SetMaxMessageCount(int) = 0;

    virtual int GetMaxMessageCount() const = 0;

    virtual CommMessageList *GetAllTextMessages() = 0;

    virtual CommMessageList *GetSystemTextMessages() = 0;

    virtual int GetLastInternalError() = 0;
};

Manager *CreateCommunicator(ServiceHubImpl *shi);

void OnGameInviteNoticeStatic(Transaction *response, void *data);

void OnMutualRosterNoticeStatic(Transaction *response, void *data);

void OnReceiveNoticeStatic(Transaction *response, void *data);

void OnPingNoticeStatic(Transaction *response, void *data);

void OnUserNoticeStatic(Transaction *response, void *data);

void OnRosterNoticeStatic(Transaction *response, void *data);

void OnPresenceNoticeStatic(Transaction *response, void *data);

void OnAdminNoticeStatic(Transaction *response, void *data);

} // namespace Fesl

#endif // FESL_COMMUNICATOR_COMMUNICATOR_H
