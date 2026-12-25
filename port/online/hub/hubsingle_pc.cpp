// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::HubSingle on PC (twin of packages/PlasmaSDK/3.5.0.0/source/hubsingle.cpp, selected in
/// bb_runtime.plasmasdk_main.cpp): the SDK's service hub and connection are made, idled and destroyed as in the
/// original, and with them the PC hub of online play (port/online/hub/hub.h). Instance and ConnInstance stay the
/// SDK's: its own code casts them to its implementations. The game sees the PC hub's through HubSingleGame
/// (port/online/hub/hubsingle_game.cpp).

#include "netconn.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/servicehubimpl.h"

#include "hub/hub.h"

// Init installed the default allocator / debug object (none was installed): Destroy removes them again.
static bool gInitedAllocator;
static bool gInitedDebug;
// Set while Idle runs: Destroy and a nested Idle from a callback fail a verify.
static bool gInsideHubSingleIdle;

namespace Fesl {

HubSingle::HubSingle()
{
}

HubSingle::~HubSingle()
{
    Destroy();
}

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

    FESL_VERIFY(ConnectionImpl::Instance() == NULL);

    int err = ConnectionImpl::Create(ServiceHubImpl::Instance(), titleParams->GetFrameworkParameters()->GetOptions());
    if (err != 0)
    {
        Destroy();
        err = ERR_INIT_FAIL;
    }
    else if (Sk8Online::Enabled())
    {
        // The PC hub over the SDK's (which keeps the achievements, telemetry and title parameters).
        Sk8Online::HubInit(ServiceHubImpl::Instance(), titleParams);
    }

    return err;
}

ServiceHub *HubSingle::Instance()
{
    return ServiceHubImpl::Instance();
}

Connection *HubSingle::ConnInstance()
{
    return ConnectionImpl::Instance();
}

void HubSingle::Destroy()
{
    FESL_VERIFY(!gInsideHubSingleIdle && "ERROR - HubSingle is Idling!!!");

    Sk8Online::HubDestroy();

    ConnectionImpl::Destroy();

    if (ServiceHubImpl::Instance() != NULL)
    {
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
        NetConnIdle();
    }

    if (serviceHubImpl != NULL)
    {
        serviceHubImpl->Idle();
    }

    Sk8Online::HubIdle();

    gInsideHubSingleIdle = false;
}

} // namespace Fesl
