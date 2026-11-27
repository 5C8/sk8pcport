// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FindPlayerService: interface of the FESL find-player service (presence in locations).

#ifndef FESL_FINDPLAYERSERVICE_H
#define FESL_FINDPLAYERSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"

namespace Fesl {

class ServiceHubImpl;
class Transaction;

/// Payload of the "kicked from location" event: the locationId (up to 128 characters).
class KickFromLocationResult
{
    char mLocation[128];

public:
    KickFromLocationResult(Transaction *ft);

    const char *GetLocation();
};

/// Interface of the FESL find-player service: the session enters a named location (killOtherSession
/// ends its other session there) and leaves it again (FIND_PLAYER_TXN_ENTER_LOCATION / _LEAVE_LOCATION).
class FindPlayerService : public Service
{
public:
    virtual ~FindPlayerService();

    virtual void EnterLocation(const char *locationId, bool killOtherSession, Transaction *ft) = 0;

    virtual void LeaveLocation(const char *locationId, Transaction *ft) = 0;
};

/// Creates the find-player service implementation for a service hub.
Service *CreateFindPlayerService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_FINDPLAYERSERVICE_H
