// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::HubSingle: owns the process-wide Plasma ServiceHub and Connection; Init creates them from the
/// TitleParameters, Idle pumps them and Destroy tears them down.

#ifndef FESL_HUBSINGLE_H
#define FESL_HUBSINGLE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class Connection;
class ServiceHub;
class TitleParameters;

/// Process-wide holder of the Plasma ServiceHub and Connection (static interface): Init creates them,
/// Instance and ConnInstance return them, Idle pumps them and Destroy tears them down.
class HubSingle
{
public:
    static int Init(const TitleParameters *titleParams);

    static ServiceHub *Instance();

    static Connection *ConnInstance();

    virtual ~HubSingle();

    static void Destroy();

    static void Idle();

private:
    HubSingle();
};

} // namespace Fesl

#endif // FESL_HUBSINGLE_H
