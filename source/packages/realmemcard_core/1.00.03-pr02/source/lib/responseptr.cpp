// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::ResponsePtr: the reference-counted pointer to a Response.
/// The library shipped without debug info: rebuilt from the binary (layout, names of statics and locals are
/// reconstructions; the order of the definitions follows the Skate 2 PDB's lines).

#include "realmemcard_core/responseptr.h"
#include "realmemcard_core/response.h"
#include "realmemcard_core/core_object_manager.h"

namespace RealmcCore {

/** \brief A pointer to the response impl (asserted non-null by MessagePtr). */
// 0x83A51360
ResponsePtr::ResponsePtr(const Response *impl) : MessagePtr(impl)
{
}

/** \brief Another pointer to rhs's response; goes through MessagePtr(const Message *), not its copy constructor. */
// 0x83A513A0
ResponsePtr::ResponsePtr(const ResponsePtr &rhs) : MessagePtr(rhs.mpImpl)
{
}

/** \brief A pointer to the shared empty response. */
// 0x83A51308
ResponsePtr::ResponsePtr() : MessagePtr(EMPTY_RESPONSE().mpImpl)
{
}

// 0x83A513E0
ResponsePtr::~ResponsePtr()
{
}

/** \brief The shared empty response pointer (ObjectManager's). */
// 0x83A4F540
const ResponsePtr &ResponsePtr::EMPTY_RESPONSE()
{
    return ObjectManager::GetEmptyResponsePtr();
}

/** \brief The value of the response pointed to. */
// 0x83A4F548
Response::Value ResponsePtr::GetValue() const
{
    return static_cast<const Response *>(mpImpl)->GetValue();
}

} // namespace RealmcCore
