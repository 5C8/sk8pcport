// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score debug names of the trick metric and trick type enums.

#ifndef SCORE_SCOREDEBUG_H
#define SCORE_SCOREDEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trickpattern.h"
#include "score/trickscoringsettings.h"

namespace Sk8 {
namespace Score {

const char *TrickMetricTypeToString(ETrickMetricType trickMetricType);

const char *TrickTypeToString(ETrickType trickType);

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCOREDEBUG_H
