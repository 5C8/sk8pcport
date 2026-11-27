// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::JuicePlasmaHelpers: Juice console helpers on the PlasmaSDK connections and singletons.

#ifndef FESL_JUICE_JUICEPLASMAHELPERS_H
#define FESL_JUICE_JUICEPLASMAHELPERS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Debug helpers for the Juice console: DisconnectFeslConn, DisconnectTheaterConn and DisconnectMessengerConn force the
/// connection closed (AriesConn::DebugForceConnectionClosed) of the service hub, and Get/SetInternalSingletons exchange
/// the title parameters, connection and service hub singletons.
class JuicePlasmaHelpers
{
public:
    static void DisconnectFeslConn();

    static void DisconnectTheaterConn();

    static void DisconnectMessengerConn();

    static void GetInternalSingletons(void **title, void **conn, void **hub);

    static void SetInternalSingletons(void *title, void *conn, void *hub);
};

} // namespace Fesl

#endif // FESL_JUICE_JUICEPLASMAHELPERS_H
