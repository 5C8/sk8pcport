// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageString: a message carrying an id and a string.
/// The library shipped without debug info: rebuilt from the binary (layout, names of statics and locals are
/// reconstructions; the order of the definitions follows the Skate 2 PDB's lines).

#include "realmemcard_core/message_string.h"

namespace RealmcCore {

/**
  \brief A message with an id and a string.
  \param strMessageId  The id (a task result for the Xenon tasks' done messages).
  \param strMessage    The string (copied).
*/
// 0x83A52748
MessageString::MessageString(int strMessageId, const eastl::basic_string<char,allocator> &strMessage)
    : mStrMessageId(strMessageId), mStrMessage(strMessage)
{
}

// 0x83A51FF8
MessageString::~MessageString()
{
}

/** \brief Hand the message to a processor. */
// 0x83A4F4B0
void MessageString::Apply(IMessageProcessor *mp) const
{
    mp->ProcessMessage(this);
}

} // namespace RealmcCore
