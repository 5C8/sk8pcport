// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Skater names: the skeleton part names and the playback data and ACS names of the skater.

#ifndef ANIM_SKATERNAMES_H
#define ANIM_SKATERNAMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "anim/animtree/clip.h"
#include "physics/skeleton/physicsskeleton.h"

namespace Sk8 {
namespace Skater {
namespace Skeleton {

// Names of the parts of the skater skeleton (torso, head, arms, legs, skateboard and trucks, hands, face and its
// offsets) as FastStrings of 36 characters; const in the binary's symbols.
extern const Util::FastString<36> szTorso;
extern const Util::FastString<36> szHead;
extern const Util::FastString<36> szArms;
extern const Util::FastString<36> szLegs;
extern const Util::FastString<36> szSkateboard;
extern const Util::FastString<36> szSkateboard_Trucks;
extern const Util::FastString<36> szLeftHand;
extern const Util::FastString<36> szRightHand;
extern const Util::FastString<36> szFace;
extern const Util::FastString<36> szFace0;
extern const Util::FastString<36> szFace_Offset0;
extern const Util::FastString<36> szFace1;
extern const Util::FastString<36> szFace_Offset1;
extern const Util::FastString<36> szFace2;
extern const Util::FastString<36> szFace_Offset2;

} // namespace Skeleton

namespace Names {

// Names of the skater's playback data (skater, hands, face, full) and of the matching ACS entries.
extern const Util::FastString<36> szSkaterPlaybackData;
extern const Util::FastString<36> szSkaterLeftHandPlaybackData;
extern const Util::FastString<36> szSkaterRightHandPlaybackData;
extern const Util::FastString<36> szSkaterFacePlaybackData;
extern const Util::FastString<36> szSkaterFullPlaybackData;
extern const Util::FastString<36> szSkaterACS;
extern const Util::FastString<36> szSkaterLeftHandACS;
extern const Util::FastString<36> szSkaterRightHandACS;
extern const Util::FastString<36> szSkaterFaceACS;

} // namespace Names
} // namespace Skater
} // namespace Sk8

#endif // ANIM_SKATERNAMES_H
