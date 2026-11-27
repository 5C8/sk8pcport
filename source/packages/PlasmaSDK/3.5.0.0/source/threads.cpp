// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Threads: the Plasma SDK's global critical section (a DirtySock NetCrit), shared by every
/// Threads implementation.

#include "dirtydefs.h"
#include "fesl/threads.h"

// The one critical section every Threads object guards ("PlasmaGlobalCrit").
static NetCritT sThreadsCrit;

namespace Fesl {







/**
  \brief Points the object at the global critical section and initializes it.
*/
// 0x8323FA20
Threads::Threads()
{
    mCrit = &sThreadsCrit;
    NetCritInit(mCrit, "PlasmaGlobalCrit");
}
/// Destroys the critical section.
// 0x8323FA80
Threads::~Threads()
{
    NetCritKill(mCrit);
    mCrit = NULL;
}




/// Enters the critical section (blocking); TryEnter below enters only when it is free and says whether it did.
// 0x8323FAC8
void Threads::Enter()
{
    NetCritEnter(mCrit);
}
// 0x8323FAF8
bool Threads::TryEnter()
{
    return NetCritTry(mCrit) > 0;
}


/// Leaves the critical section.
// 0x8323FB60
void Threads::Leave()
{
    NetCritLeave(mCrit);
}

} // namespace Fesl
