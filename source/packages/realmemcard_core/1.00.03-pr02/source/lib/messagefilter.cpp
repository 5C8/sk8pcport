// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageFilter: the base class of the memory card message filters.
/// The library shipped without debug info: rebuilt from the binary (layout, names of statics and locals are
/// reconstructions; the order of the definitions follows the Skate 2 PDB's lines).

#include "realmemcard_core/messagefilter.h"
#include "realmemcard_core/core_object_manager.h"

namespace RealmcCore {

/**
  \brief A filter of the given state's messages; the response starts empty.
  \param state  The memory card state the filter works for.
*/
// 0x83A51D98
MessageFilter::MessageFilter(MemcardState *state) : mState(state)
{
}

// 0x83A51EA8
MessageFilter::~MessageFilter()
{
}

/** \brief The shared continue response (ObjectManager's): the filter has no answer of its own. */
// 0x83A4F340
const ResponsePtr &MessageFilter::RESPONSE_CONTINUE()
{
    return ObjectManager::GetResponseContinuePtr();
}

/**
  \brief Let the message apply itself to this filter and return the response.
  \param message  The message.
  \return         RESPONSE_CONTINUE unless the ProcessMessage overload the message picks sets another response.
*/
// 0x83A526E0
ResponsePtr MessageFilter::FilterMessage(const MessagePtr &message)
{
    mResponse = RESPONSE_CONTINUE();
    message.Apply(this);
    return mResponse;
}

/** \brief Return the filter to its initial state (nothing to do in the base). */
// 0x83A4F348
void MessageFilter::Reset()
{
}

} // namespace RealmcCore
