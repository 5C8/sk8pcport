// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::Message: the base of the memory-card messages.
/// The library shipped without debug info: rebuilt from the binary (layout, names of statics and locals are
/// reconstructions).

#include "realmemcard_core/message.h"

namespace RealmcCore {

/** \brief An empty message with no references. */
// 0x83A50EE8
Message::Message()
{
}

// 0x83A50020
Message::~Message()
{
}

/** \brief Hand the message to a processor (double dispatch on the message type). */
// 0x83A4F300
void Message::Apply(IMessageProcessor *processor) const
{
    processor->ProcessMessage(this);
}

} // namespace RealmcCore
