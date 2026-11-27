// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Idler: interface of objects the ServiceHub pumps from its idle loop.

#ifndef FESL_INTERNAL_IDLER_H
#define FESL_INTERNAL_IDLER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Interface of an object registered with ServiceHubImpl::AddIdler (Communicator, AchievementManager):
/// Idle is called with the current time in milliseconds on every pump of the hub until RemoveIdler.
class Idler
{
public:
    virtual ~Idler()
    {
    }

    virtual void Idle(unsigned long curMillis) = 0;
};

} // namespace Fesl

#endif // FESL_INTERNAL_IDLER_H
