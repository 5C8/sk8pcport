// (c) Electronic Arts. All Rights Reserved.

/// \file
/// UCrc32: the null identifier and the conversion from an EventSys name hash.

#include "ucrc.h"

#include "eventsys/runtime/eventsys.h"

const UCrc32 UCrc32::kNull;

/**
  \brief Takes over the value of an EventSys name hash (both hash names with stringhash32).
  \param rhs  The EventSys hash.
*/
// 0x837330D8
UCrc32::UCrc32(const EventSys::Hash32 &rhs)
: mCRC(rhs.Value)
{
}
