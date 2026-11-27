// (c) Electronic Arts. All Rights Reserved.

/// \file
/// csiscore: System::SetUnmatchedInterfaceBehaviour and the behaviour setting it writes.
/// csiscore.lib shipped without debug info, so this file was rebuilt from the binary (the file name
/// is its __FILE__; the abort sits on the line the binary passes).

#include "csisi.h"

/// What Csis does when an InterfaceId does not match the loaded interface data (zero-initialized:
/// UNMATCHEDINTERFACE_FAIL).
Csis::UnmatchedInterface Csis::gUnmatchedInterface;

/**
  \brief Sets what Csis does when an InterfaceId does not match the loaded interface data.
  \param behaviour  UNMATCHEDINTERFACE_FAIL or UNMATCHEDINTERFACE_ABORT; any other value aborts.
  \return           RESULT_OK.
*/
// 0x831275E0
Csis::Result Csis::System::SetUnmatchedInterfaceBehaviour(UnmatchedInterface behaviour)
{
    // The value is stored before it is checked (as in the binary).
    gUnmatchedInterface = behaviour;

    if (behaviour < UNMATCHEDINTERFACE_FAIL || behaviour > UNMATCHEDINTERFACE_ABORT)
        AbortMessage(__FILE__, __LINE__, "Csis::System::SetUnmatchedInterfaceBehaviour - INVALID BEHAVIOUR.");

    return RESULT_OK;
}
