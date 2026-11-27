// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubMemberImpl, MyClubMemberImpl and PendingClubMemberImpl: the members of a club the user looked up, the
/// members and pending members of the user's own clubs.

#ifndef FESL_INTERNAL_CLUBMANAGER_CLUBMEMBERIMPL_H
#define FESL_INTERNAL_CLUBMANAGER_CLUBMEMBERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/clubmanager/club.h"
#include "fesl/communicator/commuser.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/clubtypes.h"
#include "fesl/clubmanager/clubmember.h"
#include "fesl/internal/communicator/commuserimpl.h"
#include "fesl/internal/communicator/plasmauserimpl.h"
#include "fesl/internal/util.h"

namespace Fesl {

class Club;
class ClubImpl;
class ClubMemberListItem;
class CommGameInviteUserImpl;
class CommMessageList;
class CommMessageUserImpl;
class MyClubImpl;
class PlasmaUser;
class PlasmaUserImpl;
class Transaction;

// ClubImpl and MyClubImpl are incomplete in this header (clubimpl.h includes it: their inline members need the member
// classes complete), so the GetClub functions convert their club pointers with a cast. Club and MyClub are the first
// bases of ClubImpl and MyClubImpl, at offset 0, so the cast does what the implicit conversion would.

/// A member of a club the user looked up (32 bytes): the club, the user, the member's role and the member attributes
/// (names in the club manager's attribute name order, values in mAttributeArena).
class ClubMemberImpl : public ClubMember
{
    ClubImpl *mClub;
    PlasmaUserImpl *mUser;
    ClubMemberRole mRole;
    char **mAttributes;
    AllocationArena mAttributeArena;

public:
    // 0x833972D8
    virtual Club *GetClub() const
    {
        return reinterpret_cast<Club *>(mClub);
    }

    // 0x83397308
    virtual PlasmaUser *GetUser() const
    {
        return mUser;
    }

    // 0x83397338
    virtual ClubMemberRole GetRole() const
    {
        return mRole;
    }

    virtual const char *GetAttribute(const char *name) const;

    ClubMemberImpl();

    virtual ~ClubMemberImpl();

    void Clear();

    void SetData(ClubImpl *club, ClubMemberListItem *item);
};

/// A member of one of the user's own clubs (40 bytes): the club, the user, the member's role and attributes (which
/// the club's owner may change and Update sends), and the communicator helpers its game invitation and message
/// functions forward to; the presence functions forward to the Plasma user.
class MyClubMemberImpl : public MyClubMember
{
    MyClubImpl *mClub;
    PlasmaUserImpl *mUser;
    ClubMemberRole mRole;
    HeapArray<char [255]> mAttributes;
    CommGameInviteUserImpl *mGameInviteHelper;
    CommMessageUserImpl *mMessageHelper;

public:
    // 0x833974A8
    virtual MyClub *GetClub() const
    {
        return reinterpret_cast<MyClub *>(mClub);
    }

    // 0x833974D8
    virtual PlasmaUser *GetUser() const
    {
        return mUser;
    }

    // 0x83397508
    virtual ClubMemberRole GetRole() const
    {
        return mRole;
    }

    // 0x83397538
    virtual void SetRole(ClubMemberRole role)
    {
        mRole = role;
    }

    virtual const char *GetAttribute(const char *name) const;

    virtual void SetAttribute(const char *name, const char *value);

    virtual void Update();

    // 0x83397568
    virtual bool IsGameInviteReceived() const
    {
        return mGameInviteHelper->IsGameInviteReceived();
    }

    // 0x833975B0
    virtual void RespondToGameInvite(MessengerInviteResponse response)
    {
        mGameInviteHelper->RespondToGameInvite(response);
    }

    // 0x833975F8
    virtual void SendGameInvite()
    {
        mGameInviteHelper->SendGameInvite();
    }

    // 0x83397638
    virtual void RevokeGameInvite()
    {
        mGameInviteHelper->RevokeGameInvite();
    }

    // 0x83397678
    virtual bool IsGameInviteSent() const
    {
        return mGameInviteHelper->IsGameInviteSent();
    }

    // 0x833976C0
    virtual void SendAppMessage(const char *message)
    {
        mMessageHelper->SendAppMessage(message);
    }

    // 0x83397708
    virtual void SendTextMessage(const char *subject, const char *message, int secs)
    {
        mMessageHelper->SendTextMessage(subject, message, secs);
    }

    // 0x83397760
    virtual CommMessageList *GetMessages()
    {
        return mMessageHelper->GetMessages();
    }

    // 0x833977A8
    virtual void SetReceivingPresence(const bool presence)
    {
        mUser->SetReceivingPresence(presence);
    }

    // 0x833977F0
    virtual bool IsReceivingPresence() const
    {
        return mUser->IsReceivingPresence();
    }

    // 0x83397838
    virtual MessengerPresenceStatus GetPresenceStatus() const
    {
        return mUser->GetPresenceStatus();
    }

    // 0x83397880
    virtual const char *GetProductStatusText() const
    {
        return mUser->GetProductStatusText();
    }

    // 0x833978C8
    virtual const char *GetTitleString() const
    {
        return mUser->GetTitleString();
    }

    // 0x83397910
    virtual const char *GetRichPresence() const
    {
        return mUser->GetRichPresence();
    }

    // 0x83397958
    virtual unsigned int GetTitleId() const
    {
        return mUser->GetTitleId();
    }

    // 0x833979A0
    virtual bool IsPlayingSameTitle() const
    {
        return mUser->IsPlayingSameTitle();
    }

    // 0x833979E8
    virtual bool IsVoiceEnabled() const
    {
        return mUser->IsVoiceEnabled();
    }

    // 0x83397A30
    virtual bool IsJoinable() const
    {
        return mUser->IsJoinable();
    }

    // 0x83397A78
    virtual bool HasSuspendedTextMessages() const
    {
        return mUser->HasSuspendedTextMessages();
    }

    // 0x83397AC0
    virtual bool HasSuspendedMessages() const
    {
        return mUser->HasSuspendedMessages();
    }

    MyClubMemberImpl();

    virtual ~MyClubMemberImpl();

    void Clear();

    void SetData(MyClubImpl *club, ClubMemberListItem *item);

    void SetData(MyClubImpl *club, const char *name, __int64 id, ClubMemberRole role);

    // 0x83395C58
    __int64 GetUserId() const
    {
        return mUser->GetUserId();
    }

    void UpdateCb(Transaction *res, void *);
};

/// A pending member of one of the user's own clubs (16 bytes): a user who asked to join or was invited
/// (mPendingType), whom the club's owner can let in or turn away (AllowEntry).
class PendingClubMemberImpl : public PendingClubMember
{
    MyClubImpl *mClub;
    PlasmaUserImpl *mUser;
    PendingClubMember::ClubPendingType mPendingType;

public:
    // 0x83397C28
    virtual MyClub *GetClub() const
    {
        return reinterpret_cast<MyClub *>(mClub);
    }

    // 0x83397C58
    virtual PlasmaUser *GetUser() const
    {
        return mUser;
    }

    // 0x83397C88
    virtual PendingClubMember::ClubPendingType GetPendingType() const
    {
        return mPendingType;
    }

    virtual void AllowEntry(bool allow);

    PendingClubMemberImpl();

    virtual ~PendingClubMemberImpl();

    void Clear();

    void Init(MyClubImpl *club, const char *name, __int64 id, PendingClubMember::ClubPendingType type);

    // 0x83395D30
    __int64 GetUserId() const
    {
        return mUser->GetUserId();
    }

    // 0x83395D78
    void SetPendingType(PendingClubMember::ClubPendingType type)
    {
        mPendingType = type;
    }

    void AllowEntryCb(Transaction *res, void *data);

    void FinishApprovalCb();

    void RemovePendingMemberCb(Transaction *res, void *data);
};

} // namespace Fesl

#endif // FESL_INTERNAL_CLUBMANAGER_CLUBMEMBERIMPL_H
