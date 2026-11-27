// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Types the Fesl achievement service shares with the achievement manager (history event kinds).

#ifndef FESL_ACHIEVEMENTTYPES_H
#define FESL_ACHIEVEMENTTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Kinds of achievement history event.
enum HistoryEventType
{
    ACHIEVEMENT_HISTORY_EVENT_NULL = 0,
    ACHIEVEMENT_HISTORY_EVENT_GRANTED = 1,
    ACHIEVEMENT_HISTORY_EVENT_UPDATED = 2,
    ACHIEVEMENT_HISTORY_EVENT_REMOVED = 3,
    ACHIEVEMENT_HISTORY_EVENT_EXPIRED = 4,
};

} // namespace Fesl

#endif // FESL_ACHIEVEMENTTYPES_H
