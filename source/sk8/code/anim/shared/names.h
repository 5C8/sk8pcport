// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shared empty names (Util::FastString<30>) for animation property and bone names.

#ifndef ANIM_SHARED_NAMES_H
#define ANIM_SHARED_NAMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "render/materials/gameeffects.h"

// Const in the binary (mangled ...@@B); nullStringName is the default of the name fields of the physics data.
extern const Util::FastString<30> nullStringName;
extern const Util::FastString<30> nullBoneName;

#endif // ANIM_SHARED_NAMES_H
