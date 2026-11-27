// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::HubSingle: the process-wide Plasma ServiceHub and Connection (Init creates them from the title
/// parameters, Idle pumps them, Destroy tears them down with what Init set up).

#include "netconn.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/servicehubimpl.h"

// Init installed the default allocator / debug object (none was installed): Destroy removes them again.
static bool gInitedAllocator;
static bool gInitedDebug;
// Set while Idle runs: Destroy and a nested Idle from a callback fail a verify.
static bool gInsideHubSingleIdle;

namespace Fesl {














// 0x83230B18
HubSingle::HubSingle()
{
}
// 0x83230B58
HubSingle::~HubSingle()
{
    Destroy();
}
/// Creates the service hub and the connection for titleParams (which must be the TitleParametersImpl instance; else
/// ERR_INVALID_TITLE_PARAMS), installing the default allocator and debug object when the title installed none; ERR_OK,
/// or ERR_INIT_FAIL when the connection could not be created (everything Init set up is destroyed again).
// 0x83230B90
int HubSingle::Init(const TitleParameters *titleParams)
{
    FESL_VERIFY(titleParams != NULL && titleParams == TitleParametersImpl::Instance());
    if (titleParams == NULL || titleParams != TitleParametersImpl::Instance())
        return ERR_INVALID_TITLE_PARAMS;

    if (AllocatorImpl::InstanceNoCheck() == NULL)
    {
        Allocator::Init(NULL, NULL);
        gInitedAllocator = true;
    }
    if (Debug::Instance() == NULL)
    {
        Debug::Init();
        gInitedDebug = true;
    }

    FESL_VERIFY(ServiceHubImpl::Instance() == NULL);
    ServiceHubImpl::Create();

    // The connection works for the hub just created.
    FESL_VERIFY(ConnectionImpl::Instance() == NULL);

    int err = ConnectionImpl::Create(ServiceHubImpl::Instance(), titleParams->GetFrameworkParameters()->GetOptions());
    if (err != 0)
    {
        // Undo the hub, the title parameters and the allocator/debug object this call installed.
        Destroy();


        err = ERR_INIT_FAIL;
    }

    return err;
}
// 0x83230DB0
ServiceHub *HubSingle::Instance()
{
    return ServiceHubImpl::Instance();
}
// 0x83230DD8
Connection *HubSingle::ConnInstance()
{
    return ConnectionImpl::Instance();
}
// 0x83230E00
void HubSingle::Destroy()
{
    // Destroys the connection, the service hub and the title parameters, and the allocator and debug object
    // when Init installed them. Never from a callback that Idle made (Idle sets gInsideHubSingleIdle while it
    // runs): the objects would go away under it.
    FESL_VERIFY(!gInsideHubSingleIdle && "ERROR - HubSingle is Idling!!!");

    ConnectionImpl::Destroy();

    if (ServiceHubImpl::Instance() != NULL)
    {
        // Init made it (ServiceHubImpl::Create).
        ServiceHubImpl::Destroy();
    }
    if (TitleParametersImpl::Instance() != NULL)
    {
        TitleParametersImpl::DestroyInstance();
    }
    if (gInitedDebug)
    {
        Debug::Destroy();
    }
    if (gInitedAllocator)
    {
        Allocator::Destroy();
    }
}
/// Pumps the connection (or DirtySock while there is no connection), then the services.
// 0x83230EE8
void HubSingle::Idle()
{
    ServiceHubImpl *serviceHubImpl = ServiceHubImpl::Instance();

    FESL_VERIFY(!gInsideHubSingleIdle && "ERROR - HubSingle is already Idling!!!");
    gInsideHubSingleIdle = true;

    if (ConnectionImpl::Instance() != NULL)
    {
        ConnectionImpl::Instance()->Idle();
    }
    else
    if (serviceHubImpl != NULL && (serviceHubImpl->GetTitleParameters()->GetFrameworkParameters()->GetOptions() & FrameworkParameters::OPTION_DIRTYSOCK_NO_AUTO_IDLE) == 0)
    {
        // No connection (not created yet, or it failed): DirtySock still needs its idle calls, which the
        // connection makes otherwise, unless the title idles DirtySock itself
        // (OPTION_DIRTYSOCK_NO_AUTO_IDLE).


        NetConnIdle();
    }

    if (serviceHubImpl != NULL)
    {
        serviceHubImpl->Idle();
    }
    gInsideHubSingleIdle = false;
}

} // namespace Fesl
