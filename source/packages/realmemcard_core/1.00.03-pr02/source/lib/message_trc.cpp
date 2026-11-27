// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageTrc: the message asking the game to show a TRC message.
/// The library shipped without debug info: rebuilt from the binary (layout, names of statics and locals are
/// reconstructions).

#include "realmemcard_core/message_trc.h"

namespace RealmcCore {

/**
  \brief A TRC message.
  \param trc         The texts and options to show (copied).
  \param cardStatus  The card status that led to it.
*/
// 0x83A53060
MessageTrc::MessageTrc(const Trc &trc, int cardStatus) : mTrc(trc), mCardStatus(cardStatus)
{
}

// 0x83A52948
MessageTrc::~MessageTrc()
{
}

/** \brief Hand the message to a processor. */
// 0x83A4F4D0
void MessageTrc::Apply(IMessageProcessor *processor) const
{
    processor->ProcessMessage(this);
}

} // namespace RealmcCore
