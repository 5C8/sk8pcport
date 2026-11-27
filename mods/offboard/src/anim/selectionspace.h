// anim/selectionspace.h - sk83's SelectionSpace anim tree node (database item type 11), ported onto Skate 1's
// Anim::AnimTree::Animation (12 virtuals). Hand-written port of the decomp
//   skate3-offboard-decomp src/packages/skate/gameplay/andale/dev/include/common/andale/treenodes/selectionspace.h
//   skate3-offboard-decomp src/packages/skate/gameplay/andale/dev/source/treenodes/selectionspace.cpp
// (sk83 vtable 0x823E0938, size 0xB0; docs/lane_e2.md 2 and 4.2).
//
// The first SetAttributes with a non-empty attribute set picks the ONE entry nearest to the attribute values
// (GetDistance), builds that child's tree in the node's own pool and plays it alone from then on.
//
// Port differences (each also commented at its place):
//  - Children are resolved through the DataBase that built the node (lane E2 4.2 "DataBase route":
//    mDataBase->GetAnimTree(pool, name, constructionMap)) instead of sk83's SettableAtts::mAnimInstance ->
//    Animatable::GetAnimTree (Skate 1's SettableAtts has no owner pointer). Equivalent for the shipped data: lane F
//    checked SkaterOffBoardDB is self-contained and no name collides with animationDB.
//  - Children are kept as entry indexes, not DataHeader pointers: Skate 1's DataBase::mAnimations is private (no friend
//    line on DataBase) and sk83 only ever compares the child header's name, which IS the entry's name.
//  - Skate 1 has no GetWeight / GetChildWeights / Reset / Trim / ResetPerFrameData / GetName / IsTrimmed slots: dropped.
//    DebugDump (Skate 1 only) forwards to the child as SwitchNode::DebugDump does.
//  - The transition machinery (mNext, mNextAnim, kIsTransitioning, mTransitionTime/Length) is dead code in sk83
//    (lane E2 2.4: nothing ever sets bit 31); only the live branch is ported, the flag bits are kept.
//  - mAttributeValues are zeroed in the constructor (lane E2 4.2 recommended deviation; sk83 leaves pool memory,
//    0xBAADF00D after a pool Clear = -0.00132, or a stale value).
//  - Every forward is NULL-checked (sk83 dereferences a NULL child before the first SetAttributes, lane E2 2.4).
#pragma once

#include "anim/animtree/animation.h"
#include "anim/shared/animformats.h"
#include "scaffold/core/memory/poolstack.h"
#include "scaffold/util/FastString.h"
#include "xcore/containers/xfixed_map.h"

namespace Anim { class DataBase; }

namespace Mods {
namespace OffBoard {

/// Skate 1's construction attribute map (Animatable::mConstructionMap), as DataBase::GetAnimTree takes it.
typedef xcore::xfixed_map<Util::FastString<30>, Util::FastString<30>, 2, 0, 6, 0, eastl::less<Util::FastString<30> > >
    ConstructionMap;
typedef PoolStack< ::Anim::AnimTree::Animation> AnimTreePool;

/// One dimension of a selection space (data, 0x28 bytes, every field 32-bit).
struct SelectionSpaceDimension
{
    Util::FastString<30> mAttributeName;   // +0x00 the settable attribute that gives the value
    unsigned int mPadding;                 // +0x14 always 0 in the shipped data
    int mWrapMode;                         // +0x18 0 linear, 1 cyclic forward, 2 cyclic shortest
    float mWeight;                         // +0x1C
    float mMin;                            // +0x20
    float mMax;                            // +0x24 range used to normalise when > 2^-16
};

/// One selectable child (data; mSize bytes: 0x20 + 4 * dimensions in the shipped data).
struct SelectionSpaceEntry
{
    unsigned int mSize;                    // +0x00 entry stride (the code uses the FIRST entry's)
    Util::FastString<36> mName;            // +0x04 child item name (same database)
    unsigned int mCoordinatesOffset;       // +0x1C from the entry: float[dimensions]

    const float *GetCoordinates() const
    {
        return reinterpret_cast<const float *>(reinterpret_cast<const unsigned char *>(this) + mCoordinatesOffset);
    }
};

/// The item data (at DataHeaderSt::GetData()).
struct SelectionSpaceData
{
    unsigned int mNbDimensions;            // +0x00
    unsigned int mDimensionsOffset;        // +0x04 from the data (0x10 in the shipped data)
    unsigned int mNbEntries;               // +0x08
    unsigned int mEntriesOffset;           // +0x0C from the data

    const SelectionSpaceDimension *GetDimensions() const
    {
        return reinterpret_cast<const SelectionSpaceDimension *>(reinterpret_cast<const unsigned char *>(this) +
                                                                 mDimensionsOffset);
    }
    const SelectionSpaceEntry *GetEntries() const
    {
        return reinterpret_cast<const SelectionSpaceEntry *>(reinterpret_cast<const unsigned char *>(this) +
                                                             mEntriesOffset);
    }
    /// entry i: GetEntries() + i * GetEntries()->mSize (stride of entry 0, as the binary does)
    const SelectionSpaceEntry *GetEntry(unsigned int i) const
    {
        const SelectionSpaceEntry *entries = GetEntries();
        return reinterpret_cast<const SelectionSpaceEntry *>(reinterpret_cast<const unsigned char *>(entries) +
                                                             entries->mSize * i);
    }
};

static_assert(sizeof(Util::FastString<30>) == 0x14, "FastString<30> is 20 bytes in the data");
static_assert(sizeof(Util::FastString<36>) == 0x18, "FastString<36> is 24 bytes in the data");
static_assert(sizeof(SelectionSpaceDimension) == 0x28, "SelectionSpaceDimension layout");
static_assert(sizeof(SelectionSpaceData) == 0x10, "SelectionSpaceData layout");

class SelectionSpace : public ::Anim::AnimTree::Animation
{
public:
    enum
    {
        kMaxDimensions = 10,                // sk83 mAttributeValues[10] (+0x6C..+0x93)
        kNone = -1,                         // mSelected / mSelectedIndex: none (sk83 end() / -1)

        kIsTransitioning = 0x80000000u,     // bit 31 (Skate 2 SelectorNode mIsTransitioning); never set in sk83
        kAlwaysReselect = 0x40000000u,      // bit 30: reselect on every SetAttributes; never set in sk83 (name inferred)
        kHasSelected = 0x20000000u          // bit 29: a child has been selected (= !kAlwaysReselect after a selection)
    };

    /// Inline in sk83 PoolStack<Animation,16>::Push<SelectionSpace> 0x82FF5FF8.
    SelectionSpace();
    /// sk83 0x82FF3CB0 (scalar deleting dtor; frees a heap-grown child vector, which the port does not have).
    virtual ~SelectionSpace();

    /// The HT_SELECTIONSPACE case of sk83 DataBase::GetAnimTree 0x82FFC950 (0x82FFCEC4..0x82FFCF58), H04.
    static SelectionSpace *Build(const ::Anim::DataBase &db, AnimTreePool &pool, const ::Anim::DataHeaderSt *header,
                                 const ConstructionMap *constructionMap);

    /// sk83 0x82FFAF50 (name inferred). Port: the child is an entry index (see the file comment).
    void AddChild(int entryIndex);
    /// sk83 0x82FEA188: weighted squared distance of an entry's coordinates to mAttributeValues. (name inferred)
    float GetDistance(const float *coordinates) const;

    // ---- Skate 1's Animation interface (sk83 slot in brackets) ----
    virtual void AddTime(float dt, ::Anim::AnimTree::AnimProperty *animProp);                          // [2]  0x82FEE5D8
    virtual void Eval(const ::Anim::AnimTree::tAnimationEvalParams &params, bool doEval);              // [3]  0x82FF7410
    virtual void EvalBlendPose(::Anim::AnimTree::BlendPoseBuffer &buffer);                             // [4]  0x82FF3A20
    virtual float GetLength() const;                                                                   // [5]  0x82FF3B60
    virtual float GetTime() const;                                                                     // [6]  0x82FF3C08
    virtual void SetTime(float time);                                                                  // [7]  0x82FF3A88
    virtual void SetSpeed(float speed);                                                                // [8]  0x82FF3B20
    virtual void GetAttributes(::Anim::AnimTree::Attributes &attributes, unsigned char flags) const;   // [14] 0x82FEA3A8
    virtual bool GetAttribute(const Util::FastString<30> &name, ::Anim::AnimTree::Attribute &attribute,
                              unsigned char flags = 15) const;                                         // [15] 0x82FEE730
    virtual bool SetAttributes(const ::Anim::AnimTree::SettableAtts &atts);                            // [16] 0x82FF9180
    virtual void DebugDump(int indentLevel, ::Anim::cAnimDebugDumper &dumper) const;                   // Skate 1 only

    const ::Anim::DataHeaderSt *GetHeader() const { return mHeader; }
    ::Anim::AnimTree::Animation *GetCurrentAnim() const { return mCurrentAnim; }
    int GetSelectedIndex() const { return mSelectedIndex; }

private:
    const ::Anim::DataHeaderSt *mHeader;         // sk83 +0x0C
    const SelectionSpaceData *mData;             // sk83 +0x10
    const SelectionSpaceEntry *mEntries;         // sk83 +0x14 set by GetAnimTree, never read
    const ::Anim::DataBase *mDataBase;           // port: the database the node was built from (DataBase route)
    int mNbChildren;                             // sk83 mChildren (fixed_vector<const DataHeader *, 10>) size
    int mSelected;                               // sk83 +0x54 iterator into mChildren; kNone = end()
    ::Anim::AnimTree::Animation *mCurrentAnim;   // sk83 +0x5C the selected child's tree
    AnimTreePool *mTreePool;                     // sk83 +0x64 the pool the node was built in
    const ConstructionMap *mConstructionMap;     // sk83 +0x68 stored, never read; the port passes it to GetAnimTree
    float mAttributeValues[kMaxDimensions];      // sk83 +0x6C one per dimension
    float mSpeed;                                // sk83 +0x9C
    float mTime;                                 // sk83 +0xA0 written by SetTime, never read
    int mSelectedIndex;                          // sk83 +0xA4 entry index, kNone = none
    unsigned int mFlags;                         // sk83 +0xA8 k* bits above
    unsigned int mPad[3];                        // keeps sizeof a multiple of 16 (sk83 asserts 16-aligned pool nodes)
};

} // namespace OffBoard
} // namespace Mods
