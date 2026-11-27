// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlasmaUserManager: interface of the Plasma user manager (lookup and tracking of PlasmaUser objects).

#ifndef FESL_COMMUNICATOR_PLASMAUSERMANAGER_H
#define FESL_COMMUNICATOR_PLASMAUSERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/manager.h"
#include "communicatortypes.h"

namespace Fesl {

class PlasmaUser;
class ServiceHubImpl;

/// Kinds of data a Plasma user subscribes to (presence, club info).
enum PlasmaDataSubscription
{
    PLASMA_USER_SUBSCRIPTION_PRESENCE = 0,
    PLASMA_USER_SUBSCRIPTION_CLUB_INFO = 1,
    PLASMA_USER_SUBSCRIPTION_MAX = 2,
};

/// Listener for the results of PlasmaUserManager user lookups.
class PlasmaUserManagerListener
{
public:
    virtual ~PlasmaUserManagerListener();

    virtual void OnLookupUser(PlasmaUser **, unsigned int, int) = 0;
};

/// Interface of the Plasma user manager: finds the PlasmaUser objects of the session by id, name, XUID or
/// reference number, looks up users it does not know yet (results go to the PlasmaUserManagerListener
/// listeners), and holds which data (presence, club info) is retrieved for each user source.
class PlasmaUserManager : public Manager
{
public:
    virtual ~PlasmaUserManager();

    virtual void AddListener(PlasmaUserManagerListener *listener) = 0;

    virtual void RemoveListener(PlasmaUserManagerListener *listener) = 0;

    virtual void SetDataRetrievalRule(PlasmaUserSource source, PlasmaDataSubscription subscription, bool value) = 0;

    virtual void ResetDataRetrievalRules() = 0;

    virtual PlasmaUser *GetById(__int64 id) = 0;

    virtual PlasmaUser *GetByName(const char *name) = 0;

    virtual PlasmaUser *GetByXuid(const unsigned __int64 *xuid) = 0;

    virtual PlasmaUser *GetByRef(int ref) = 0;

    virtual PlasmaUser *GetLocalUser() = 0;

    virtual const PlasmaUser *GetLocalMasterUser() const = 0;

    virtual void LookupUserByUserId(__int64 id) = 0;

    virtual void LookupUsersByUserId(const __int64 *ids, unsigned int userIdCount) = 0;

    virtual void LookupUserByUserName(const char *username) = 0;

    virtual void LookupUsersByUserName(const char **usernames, unsigned int userNameCount) = 0;

    virtual void LookupUserByXuid(const unsigned __int64 *xuid) = 0;

    virtual void LookupUsersByXuid(const unsigned __int64 *xuids, unsigned int xuidCount) = 0;

    virtual void DropLookedUpUser(PlasmaUser *user) = 0;

    virtual void DropLookedUpUsers(PlasmaUser **users, unsigned int userCount) = 0;
};

/// Creates the user manager implementation (PlasmaUserManagerImpl) for a service hub.
Manager *CreatePlasmaUserManager(ServiceHubImpl *sh);

} // namespace Fesl

#endif // FESL_COMMUNICATOR_PLASMAUSERMANAGER_H
