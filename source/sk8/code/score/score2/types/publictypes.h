// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score public types of score2: scorable id queries (category, trick type, name, consumed and base id)
/// and the table from animation names to scorable ids.

#ifndef SCORE_SCORE2_TYPES_PUBLICTYPES_H
#define SCORE_SCORE2_TYPES_PUBLICTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "scaffold/util/FastString.h"
#include "score/trickpattern.h"

namespace eastl {

/// Hash of the animation names in animNameToScorableIDHashtable (EASTL has no generic hash; the
/// operator is defined in publictypes.cpp).
template <>
struct hash<Util::FastString<36> >
{
    size_t operator()(const Util::FastString<36> &name) const;
};

} // namespace eastl

namespace Sk8 {
namespace Score {

/// Static-initializer helper: its constructor fills animNameToScorableIDHashtable with the animation
/// name of every scorable id that an animation can trigger.
struct AnimScorableIDInitializer
{
    AnimScorableIDInitializer();
};

EScorableIDCategory GetScorableIDCategory(EScorableID s);

ETrickType GetTrickType(EScorableID s);

bool IsScorableIDATrick(EScorableID s);

bool IsScorableIDAMetric(EScorableID s);

const char *GetScorableIDString(EScorableID s);

EScorableID GetScorableIDConsumed(EScorableID s);

EScorableID GetBaseScorableID(EScorableID s);

EScorableID AnimNameToScorableID(const Util::FastString<36> &name);

bool IsValidScorableID(EScorableID s);

extern eastl::fixed_hash_map<Util::FastString<36>,enum EScorableID,139,140,1,eastl::hash<Util::FastString<36> >,eastl::equal_to<Util::FastString<36> >,0,eastl::allocator> animNameToScorableIDHashtable;

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_TYPES_PUBLICTYPES_H
