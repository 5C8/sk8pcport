// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Manager: the base of PlasmaSDK's managers (game browser, game manager, communicator, ...),
/// which ServiceHubImpl keeps by ManagerType and deletes through this class.

#ifndef FESL_MANAGER_H
#define FESL_MANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class Manager
{
public:
    virtual ~Manager();
};

} // namespace Fesl

#endif // FESL_MANAGER_H
