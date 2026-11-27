// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateOnlineBase: the base of the online flow states: listens to the network while the state runs.

#include "StateOnlineBase.h"

#include "main/flow/FlowState.h"
#include "main/modules/debugfe.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/net.h"

namespace Sk8 {
namespace Flow {

/** \brief Entering the state: it starts listening to the network. */
// 0x82C4D0B0
#line 24
void StateOnlineBase::OnEnterState()
{
    StatePrintHelper(this).Print("Attach Net Listener\n");
    AttachListener();
}

/** \brief Leaving the state: it stops listening to the network. */
// 0x82C4D108
#line 32
void StateOnlineBase::OnLeaveState()
{
    StatePrintHelper(this).Print("Detach Net Listener\n");
    DetachListener();
}

/** \brief Registers the state as a listener of the network (once). */
// 0x82C3E090
#line 40
void StateOnlineBase::AttachListener()
{
    XCORE_ASSERT(mAttached == false);
    if (!mAttached)
    {
        mAttached = true;
        SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().RegisterListener(this);
    }
}

/** \brief Unregisters the state as a listener of the network. */
// 0x82C3E160
#line 52
void StateOnlineBase::DetachListener()
{
    XCORE_ASSERT(mAttached == true);
    if (mAttached)
    {
        SingletonHolder<Net::Network, DynamicMemorySingletonTypeTraits<Net::Network> >::Get().UnregisterListener(this);
        mAttached = false;
    }
}

/**
  \brief Shows a text in the debug front end's online status line, when the debug front end is the active module.
  \param status  The text.
*/
// 0x82C330F8
#line 64
void StateOnlineBase::DEBUG_SetOnlineStatus(const char *status)
{
    AppModule *module = SK8App->GetActiveModule();
    if (module != NULL && module->GetType() == DebugFE::MODULE_TYPE)
    {
        static_cast<DebugFE *>(module)->SetOnlineStatus(status);
    }
}

} // namespace Flow
} // namespace Sk8
