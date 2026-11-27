// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubListener: the callback interface of the Fesl club manager.

#ifndef FESL_CLUBMANAGER_CLUBLISTENER_H
#define FESL_CLUBMANAGER_CLUBLISTENER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class Club;
class ClubInvite;
class ClubRequest;
class FieldValidationError;
class MyClub;
class MyClubMember;
class PendingClubMember;

/// Callback interface of the Fesl club manager (a Dispatcher<ClubListener> calls it): club creation, update and
/// destruction, club search, member changes, invites, membership requests and pending members.
class ClubListener
{
public:
    virtual ~ClubListener();

    virtual void OnClubCreated(MyClub *, int, FieldValidationError *) = 0;

    virtual void OnClubDestroyed(MyClub *, int) = 0;

    virtual void OnFindClubsComplete(bool, int) = 0;

    virtual void OnFindClubsByMembersComplete(int) = 0;

    virtual void OnClubLookupMemberInfoComplete(Club *, int) = 0;

    virtual void OnClubUpdateComplete(MyClub *, int, FieldValidationError *) = 0;

    virtual void OnClubUpdated(MyClub *) = 0;

    virtual void OnClubMemberUpdateComplete(MyClubMember *, int) = 0;

    virtual void OnClubMemberUpdated(MyClubMember *) = 0;

    virtual void OnClubMemberRemoved(MyClubMember *, int) = 0;

    virtual void OnClubMemberKicked(MyClubMember *) = 0;

    virtual void OnLeaveClub(MyClub *, int) = 0;

    virtual void OnClubInviteSent(PendingClubMember *, int) = 0;

    virtual void OnClubInviteResponseSent(ClubInvite *, int) = 0;

    virtual void OnClubInviteReceived(ClubInvite *) = 0;

    virtual void OnClubInviteRevoked(ClubInvite *) = 0;

    virtual void OnClubMembershipRequestSent(ClubRequest *, int) = 0;

    virtual void OnClubMembershipRequestCancelled(ClubRequest *, int) = 0;

    virtual void OnClubEntryResponse(Club *, bool) = 0;

    virtual void OnClubPendingMemberAdded(PendingClubMember *) = 0;

    virtual void OnClubAllowEntry(PendingClubMember *, bool, int) = 0;

    virtual void OnClubPendingMemberActivated(MyClubMember *) = 0;

    virtual void OnClubPendingMemberDeleted(PendingClubMember *) = 0;
};

} // namespace Fesl

#endif // FESL_CLUBMANAGER_CLUBLISTENER_H
