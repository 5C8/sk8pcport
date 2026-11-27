// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Naming: interface of the FESL naming service (host and address lookup).

#ifndef FESL_INTERNAL_NAMING_H
#define FESL_INTERNAL_NAMING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/callback.h"

namespace Fesl {

class DomainPartition;
class ServiceHubImpl;

/// Interface of the naming service (4 bytes, vtable only): resolves an address and the FESL, Messenger and Theater
/// connection hosts (the result comes back through a Functor2<int,int>), and keeps the default Theater, Messenger
/// and domain partition. Create makes the FeslNamingImpl.
class Naming
{
public:
    static Naming *Create(ServiceHubImpl *creatingObject);

    virtual ~Naming();

    virtual int GetAddress(const char *, int, Functor2<int,int> &) = 0;

    virtual int GetFeslConnHost(const char *, const char *, const char *, int, Functor2<int,int> &) = 0;

    virtual int GetMessengerConnHost(const char *, const char *, int, Functor2<int,int> &) = 0;

    virtual int GetTheaterConnHost(const char *, const char *, int, Functor2<int,int> &) = 0;

    virtual void SetDefaultTheater(const char *, int) = 0;

    virtual void SetDefaultMessenger(const char *, int) = 0;

    virtual const char *GetDefaultMessengerHostname() const = 0;

    virtual int GetDefaultMessengerPort() const = 0;

    virtual const DomainPartition *GetDefaultDomainPartition() const = 0;

    virtual void SetDefaultDomainPartition(const DomainPartition *) = 0;
};

} // namespace Fesl

#endif // FESL_INTERNAL_NAMING_H
