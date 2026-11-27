// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Processor: the base of the Juice managers (the communicator and the initialized/enabled flags).

#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceprocessor.h"

namespace Juice {

/**
  \brief Takes the hook's communicator; the manager starts initialized and enabled.
*/
// 0x83716CD8
Processor::Processor()
{
    mCom = JuiceHook::Instance()->GetJuiceCom();
    mInitialized = true;
    mEnabled = true;
}

/**
  \brief Takes the communicator the manager sends and reads through.
  \param communicator  The Juice communicator.
*/
// 0x83716D48
void Processor::Initialize(cJuiceCom *communicator)
{
    mCom = communicator;
}

} // namespace Juice
