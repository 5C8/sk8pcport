// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::RefCount: the atomic reference count of the memory-card messages and tasks.
/// The library shipped without debug info: rebuilt from the binary (layout follows the assert line; names of locals
/// are reconstructions).
#include "realmemcard_core/message.h"
#include "eaassert/eaassert.h"
namespace RealmcCore {

/** \brief Start with no references. */
// 0x83A500F8
RefCount::RefCount() : mRefCnt(0)
{
}
/** \brief Add a reference (the count changes even through a const object). \return The new count. */
// 0x83A50170
int RefCount::AddRef() const
{
    return const_cast<RefCount *>(this)->mRefCnt.Increment();
}
/** \brief Drop a reference; the last one calls Unreferenced. \return The new count (asserted not negative). */
// 0x83A50198
int RefCount::Release()
{
    const int refno = mRefCnt.Decrement();
    if (refno == 0)
        Unreferenced();
    else
        EA_ASSERT(refno >= 0);
    return refno;
}

/** \brief Called when the last reference is released: deletes the object. */
// 0x83A4F500
void RefCount::Unreferenced()
{
    delete this;
}

// 0x83A4F4F0
RefCount::~RefCount()
{
}

} // namespace RealmcCore
