// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Service and Fesl::ServiceImpl: what every Plasma service does through its transactor (error strings,
/// the state of the connection's state machine and its listeners).

#include "fesl/service.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/statemachine.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/transactorpacketize.h"

namespace Fesl {


















// 0x83236D20
Service::~Service()
{
}




// 0x83236D50
bool Service::GetErrorString(const Transaction *ft, char *buffer, unsigned int size)
{
    TransactorImpl *ti = static_cast<TransactorImpl *>(GetTransactor());
    TransactorPacketize *tp = ti->GetPacketize();
    return tp->GetErrorString(ft, buffer, size);
}

/**
  \brief Gets the state of the service's connection (its transactor's state machine).
*/
// 0x83236DE0
int ServiceImpl::GetState()
{
    TransactorImpl *ti = static_cast<TransactorImpl *>(GetTransactor());
    return ti->GetStateMachine()->GetState();
}




// 0x83236E58
void ServiceImpl::AddStateListener(StateMachineListener *sml, void *listenerInfo)
{
    TransactorImpl *ti = static_cast<TransactorImpl *>(GetTransactor());
    ti->GetStateMachine()->AddListener(sml, listenerInfo);
}

/**
  \brief Removes a listener from the state machine of the service's connection.
*/
// 0x83236ED8
void ServiceImpl::RemoveStateListener(StateMachineListener *sml)
{
    TransactorImpl *ti = static_cast<TransactorImpl *>(GetTransactor());
    ti->GetStateMachine()->RemoveListener(sml);
}

} // namespace Fesl
