// (c) Electronic Arts. All Rights Reserved.
/// \file
/// RealmcCore::ObjectManager: creates and releases the shared empty message, empty response and continue response.
/// The library shipped without debug info: rebuilt from the binary (layout follows the assert lines; names are guesses).
#include "realmemcard_core/core_object_manager.h"
#include "realmemcard_core/responseptr.h"
#include "eaassert/eaassert.h"
namespace RealmcCore {
/** \brief Create the shared empty message, empty response and continue response (asserts they do not exist yet). */
// 0x83A519E8
void ObjectManager::Initialize()
{
    EA_ASSERT_MSG(mEmptyMessagePtr == NULL, "RealmcCore::ObjectManager already initialized");
    EA_ASSERT_MSG(mEmptyResponsePtr == NULL, "RealmcCore::ObjectManager already initialized");
    EA_ASSERT_MSG(mResponseContinuePtr == NULL, "RealmcCore::ObjectManager already initialized");

    mEmptyMessagePtr = new MessagePtr(new Message());
    mEmptyResponsePtr = new ResponsePtr(new Response(Response::NONE));
    mResponseContinuePtr = new ResponsePtr(new Response(Response::TOTAL)); // the value past the last option

    EA_ASSERT(mEmptyMessagePtr != NULL);
    EA_ASSERT(mEmptyResponsePtr != NULL);
    EA_ASSERT(mResponseContinuePtr != NULL);
}
/** \brief Release the shared objects created by Initialize. */
// 0x83A4E368
void ObjectManager::Finalize()
{
    delete mEmptyMessagePtr;
    delete mEmptyResponsePtr;
    delete mResponseContinuePtr;
    mEmptyMessagePtr = NULL;
    mEmptyResponsePtr = NULL;
    mResponseContinuePtr = NULL;
}
/** \brief The shared empty message, empty response and continue response (each asserts that Initialize ran). */
// 0x83A4E3F8
const MessagePtr &ObjectManager::GetEmptyMessagePtr()
{
    EA_ASSERT_MSG(mEmptyMessagePtr != NULL, "RealmcCore::ObjectManager was not initialized");
    return *mEmptyMessagePtr;
}
// 0x83A4E470
const ResponsePtr &ObjectManager::GetEmptyResponsePtr()
{
    EA_ASSERT_MSG(mEmptyResponsePtr != NULL, "RealmcCore::ObjectManager was not initialized");
    return *mEmptyResponsePtr;
}
// 0x83A4E4E8
const ResponsePtr &ObjectManager::GetResponseContinuePtr()
{
    EA_ASSERT_MSG(mResponseContinuePtr != NULL, "RealmcCore::ObjectManager was not initialized");
    return *mResponseContinuePtr;
}

MessagePtr *ObjectManager::mEmptyMessagePtr = NULL;
ResponsePtr *ObjectManager::mEmptyResponsePtr = NULL;
ResponsePtr *ObjectManager::mResponseContinuePtr = NULL;

} // namespace RealmcCore
