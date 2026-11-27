// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ClubManager: the interface of the club manager (club searches, the user's clubs, invitations and membership
/// requests).

#ifndef FESL_CLUBMANAGER_CLUBMANAGER_H
#define FESL_CLUBMANAGER_CLUBMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/manager.h"
#include "fesl/namevaluepair.h"
#include "fesl/clubtypes.h"

namespace Fesl {

class Club;
class ClubInvite;
class ClubListener;
class ClubMember;
class ClubRequest;
class MyClub;
class PlasmaUser;
class ServiceHubImpl;

/// Interface of the club manager (4 bytes, vtable only; implemented by ClubManagerImpl): finds clubs by name, id or
/// member, gives the clubs and club members of users, the user's own clubs, invitations and membership requests, and
/// creates and destroys clubs. Results arrive through the ClubListeners.
class ClubManager : public Manager
{
public:
    virtual ~ClubManager();

    virtual void AddListener(ClubListener *listener) = 0;

    virtual void RemoveListener(ClubListener *listener) = 0;

    virtual int GetLastInternalError() = 0;

    virtual void FindClubs(const __int64 ids[], int numClubs, bool getMemberInfo) = 0;

    virtual void FindClubs(const char *searchPattern, int resultsPerLookup, bool getMemberInfo) = 0;

    virtual void RetrieveNextFindResults() = 0;

    virtual void DropFoundClubList() = 0;

    virtual int GetFoundClubListCount() = 0;

    virtual Club *GetFoundClubByIndex(int index) = 0;

    virtual void FindClubsByMembers(const __int64 ids[], int numIds, bool getMemberInfo) = 0;

    virtual void DropFoundClubByMemberList() = 0;

    virtual Club *GetClubByClubId(__int64 id) = 0;

    virtual Club *GetClubByUser(PlasmaUser *user) = 0;

    virtual Club *GetClubByUser(__int64 id) = 0;

    virtual ClubMember *GetClubMemberByUser(PlasmaUser *user) = 0;

    virtual ClubMember *GetClubMemberByUser(__int64 id) = 0;

    virtual int GetMyClubCount() = 0;

    virtual MyClub *GetMyClubByIndex(int index) = 0;

    virtual MyClub *GetMyClubByClubId(__int64 id) = 0;

    virtual int GetClubInviteCount() = 0;

    virtual ClubInvite *GetClubInviteByIndex(int index) = 0;

    virtual int GetClubRequestCount() = 0;

    virtual ClubRequest *GetClubRequestByIndex(int index) = 0;

    virtual void CreateClub(const char *name, const char *desc, ClubAccess access, ClubState state, const NameValuePair<char const *> attribs[], unsigned int attribCount) = 0;

    virtual void DestroyClub(MyClub *club) = 0;
};

Manager *CreateClubManager(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_CLUBMANAGER_CLUBMANAGER_H
