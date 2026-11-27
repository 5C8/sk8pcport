// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::Response: the message that carries a response value.
/// The library shipped without debug info: rebuilt from the binary (layout, names of statics and locals are
/// reconstructions).

#include "realmemcard_core/response.h"

namespace RealmcCore {

/** \brief A response with the given value. */
// 0x83A51270
Response::Response(Response::Value val) : mVal(val)
{
}

// 0x83A50248
Response::~Response()
{
}

/** \brief Hand the response to a processor. */
// 0x83A4F520
void Response::Apply(IMessageProcessor *processor) const
{
    processor->ProcessMessage(this);
}

} // namespace RealmcCore
