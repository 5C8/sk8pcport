// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::JuicePlasmaHelpers: Juice console helpers that drop the service hub's connections and exchange the
/// PlasmaSDK's internal singletons.

#include "fesl/internal/ariesconn.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/juice/juiceplasmahelpers.h"

namespace Fesl {

/**
  \brief Forces the service hub's Fesl connection closed, if there is a hub and it has one (debug aid).
*/
// 0x832E4C38
void JuicePlasmaHelpers::DisconnectFeslConn()
{
    if (ServiceHubImpl::Instance() != NULL)
    {
        AriesConn *conn = ServiceHubImpl::Instance()->GetFeslConn();
        if (conn != NULL)
        {
            conn->DebugForceConnectionClosed();
        }
    }
}

/**
  \brief Forces the service hub's theater connection closed, if there is a hub and it has one (debug aid).
*/
// 0x832E4CA0
void JuicePlasmaHelpers::DisconnectTheaterConn()
{
    if (ServiceHubImpl::Instance() != NULL)
    {
        AriesConn *conn = ServiceHubImpl::Instance()->GetTheaterConn();
        if (conn != NULL)
        {
            conn->DebugForceConnectionClosed();
        }
    }
}

/**
  \brief Forces the service hub's messenger connection closed, if there is a hub and it has one (debug aid).
*/
// 0x832E4D08
void JuicePlasmaHelpers::DisconnectMessengerConn()
{
    if (ServiceHubImpl::Instance() != NULL)
    {
        AriesConn *conn = ServiceHubImpl::Instance()->GetMessengerConn();
        if (conn != NULL)
        {
            conn->DebugForceConnectionClosed();
        }
    }
}

/**
  \brief Returns the PlasmaSDK's internal singletons, so that another module can share them.
  \param title  Receives the TitleParametersImpl instance.
  \param conn   Receives the ConnectionImpl instance.
  \param hub    Receives the ServiceHubImpl instance.
*/
// 0x832E4D70
void JuicePlasmaHelpers::GetInternalSingletons(void **title, void **conn, void **hub)
{
    *title = TitleParametersImpl::Instance();
    *conn = ConnectionImpl::Instance();
    *hub = ServiceHubImpl::Instance();
}

/**
  \brief Installs internal singletons obtained with GetInternalSingletons.
  \param title  The TitleParametersImpl instance.
  \param conn   The ConnectionImpl instance.
  \param hub    The ServiceHubImpl instance.
*/
// 0x832E4DC0
void JuicePlasmaHelpers::SetInternalSingletons(void *title, void *conn, void *hub)
{
    TitleParametersImpl::SetInstance(static_cast<TitleParametersImpl *>(title));
    ConnectionImpl::SetInstance(static_cast<ConnectionImpl *>(conn));
    ServiceHubImpl::SetInstance(static_cast<ServiceHubImpl *>(hub));
}

} // namespace Fesl
