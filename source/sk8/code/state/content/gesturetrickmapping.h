// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Skater::GestureTrickMapping: the move-graph trick intents of each flick gesture, per gesture group.

#ifndef STATE_CONTENT_GESTURETRICKMAPPING_H
#define STATE_CONTENT_GESTURETRICKMAPPING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "scaffold/util/FastString.h"

namespace Sk8 {

class Intents;

namespace Skater {

/// Maps the trick gesture an action graph recognised (an intent such as "Ollie", "VarialKickflip") to the
/// move-graph intents of that trick, with one map per gesture group (kSquareGestureMap, ...), and tricks to
/// their held versions (kHeldGestureMap). Init fills the maps from the gesture and trick tables.
class GestureTrickMapping
{
public:
    /// The gesture groups, one trick map each: square, nose and tail, and nose and tail at 90 and -90 degrees.
    enum eGestureGroup
    {
        eGestureGroup_Square = 0,
        eGestureGroup_Nose = 1,
        eGestureGroup_Tail = 2,
        eGestureGroup_90Nose = 3,
        eGestureGroup_90Tail = 4,
        eGestureGroup_N90Nose = 5,
        eGestureGroup_N90Tail = 6,
    };

    /// The move-graph intent a gesture starts and the intent used instead in the mirrored stance.
    struct tTrickIntents
    {
        Util::FastString<36> mMGIntent;
        Util::FastString<36> mMirroredMGIntent;

        /**
          \brief A mapping with empty intents.
        */
        // 0x82FFCB80
        tTrickIntents()
        {
        }

        /**
          \brief A mapping to a move-graph intent and its mirrored counterpart.
          \param MGIntent          Name of the move-graph intent.
          \param MirroredMGIntent  Name of the intent for the mirrored stance.
        */
        // 0x82FD8FE8
        tTrickIntents(const char *MGIntent, const char *MirroredMGIntent)
        {
            // Both names are cleared (default-constructed) before either is assigned, as in the binary.
            mMGIntent = MGIntent;
            mMirroredMGIntent = MirroredMGIntent;
        }
    };

    typedef eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> GestureMappingGroup;
    typedef eastl::fixed_hash_map<Util::FastString<36> const ,Util::FastString<36> const ,4,5,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> HeldMappingGroup;
private:
    static const int kNumGesturesPerGroup = 15;
    static const int kNumHeldTricks = 4;
    eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> kNoseGestureMap;
    eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> kTailGestureMap;
    eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> k90NoseGestureMap;
    eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> k90TailGestureMap;
    eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> kN90NoseGestureMap;
    eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> kN90TailGestureMap;
    eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> kSquareGestureMap;
    eastl::fixed_hash_map<Util::FastString<36> const ,Util::FastString<36> const ,4,5,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> kHeldGestureMap;

public:
    GestureTrickMapping();

    ~GestureTrickMapping();

    void Init();

    void DeInit();

    bool GetGestureIntents(const Sk8::Intents &actionGraphIntents, GestureTrickMapping::eGestureGroup group, GestureTrickMapping::tTrickIntents *mgIntents) const;

    bool HasTrickGesture(const Sk8::Intents &actionGraphIntents, GestureTrickMapping::eGestureGroup group) const;

    bool GetHeldTrickIntent(const Util::FastString<36> &trickIntent, Util::FastString<36> *heldIntent) const;

private:
    void _InsertTo_Gesture(eastl::fixed_hash_map<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const,45,46,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> &, eastl::pair<Util::FastString<36> const ,GestureTrickMapping::tTrickIntents const * const> &);

    void _InsertTo_Held(eastl::fixed_hash_map<Util::FastString<36> const ,Util::FastString<36> const ,4,5,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> const >,0,eastl::allocator> &, eastl::pair<Util::FastString<36> const ,Util::FastString<36> const > &);
};

extern const char *kSquareGestureTable[30];
extern const char *kTailGestureTable[30];
extern const char *kNoseGestureTable[30];
extern const char *kTail90GestureTable[45];
extern const char *kTailN90GestureTable[45];
extern const char *kNose90GestureTable[45];
extern const char *kNoseN90GestureTable[45];

} // namespace Skater
} // namespace Sk8

#endif // STATE_CONTENT_GESTURETRICKMAPPING_H
