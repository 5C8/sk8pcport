// anim/selectionspace.cpp - sk83 SelectionSpace on Skate 1's Anim::AnimTree::Animation (see selectionspace.h).
//
// Hand-written port of skate3-offboard-decomp andale/dev/source/treenodes/selectionspace.cpp. The sk83 address and the
// decomp's STATUS (docs/STATUS.md / the decomp file, 2026-11-22) are given per function. #line values of the sk83
// asserts are not reproduced (the asserts report this file's lines).

#include "anim/selectionspace.h"
#include "anim/anim_internal.h"

#include "support/sk3_fpu.h"
#include "support/sk3_cvar.h"

#include "anim/database.h"
#include "anim/animdebugdumper.h"
#include "anim/animtree/animproperty.h"
#include "anim/animtree/attribute.h"
#include "anim/animtree/settableatt.h"
#include "anim/animtree/animationevalparams.h"
#include "xcore/impl/assert.h"

#include <float.h>
#include <math.h>

namespace Mods {
namespace OffBoard {

static_assert(sizeof(SelectionSpace) % 16 == 0, "pool nodes after a SelectionSpace stay 16-aligned");

/// "Show Selection Space" (Animation_SelectionSpace, sk83 0x833C9448). sk83's overlay (DebugDisplay 0x82FF56D0) prints
/// only through the empty stub 0x831F4B98, so it shows nothing; the port logs the selection instead.
SK3_CVAR_BOOL(kShowSelectionSpace, 0x833C9448, "Animation_SelectionSpace", "kShowSelectionSpace",
              "Show Selection Space", false);
/// "Override Selection Index" (Animation_SelectionSpace, sk83 0x833C9328): default -1 (off), range -1..255.
SK3_CVAR_INT(kOverrideSelectionIX, 0x833C9328, "Animation_SelectionSpace", "kOverrideSelectionIX",
             "Override Selection Index", -1, -1, 255);

// ---------------------------------------------------------------------------------------------------------------------
// construction
// ---------------------------------------------------------------------------------------------------------------------

// inline in sk83 0x82FF5FF8 (PoolStack<Animation,16>::Push<SelectionSpace>)
// decomp STATUS: draft (Push verified 2 calls)
SelectionSpace::SelectionSpace()
: mHeader(NULL),
  mData(NULL),
  mEntries(NULL),
  mDataBase(NULL),
  mNbChildren(0),
  mSelected(kNone),          // sk83: mSelected = mNext = end()
  mCurrentAnim(NULL),        // sk83: mCurrentAnim = mNextAnim = NULL
  mTreePool(NULL),
  mConstructionMap(NULL),
  mSpeed(1.0f),
  mTime(0.0f),
  mSelectedIndex(kNone),
  mFlags(0)                  // sk83 clears the three bitfields (clrlwi 3); the rest of the word is unused
{
    // Port deviation (lane E2 4.2): sk83 leaves +0x6C..+0x93 as the pool memory left them.
    for (int i = 0; i < kMaxDimensions; ++i)
        mAttributeValues[i] = 0.0f;
    mPad[0] = mPad[1] = mPad[2] = 0;
    // sk83 also zeroes mTransitionTime / mTransitionLength (dead transition fields, not ported).
}

// sk83 0x82FF3CB0 (scalar deleting dtor). The port's children live in the pool and are destroyed by it.
// decomp STATUS: draft
SelectionSpace::~SelectionSpace()
{
}

// The HT_SELECTIONSPACE case of sk83 DataBase::GetAnimTree 0x82FFC950 (0x82FFCEC4..0x82FFCF58)
// decomp STATUS: draft (not hookable: a case of a larger function)
SelectionSpace *SelectionSpace::Build(const ::Anim::DataBase &db, AnimTreePool &pool, const ::Anim::DataHeaderSt *header,
                                      const ConstructionMap *constructionMap)
{
    const SelectionSpaceData *data = static_cast<const SelectionSpaceData *>(header->GetData());
    const unsigned int nbEntries = data->mNbEntries;
    SelectionSpace *node = pool.Push<SelectionSpace>();   // Skate 1's PoolStack::Push asserts nb < max - 1
    node->mHeader = header;
    node->mData = data;
    node->mSelectedIndex = kNone;
    node->mTreePool = &pool;
    node->mEntries = data->GetEntries();
    node->mFlags = node->mFlags & ~(kAlwaysReselect | kHasSelected);
    node->mConstructionMap = constructionMap;
    node->mDataBase = &db;   // port: the DataBase route (lane E2 4.2)

    XCORE_ASSERT_MSG(data->mNbDimensions <= (unsigned int)kMaxDimensions, "SelectionSpace: too many dimensions");

    // sk83: AddChild(mAnimations.find(entry.mName)->second) for every entry (no end() check). The port keeps the entry
    // index; the name is resolved when the child is built (SetAttributes), where a missing one leaves no child.
    for (unsigned int entryIdx = 0; entryIdx < nbEntries; ++entryIdx)
        node->AddChild((int)entryIdx);
    return node;
}

// sk83 0x82FFAF50
// decomp STATUS: verified 5 calls
void SelectionSpace::AddChild(int entryIndex)
{
    (void)entryIndex;   // children are entries 0..mNbChildren-1, in order
    ++mNbChildren;
    // The first child is the selected one until SetAttributes chooses; mNext stays end().
    if (mNbChildren == 1)
        mSelected = 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// selection
// ---------------------------------------------------------------------------------------------------------------------

/// The per-dimension delta of GetDistance (inlined twice in the binary's 2x unrolled loop and once in its tail).
static inline float SelectionDelta(const SelectionSpaceDimension &dim, float coordinate, float value)
{
    const float kRangeEpsilon = 1.52587890625e-05f;     // sk83 0x823DD30C (2^-16)
    float c = coordinate;
    float v = value;
    if (dim.mMax - dim.mMin > kRangeEpsilon)
    {
        const float range = dim.mMax - dim.mMin;
        c = c / range;
        v = v / range;
    }
    const int wrapMode = dim.mWrapMode;
    if (wrapMode == 1)
    {
        // cyclic, forward only: from the value up to the coordinate
        if (v > c)
            return (1.0f - v) + c;
        return c - v;
    }
    if (wrapMode == 2)
    {
        // cyclic, the shorter way round (fsel: a - (1 - a) >= 0 ? 1 - a : a)
        const float a = fabsf(v - c);
        const float b = 1.0f - a;
        return (float)SK3_FSEL(a - b, b, a);
    }
    return c - v;   // linear (signed; squared below)
}

// sk83 0x82FEA188
// decomp STATUS: verified 17 calls. The binary's 2x unroll (two fmadds accumulators + an fmuls tail) is kept, so ties
// resolve exactly as in sk83.
float SelectionSpace::GetDistance(const float *coordinates) const
{
    const SelectionSpaceData *data = mData;
    int nbDimensions = (int)data->mNbDimensions;
    if (nbDimensions > kMaxDimensions)   // port guard (asserted in Build); the shipped data has at most 5
        nbDimensions = kMaxDimensions;
    const SelectionSpaceDimension *dims = data->GetDimensions();
    float even = 0.0f;
    float odd = 0.0f;
    float tail = 0.0f;
    unsigned int i = 0;
    if (nbDimensions >= 2)
    {
        const unsigned int pairs = ((unsigned int)(nbDimensions - 2) >> 1) + 1;
        for (unsigned int p = 0; p < pairs; ++p, i += 2)
        {
            const float d0 = SelectionDelta(dims[i], coordinates[i], mAttributeValues[i]);
            even = SK3_FMADDS(dims[i].mWeight * d0, d0, even);
            const float d1 = SelectionDelta(dims[i + 1], coordinates[i + 1], mAttributeValues[i + 1]);
            odd = SK3_FMADDS(dims[i + 1].mWeight * d1, d1, odd);
        }
    }
    if (i < (unsigned int)nbDimensions)
    {
        const float d = SelectionDelta(dims[i], coordinates[i], mAttributeValues[i]);
        tail = (dims[i].mWeight * d) * d;
    }
    return (odd + even) + tail;
}

// sk83 0x82FF9180
// decomp STATUS: verified 8 calls
bool SelectionSpace::SetAttributes(const ::Anim::AnimTree::SettableAtts &atts)
{
    // 1. take the values of the attributes this space has a dimension for
    const SelectionSpaceData *data = mData;
    unsigned int nbDimensions = data->mNbDimensions;
    if (nbDimensions > (unsigned int)kMaxDimensions)   // port guard
        nbDimensions = kMaxDimensions;
    const SelectionSpaceDimension *dims = data->GetDimensions();
    for (::Anim::AnimTree::SettableAtts::const_iterator att = atts.begin(), attEnd = atts.end(); att != attEnd; ++att)
    {
        for (unsigned int dimIdx = 0; dimIdx < nbDimensions; ++dimIdx)
        {
            const Util::FastString<30> dimName = dims[dimIdx].mAttributeName;
            if (att->mAttr.GetName() == dimName)
            {
                const float value = att->mAttr.AsReal();
                XCORE_ASSERT(value < 1000.0f && value > -1000.0f);   // sk83 line 80
                mAttributeValues[dimIdx] = value;
            }
        }
    }

    if (mFlags & kHasSelected)
        return true;

    // 2. choose the nearest entry (strict <: the first entry wins ties)
    float bestDistance = FLT_MAX;                       // sk83 0x823DD308
    Util::FastString<36> bestName("");
    const SelectionSpaceData *selData = mData;
    for (unsigned int entryIdx = 0; entryIdx < mData->mNbEntries; ++entryIdx)
    {
        const SelectionSpaceEntry *entry = selData->GetEntry(entryIdx);
        const float distance = GetDistance(entry->GetCoordinates());
        if (distance < bestDistance)
        {
            bestName = entry->mName;
            bestDistance = distance;
            mSelectedIndex = (int)entryIdx;
        }
    }

    const int overrideIndex = kOverrideSelectionIX;
    if (overrideIndex >= 0 && selData->mNbEntries != 0)
    {
        unsigned int index = (unsigned int)overrideIndex;
        if (!(index < selData->mNbEntries))
            index = selData->mNbEntries - 1;
        bestName = selData->GetEntry(index)->mName;
        mSelectedIndex = (int)index;
    }

    // kHasSelected = !kAlwaysReselect (rlwimi of ~flags)
    const unsigned int flags = mFlags;
    mFlags = (flags & ~kHasSelected) | ((~flags >> 1) & kHasSelected);

    // 3. build the chosen child's tree in this node's pool (after the node: the pool needs room for both)
    mSelected = kNone;
    for (int child = 0; child < mNbChildren; ++child)
    {
        const SelectionSpaceEntry *entry = selData->GetEntry((unsigned int)child);
        if (entry->mName == bestName)
        {
            mSelected = child;
            // sk83: atts.mAnimInstance->GetAnimTree(mTreePool, name) (Animatable slot 19 -> PlaybackData::GetAnimTree with
            // the animatable's construction map). Port: the DataBase route with the map stored at build time (the same
            // Animatable::mConstructionMap when the node was built through Animatable::GetAnimTree).
            ::Anim::AnimTree::Animation *childAnim = NULL;
            if (mDataBase != NULL && mTreePool != NULL)
                childAnim = mDataBase->GetAnimTree(*mTreePool, entry->mName, mConstructionMap);
            mCurrentAnim = childAnim;
            if (childAnim == NULL)
            {
                // sk83 would crash here (no NULL check); the port plays nothing (Eval forwards nothing).
                char name[37];
                entry->mName.ToUpperString(name);
                AnimLog("SelectionSpace: child '%s' could not be built (missing from the database?)", name);
                break;
            }
            childAnim->SetAttributes(atts);
            mCurrentAnim->SetSpeed(mSpeed);
            break;
        }
    }

    if (kShowSelectionSpace)
    {
        char spaceName[37];
        char childName[37];
        mHeader->mName.ToUpperString(spaceName);
        bestName.ToUpperString(childName);
        AnimLog("SelectionSpace %s -> [%d] %s", spaceName, mSelectedIndex, childName);
    }
    return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Animation interface: forwarded to the selected child
// ---------------------------------------------------------------------------------------------------------------------

// sk83 0x82FEE5D8 (sk83 AddTime(dt, phase, prop): the port's phase travels through H06's PhaseScope instead)
// decomp STATUS: verified 9 calls. The transition branch is dead in sk83 (kIsTransitioning is never set): not ported.
void SelectionSpace::AddTime(float dt, ::Anim::AnimTree::AnimProperty *animProp)
{
    ::Anim::AnimTree::Animation *current = mCurrentAnim;
    if (current != NULL)   // port: NULL check (lane E2 4.2)
        current->AddTime(dt, animProp);
}

// sk83 0x82FF7410 (sk83 returns bool; Skate 1's Eval is void)
// decomp STATUS: verified 8 calls
void SelectionSpace::Eval(const ::Anim::AnimTree::tAnimationEvalParams &params, bool doEval)
{
    if (!doEval)
        return;
    // sk83: if (kShowSelectionSpace) DebugDisplay(mSelectedIndex) -- prints nothing in sk83_na_m (empty stub).
    XCORE_ASSERT(mSelected != kNone);   // sk83 line 244
    ::Anim::AnimTree::Animation *current = mCurrentAnim;
    if (current != NULL)   // port: NULL check (lane E2 4.2)
        current->Eval(params, doEval);
}

// sk83 0x82FF3A20
// decomp STATUS: verified 8 calls
void SelectionSpace::EvalBlendPose(::Anim::AnimTree::BlendPoseBuffer &buffer)
{
    ::Anim::AnimTree::Animation *current = mCurrentAnim;
    if (current != NULL)
    {
        current->EvalBlendPose(buffer);
        return;
    }
    XCORE_ASSERT(false);   // sk83 line 126
}

// sk83 0x82FF3B60
// decomp STATUS: verified 9 calls. Without a child the binary asserts and returns whatever f1 held; 0 here.
float SelectionSpace::GetLength() const
{
    const ::Anim::AnimTree::Animation *current = mCurrentAnim;
    if (current != NULL)
    {
        XCORE_ASSERT(mSelected != kNone);   // sk83 line 140
        return current->GetLength();
    }
    XCORE_ASSERT(false);   // sk83 line 137
    return 0.0f;
}

// sk83 0x82FF3C08
// decomp STATUS: draft (same note as GetLength)
float SelectionSpace::GetTime() const
{
    const ::Anim::AnimTree::Animation *current = mCurrentAnim;
    if (current != NULL)
    {
        XCORE_ASSERT(mSelected != kNone);   // sk83 line 152
        return current->GetTime();
    }
    XCORE_ASSERT(false);   // sk83 line 149
    return 0.0f;
}

// sk83 0x82FF3A88
// decomp STATUS: verified 6 calls. mTime is stored but never used again (a child built later does not get it).
void SelectionSpace::SetTime(float time)
{
    mTime = time;
    if (mCurrentAnim != NULL)
    {
        const float length = GetLength();   // virtual in the binary
        (void)length;
        XCORE_ASSERT_MSG(length != 0.0f, "SelectionSpace::SetTime - Division by 0");   // sk83 line 163
        mCurrentAnim->SetTime(time);
    }
}

// sk83 0x82FF3B20
// decomp STATUS: verified 2 calls
void SelectionSpace::SetSpeed(float speed)
{
    ::Anim::AnimTree::Animation *current = mCurrentAnim;
    mSpeed = speed;
    if (current != NULL)
        current->SetSpeed(speed);
}

// sk83 0x82FEA3A8 (sk83 also passes the pool; Skate 1's GetAttributes has no pool argument)
// decomp STATUS: verified 8 calls
void SelectionSpace::GetAttributes(::Anim::AnimTree::Attributes &attributes, unsigned char flags) const
{
    const ::Anim::AnimTree::Animation *current = mCurrentAnim;
    if (current != NULL)   // port: NULL check
        current->GetAttributes(attributes, flags);
}

// sk83 0x82FEE730
// decomp STATUS: draft
bool SelectionSpace::GetAttribute(const Util::FastString<30> &name, ::Anim::AnimTree::Attribute &attribute,
                                  unsigned char flags) const
{
    XCORE_ASSERT(mSelected != kNone);   // sk83 line 218
    const ::Anim::AnimTree::Animation *current = mCurrentAnim;
    if (current == NULL)   // port: NULL check
        return false;
    return current->GetAttribute(name, attribute, flags);
}

// Skate 1 only (no sk83 slot): forwards to the child, as Skate 1's SwitchNode::DebugDump does.
void SelectionSpace::DebugDump(int indentLevel, ::Anim::cAnimDebugDumper &dumper) const
{
    if (mCurrentAnim != NULL)
        mCurrentAnim->DebugDump(indentLevel, dumper);
}

} // namespace OffBoard
} // namespace Mods
