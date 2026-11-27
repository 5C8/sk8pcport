// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The interface of objects that submit data to the data tracking system (DataSystem).

#ifndef DATAMAN_IPROVIDEABLE_H
#define DATAMAN_IPROVIDEABLE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace DataSystem {

/// Implemented by an object that owns a DataProvider: SubmitNow submits its current state to it
/// (DataProviderManager::GatherAllData calls it before the provider gathers its data).
class IProvideable
{
public:
    virtual ~IProvideable()
    {
    }

    virtual void SubmitNow() = 0;
};

} // namespace DataSystem

#endif // DATAMAN_IPROVIDEABLE_H
