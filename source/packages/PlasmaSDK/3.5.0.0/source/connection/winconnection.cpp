// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::WinConnectionImpl: the Windows connection (PC twin of xb360connection.cpp): the shared connection states with
/// the Windows DirtySock connect states, and DirtySock startup. No XNotify listener and no Xbox LIVE game invites.

#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/internal/connection/connectionfsm.h"
#include "fesl/internal/connection/connectionstates.h"
#include "fesl/internal/connection/winconnectionimpl.h"
#include "fesl/internal/connection/winconnectionstates.h"
#include "fesl/titleparameters.h"

#include "netconn.h"
#include <string.h>

namespace Fesl {

WinConnectionImpl *WinConnectionImpl::msInstance;

WinConnectionImpl::WinConnectionImpl(ConnectionFSM *fsm) : ConnectionImpl(fsm)
{
    FESL_VERIFY(msInstance == NULL);
    msInstance = this;
}

WinConnectionImpl::~WinConnectionImpl()
{
    msInstance = NULL;
}

/// Adds the states of the Windows connection and the names the log shows.
void WinConnectionImpl::SetupStates()
{
    ConnectionFSM *fsm = GetFSM();

    fsm->AddState(CONNSID_Init, new ConnectionStates::Init(fsm));
    fsm->AddState(CONNSID_Preconnect, new ConnectionStates::Preconnect(fsm));
    fsm->AddState(CONNSID_PreconnectLAN, new ConnectionStates::PreconnectLAN(fsm));
    fsm->AddState(CONNSID_DirtyConnect, new ConnectionStates::WinDirtyConnect(fsm));
    fsm->AddState(CONNSID_DirtyConnectLAN, new ConnectionStates::WinDirtyConnectLAN(fsm));
    fsm->AddState(CONNSID_ConnectToFesl, new ConnectionStates::ConnectToFesl(fsm));
    fsm->AddState(CONNSID_ConnectToLAN, new ConnectionStates::ConnectToLAN(fsm));
    fsm->AddState(CONNSID_PromptLogin, new ConnectionStates::PromptLogin(fsm));
    fsm->AddState(CONNSID_PrepareForCreateAccount, new ConnectionStates::PrepareForCreate(fsm, true, true));
    fsm->AddState(CONNSID_PromptCreateUser, new ConnectionStates::PromptCreateUser(fsm));
    fsm->AddState(CONNSID_PromptSuggestedAccountNames, new ConnectionStates::PromptSuggestedAccountNames(fsm));
    fsm->AddState(CONNSID_PromptLoginSubAccount, new ConnectionStates::PromptLoginSubAccount(fsm));
    fsm->AddState(CONNSID_PromptSuggestedSubAccountNames, new ConnectionStates::PromptSuggestedSubAccountNames(fsm));
    fsm->AddState(CONNSID_MakeAuxiliaryConnections, new ConnectionStates::MakeAuxiliaryConnections(fsm));
    fsm->AddState(CONNSID_ConnectToSubsystems, new ConnectionStates::ConnectToSubsystems(fsm));
    fsm->AddState(CONNSID_Idle, new ConnectionStates::Idle(fsm));
    fsm->AddState(CONNSID_NonAuthIdle, new ConnectionStates::NonAuthIdle(fsm));
    fsm->AddState(CONNSID_DisconnectFromFesl, new ConnectionStates::DisconnectFromFesl(fsm));

    fsm->AddStateName(CONNSID_Init, "CONNSID_Init");
    fsm->AddStateName(CONNSID_Preconnect, "CONNSID_Preconnect");
    fsm->AddStateName(CONNSID_PreconnectLAN, "CONNSID_PreconnectLAN");
    fsm->AddStateName(CONNSID_DirtyConnect, "CONNSID_DirtyConnect");
    fsm->AddStateName(CONNSID_DirtyConnectLAN, "CONNSID_DirtyConnectLAN");
    fsm->AddStateName(CONNSID_ConnectToFesl, "CONNSID_ConnectToFesl");
    fsm->AddStateName(CONNSID_ConnectToLAN, "CONNSID_ConnectToLAN");
    fsm->AddStateName(CONNSID_PromptLogin, "CONNSID_PromptLogin");
    fsm->AddStateName(CONNSID_PrepareForCreateAccount, "CONNSID_PrepareForCreateAccount");
    fsm->AddStateName(CONNSID_PromptCreateUser, "CONNSID_PromptCreateUser");
    fsm->AddStateName(CONNSID_PromptSuggestedAccountNames, "CONNSID_PromptSuggestedAccountNames");
    fsm->AddStateName(CONNSID_PromptLoginSubAccount, "CONNSID_PromptLoginSubAccount");
    fsm->AddStateName(CONNSID_PromptSuggestedSubAccountNames, "CONNSID_PromptSuggestedSubAccountNames");
    fsm->AddStateName(CONNSID_MakeAuxiliaryConnections, "CONNSID_MakeAuxiliaryConnections");
    fsm->AddStateName(CONNSID_ConnectToSubsystems, "CONNSID_ConnectToSubsystems");
    fsm->AddStateName(CONNSID_Idle, "CONNSID_Idle");
    fsm->AddStateName(CONNSID_NonAuthIdle, "CONNSID_NonAuthIdle");
    fsm->AddStateName(CONNSID_DisconnectFromFesl, "CONNSID_DisconnectFromFesl");
}

/// Starts DirtySock unless the title runs it itself (the game passes OPTION_DIRTYSOCK_NO_AUTO_INIT and calls
/// NetConnStartup in Net::Network). There is no XNet layer to start on Windows.
int WinConnectionImpl::NetStartup()
{
    int initializeError = 0;

    if ((GetFSM()->GetConnInitFlags() & FrameworkParameters::OPTION_DIRTYSOCK_NO_AUTO_INIT) == 0 && NetConnStatus('open', 0, NULL, 0) == 0)
    {
        initializeError = NetConnStartup(NULL);
    }

    return initializeError;
}

void WinConnectionImpl::NetShutdown()
{
    NetShutdownCommon(0);
}

} // namespace Fesl
