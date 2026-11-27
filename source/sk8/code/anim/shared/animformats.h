// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation database formats: the data headers and the in-memory layouts of the animation,
/// pose, hierarchy, physics parameter, blend space, phase blend and switch node data they precede.

#ifndef ANIM_SHARED_ANIMFORMATS_H
#define ANIM_SHARED_ANIMFORMATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ls.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/util/FastString.h"
#include "xcore/impl/assert.h"
#include "anim/shared/animationpart.h"
// The types below are laid out in the order of the original header (the PDB line numbers of their
// inline members); the asserting members sit on the lines the binary reports (#line).

namespace Anim {

struct AnimationPart;

/// The kind of data a DataHeaderSt precedes.
enum HeaderTypes
{
    HT_RESERVED = 0,
    HT_DBINFO = 1,
    HT_ANIMATION = 2,
    HT_POSE = 3,
    HT_HIERARCHY = 4,
    HT_PHYSICSPARAMS = 5,
    HT_BLENDSPACE = 6,
    HT_PHASEBLEND = 7,
    HT_SWITCHNODE = 8,
    HT_MAXVALUE = -1,
};

/// How the data a DataHeaderSt precedes is stored.
enum HeaderFormats
{
    HF_RAW = 0,
    HF_PACKED = 1,
    HF_MAXVALUE = -1,
};

enum
{
    /// Alignment of the data behind a DataHeaderSt or an AttributeHeader_.
    kDataAlignment = 16,
    /// Distance from a DataHeaderSt to its data: the 40-byte header padded to kDataAlignment.
    kAlignedDataHeaderSize = 48
};

/// The header in front of every item of an animation database: total size, type, format and name;
/// the item's data follows at the next 16-byte boundary.
struct DataHeaderSt
{
    unsigned int mSize;
    unsigned int mType;
    unsigned int mFormat;
    unsigned int mPadding;
    Util::FastString<36> mName;

    // 0x8283BB40
    void *GetData() { return (void *)(((uintptr_t)(this + 1) + (kDataAlignment - 1)) & ~(uintptr_t)(kDataAlignment - 1)); }
    // 0x8283BB50
    const void *GetData() const { return (const void *)(((uintptr_t)(this + 1) + (kDataAlignment - 1)) & ~(uintptr_t)(kDataAlignment - 1)); }

    HeaderFormats GetFormat() const;

    // 0x8283BB60
    HeaderTypes GetType() const { return (HeaderTypes)mType; }
    // 0x8283BB70
    const Util::FastString<36> &GetName() const { return mName; }
};

/// One part (bone group) of a hierarchy: its name, bone count and first bone.
struct HierarchyPart
{
    Util::FastString<36> mPartName;
    unsigned int mNbBones;
    unsigned int mPartOffset;
    unsigned short mIsAnimated;
    unsigned short mPartNameIndex;
};

/// A skeleton hierarchy (HT_HIERARCHY data): mNbBones parents, then mNbBones mirror bones, then
/// mNbParts HierarchyParts, then (4-byte aligned) mNbBones bone names.
struct HierarchyData
{
    unsigned short mNbBones;
    unsigned short mHasTrajectory;
    unsigned int mNbParts;
    int mParents[1];

    // 0x8283BB80
    unsigned int GetNbBones() const { return mNbBones; }

    bool HasTrajectoryBone() const;

    // 0x8283BB90
    const int *GetParents() const { return mParents; }
    // 0x82845F30
    const int *GetMirrors() const { return &mParents[mNbBones]; }
    // 0x8283BBA0
    int GetParent(int bone) const { return mParents[bone]; }
    // 0x82845F50
    int GetMirror(int bone) const { return GetMirrors()[bone]; }
    // 0x8283BBB8
    const HierarchyPart *GetParts() const { return (const HierarchyPart *)&mParents[2 * mNbBones]; }
    // 0x8283BBD8
    HierarchyPart *GetParts() { return (HierarchyPart *)&mParents[2 * mNbBones]; }
    // 0x8283BBF8
    unsigned int GetNbParts() const { return mNbParts; }
    // 0x8283BC08
    unsigned int GetPartOffset(unsigned int index) const { return GetParts()[index].mPartOffset; }
    // 0x8283BC38
    unsigned int GetNbPartBones(unsigned int index) const { return GetParts()[index].mNbBones; }

    // 0x82845F70
    const Util::FastString<30> *GetNames() const
    {
        // The bone names follow the parts, 4-byte aligned.
        return (const Util::FastString<30> *)(((uintptr_t)(GetParts() + mNbParts) + 3) & ~(uintptr_t)3);
    }

    // 0x82845FA8
    const Util::FastString<30> &GetName(int bone) const { return GetNames()[bone]; }
    // 0x8283BC68
    const Util::FastString<36> &GetPartName(unsigned int index) const { return GetParts()[index].mPartName; }

    /**
      \brief Finds a bone by name.
      \param name  The bone name.
      \return      The bone index, or -1 when the hierarchy has no bone of that name.
    */
    // 0x82850AA8
    int GetBone(const Util::FastString<30> &name) const
    {
        const Util::FastString<30> *names = GetNames();

        for (unsigned int bone = 0; bone < GetNbBones(); ++bone)
        {
            if (name == names[bone])
                return bone;
        }

        return -1;
    }

    void GetBone(int, int &, int &) const;

    /**
      \brief Finds a part by name.
      \param partName   The part name.
      \param partIndex  Receives the part index (mNbParts when there is none of that name).
      \return           Whether the hierarchy has a part of that name.
    */
    // 0x82E123F0
    bool GetPartIndex(const Util::FastString<36> &partName, unsigned int &partIndex) const
    {
        const unsigned int nbParts = GetNbParts();
        const HierarchyPart *parts = GetParts();

        for (partIndex = 0; partIndex < nbParts; ++partIndex)
        {
            if (parts[partIndex].mPartName == partName)
                return true;
        }

        return false;
    }

    /// The name of the hierarchy, from the DataHeaderSt in front of it.
    // 0x82AC65A0
    const Util::FastString<36> &GetName() const { return ((const DataHeaderSt *)((const char *)this - kAlignedDataHeaderSize))->mName; }
};

/// One key of a blend pose: a time in the current animation (normalized, quantized to +-8191) and
/// a frame of the reference animation.
struct PoseKey
{
    typedef PoseKey InParam;
    typedef PoseKey &OutParam;
    typedef PoseKey &InOutParam;
private:
    short mTimeInCurrentAnimation;
    unsigned short mFrameInReferenceAnimation;

    enum
    {
        /// mTimeInCurrentAnimation of a time of 1.
        kTimeScale = 8191
    };

public:
    /**
      \brief Sets the key.
      \param time    The time in the current animation, in [-1, 1] (clamped).
      \param poseId  The frame in the reference animation.
    */
    // 0x8284ACF0
    void Set(float time, int poseId)
    {
        SetTimeInCurrentAnimation(time);
        mFrameInReferenceAnimation = (unsigned short)poseId;
    }

    // 0x8283BC98
    float GetTimeInCurrentAnimation() const { return (float)mTimeInCurrentAnimation * (1.0f / kTimeScale); }

    // 0x82842AB8 (rounded, clamped to [-kTimeScale, kTimeScale])
    void SetTimeInCurrentAnimation(float time)
    {
        const float scale = (float)kTimeScale;
        mTimeInCurrentAnimation = (short)rw::math::fpu::Clamp(time * scale + 0.5f, -scale, scale);
    }

    // 0x8283BCD0
    unsigned short GetFrameInReferenceAnimation() const { return mFrameInReferenceAnimation; }

    void SetFrameInReferenceAnimation(unsigned short);

    short GetTimeInCurrentAnimationRaw() const;

    void SetRaw(short, unsigned short);
};

/// One part of the blend poses of an animation (no members: a view of the packed data, a part name,
/// a mirror part name, a key count and the PoseKeys).
struct BlendPosePart
{
    // 0x8283BCE0
    const Util::FastString<36> &GetPartName() const { return *(const Util::FastString<36> *)GetPartNamePtr(); }
    // 0x8283BCE8
    const char *GetPartNamePtr() const { return (const char *)this; }
    // 0x8283BCF0
    const Util::FastString<36> &GetMirrorPartName() const { return *(const Util::FastString<36> *)GetMirrorPartNamePtr(); }
    // 0x8283BD00
    const char *GetMirrorPartNamePtr() const { return GetPartNamePtr() + sizeof(Util::FastString<36>); }
    // 0x8283BD10
    const unsigned int GetNbKeys() const { return *(const unsigned int *)GetNbKeysPtr(); }
    // 0x8283BD20
    const char *GetNbKeysPtr() const { return GetMirrorPartNamePtr() + sizeof(Util::FastString<36>); }
    // 0x8283BD30
    const PoseKey *GetKeys() const { return (const PoseKey *)(GetNbKeysPtr() + sizeof(unsigned int)); }

    const char *GetKeysPtr() const;
};

/// The header of one animation attribute (a timed, named value; the AttributeReal/AttributeVec/
/// AttributeContact value follows at the next 16-byte boundary); the attributes of an animation
/// follow each other (mSize bytes each).
struct AttributeHeader_
{
    unsigned int mSize;
    float mBeginTime;
    float mEndTime;
    Util::FastString<30> mName;
    unsigned char mAttributeType;

    unsigned int GetSize() const;

    // 0x8283BD40
    char GetType() const { return mAttributeType; }
    // 0x8283BD50
    float GetBeginTime() const { return mBeginTime; }
    // 0x8283BD60
    float GetEndTime() const { return mEndTime; }
    // 0x8283BD70
    const Util::FastString<30> &GetName() const { return mName; }

    void *GetData();

    // 0x8283BD80
    const void *GetData() const { return (const void *)(((uintptr_t)(this + 1) + (kDataAlignment - 1)) & ~(uintptr_t)(kDataAlignment - 1)); }
    // 0x8283BD90
    const AttributeHeader_ *GetNext() const { return (const AttributeHeader_ *)((const char *)this + mSize); }
};

/// An animation (HT_ANIMATION data): trajectory deltas, timing, and offsets (from the start of the
/// AnimationData) of its attributes, blend pose parts and parts. mBitField packs the attribute,
/// part and blend pose part counts and the looping and channel flags; each mPartsOffsets entry packs
/// a part offset (low 24 bits) and the part's global name index (high 8 bits).
struct AnimationData
{
    rw::math::vpu::Vector3 mTrajTransDelta;
    rw::math::vpu::Quaternion mTrajQuatDelta;
    float mFPS;
    float mNbFrames;
    float mBaseSpeed;
    unsigned int mAttributesOffset;
    unsigned int mBlendPosePartsOffsetsOffset;
    unsigned int mBitField;
    unsigned int mPartsOffsets[1];

    enum
    {
        kNbAttributesMask = 0xFF,
        kNbPartsShift = 8,
        kNbPartsMask = 0x1F,
        kNbBlendPosePartsShift = 13,
        kNbBlendPosePartsMask = 0x1F,
        kIsLoopingFlag = 0x10000000,
        kHasChannelFlag = 0x20000000,
        kPartOffsetMask = 0x00FFFFFF,
        kPartNameIndexShift = 24
    };

    // 0x8283BDA0
    const float GetNbFrames() const { return mNbFrames; }
    // 0x8283BDB0
    const float GetFPS() const { return mFPS; }
    // 0x8283BDC0
    const float GetBaseSpeed() const { return mBaseSpeed; }
    // 0x8283BDD0
    const unsigned int GetNbAttributes() const { return mBitField & kNbAttributesMask; }
    // 0x8283BDE0
    const unsigned int GetNbParts() const { return (mBitField >> kNbPartsShift) & kNbPartsMask; }
    // 0x8283BDF0
    const unsigned int GetNbBlendPoseParts() const { return (mBitField >> kNbBlendPosePartsShift) & kNbBlendPosePartsMask; }

    const unsigned int GetNbBones() const;

    // 0x8283BE00
    const bool HasChannel() const { return (mBitField & kHasChannelFlag) != 0; }
    // 0x8283BE10
    const bool IsLooping() const { return (mBitField & kIsLoopingFlag) != 0; }

    // 0x8283BE20
    unsigned int GetPartNameIndex(int partIdx) const { return mPartsOffsets[partIdx] >> kPartNameIndexShift; }
    // 0x8283BE38
    void SetPartNameIndex(int partIdx, int globalIdx) { mPartsOffsets[partIdx] |= globalIdx << kPartNameIndexShift; }

    // 0x8283BE60
    const AnimationPart *GetPart(int partIdx) const { return (const AnimationPart *)((const char *)this + (mPartsOffsets[partIdx] & kPartOffsetMask)); }
    // 0x8283BE80
    AnimationPart *GetPart(int partIdx) { return (AnimationPart *)((char *)this + (mPartsOffsets[partIdx] & kPartOffsetMask)); }
    // 0x8283BEA0
    const BlendPosePart *GetBlendPosePart(int partIdx) const { return (const BlendPosePart *)((const char *)this + ((const unsigned int *)((const char *)this + mBlendPosePartsOffsetsOffset))[partIdx]); }
    // 0x8283BEC0
    const AttributeHeader_ *GetAttributes() const { return (const AttributeHeader_ *)((const char *)this + mAttributesOffset); }
};

/// A pose (HT_POSE data): its parts, each mPartsOffsets entry packed as in AnimationData.
struct PoseData
{
    unsigned int mNbParts;
    unsigned int mPartsOffsets[1];

    // 0x8283BED0
    const unsigned int GetNbParts() const { return mNbParts; }

    // 0x8283BEE0
    unsigned int GetPartNameIndex(int partIdx) const { return mPartsOffsets[partIdx] >> AnimationData::kPartNameIndexShift; }
    // 0x8283BEF8
    void SetPartNameIndex(int partIdx, int globalIdx) { mPartsOffsets[partIdx] |= globalIdx << AnimationData::kPartNameIndexShift; }

    // 0x8283BF20
    const AnimationPart *GetPart(int partIdx) const { return (const AnimationPart *)((const char *)this + (mPartsOffsets[partIdx] & AnimationData::kPartOffsetMask)); }
    // 0x8283BF40
    AnimationPart *GetPart(int partIdx) { return (AnimationPart *)((char *)this + (mPartsOffsets[partIdx] & AnimationData::kPartOffsetMask)); }
};

/// The physics parameters of one bone (ragdoll volume and joint limits).
struct PhysicsParamBoneData_
{
    rw::math::vpu::Quaternion mParentOrientation;
    rw::math::vpu::Quaternion mJointOrientation;
    rw::math::vpu::Vector3 mSize;
    rw::math::vpu::Quaternion mOrientation;
    rw::math::vpu::Vector3 mPosition;
    float mTwistLimit;
    float mSwingLimit;
    float mMass;
    Util::FastString<30> mBoneName;

    float GetMass() const;

    // 0x82D8B910
    const Util::FastString<30> &GetBoneName() const { return mBoneName; }
    // 0x82D8DEE8
    rw::math::vpu::Vector3 GetVolumeSize() const { return mSize; }
    // 0x82D8DF00
    rw::math::vpu::Quaternion GetVolumeOrientation() const { return mOrientation; }
    // 0x82D8DF18
    rw::math::vpu::Vector3 GetVolumePosition() const { return mPosition; }
    // 0x82D8DF30
    rw::math::vpu::Quaternion GetJointOrientation() const { return mJointOrientation; }
    // 0x82D8DF48
    rw::math::vpu::Quaternion GetParentOrientation() const { return mParentOrientation; }

    // 0x82D8B920
    float GetSwingLimit() const { return mSwingLimit; }
    // 0x82D8B930
    float GetTwistLimit() const { return mTwistLimit; }
};

/// The physics parameters of a skeleton (HT_PHYSICSPARAMS data): mNbBones PhysicsParamBoneData_.
struct PhysicsParamData_
{
    unsigned int mNbBones;
    unsigned int mPadding[3];
    PhysicsParamBoneData_ mBones[1];

    /**
      \brief Finds the parameters of a bone by name.
      \param boneName  The bone name.
      \return          The bone's parameters, or NULL when it has none.
    */
    // 0x82DA8B80
    const PhysicsParamBoneData_ *GetBone(const Util::FastString<30> &boneName) const
    {
        for (unsigned int bone = 0; bone < mNbBones; ++bone)
        {
            if (mBones[bone].mBoneName == boneName)
                return &mBones[bone];
        }

        return NULL;
    }

    // 0x82D8B940 (the assert reports line 368 of the original header)
#line 366
    const PhysicsParamBoneData_ *GetBoneWithIndex(int boneId) const
    {
        XCORE_ASSERT(boneId >=0 && boneId < (int)mNbBones);
        return &mBones[boneId];
    }

    // 0x82D8B9D0
    int GetNbBones() const { return mNbBones; }

    /**
      \brief The nearest ancestor of a bone that has physics parameters.
      \param hHierarchy  The hierarchy the bone belongs to.
      \param bone        The bone index.
      \return            The ancestor's bone index, or -1 when no ancestor has parameters.
    */
    // 0x82DA8C78
    int GetParentID(const HierarchyData *hHierarchy, int bone) const
    {
        int parent = hHierarchy->GetParent(bone);

        while (parent != -1 && GetBone(hHierarchy->GetName(parent)) == NULL)
            parent = hHierarchy->GetParent(parent);

        return parent;
    }
};

/// A float animation attribute value.
struct AttributeReal
{
    float mValue;
    unsigned int mPadding[3];

    // 0x8283BF60
    void GetValue(float &f) const { f = mValue; }
};

/// A vector animation attribute value.
struct AttributeVec
{
    rw::math::vpu::Vector3 mValue;

    // 0x82842B08
    void GetValue(rw::math::vpu::Vector3 &v) const { v = mValue; }
};

/// The contact animation attribute (24 bytes): the name of the bone in contact and how much it is in
/// contact; one of the attribute types of anim/animtree/attribute.h (AsContact).
struct ContactAttr
{
    Util::FastString<30> mBoneInContact;
    float mInContact;
};

/// A contact animation attribute value: the bone in contact and how much it is in contact.
struct AttributeContact
{
    Util::FastString<30> mBoneName;
    float mInContact;

    // 0x82850BC0
    void GetValue(ContactAttr &cattr) const
    {
        cattr.mBoneInContact = mBoneName;
        cattr.mInContact = mInContact;
    }
};

/// One volume of a blend space volume set: its matrix and the offsets (from the start of the volume)
/// of its normals, heights and animation indexes; the volumes of a set follow each other (mSize
/// bytes each).
struct BlendSpaceVolumeData_
{
    unsigned int mSize;
    unsigned int mAnimIndexesOffset;
    unsigned int mHeightsOffset;
    unsigned int mNormalsOffset;
    NMatrix mMatrix;

    // 0x8283BF70
    const NMatrix *GetMatrix() const { return &mMatrix; }
    // 0x8283BF80
    const NVector *GetNormals() const { return (const NVector *)((const char *)this + mNormalsOffset); }
    // 0x8283BF90
    const float *GetHeights() const { return (const float *)((const char *)this + mHeightsOffset); }
    // 0x8283BFA0
    const unsigned int *GetAnimIndexes() const { return (const unsigned int *)((const char *)this + mAnimIndexesOffset); }
    // 0x8283BFB0
    const BlendSpaceVolumeData_ *GetNext() const { return (const BlendSpaceVolumeData_ *)((const char *)this + mSize); }
};

/// A named set of blend space volumes over mNbDimensions named dimensions; the sets of a blend
/// space follow each other (mSize bytes each).
struct BlendSpaceVolumeSetData_
{
    unsigned int mSize;
    Util::FastString<36> mName;
    unsigned int mNbDimensions;
    unsigned int mDimensionNamesOffset;
    unsigned int mNbVolumes;
    unsigned int mVolumesOffset;

    // 0x8283BFC0
    const Util::FastString<36> &GetName() const { return mName; }
    // 0x8283BFD0
    unsigned int GetNbDimensions() const { return mNbDimensions; }
    // 0x8283BFE0
    const Util::FastString<30> *GetDimensionNames() const { return (const Util::FastString<30> *)((const char *)this + mDimensionNamesOffset); }
    // 0x8283BFF0
    unsigned int GetNbVolumes() const { return mNbVolumes; }
    // 0x8283C000
    const BlendSpaceVolumeSetData_ *GetNext() const { return (const BlendSpaceVolumeSetData_ *)((const char *)this + mSize); }

    // 0x8283C010 (the assert reports line 469 of the original header)
#line 467
    const BlendSpaceVolumeData_ *GetVolume(unsigned int index) const
    {
        XCORE_ASSERT(index < mNbVolumes);
        const BlendSpaceVolumeData_ *volume = (const BlendSpaceVolumeData_ *)((const char *)this + mVolumesOffset);

        for (unsigned int i = 0; i < index; ++i)
            volume = volume->GetNext();

        return volume;
    }
};

/// A blend space (HT_BLENDSPACE data): the names of its animations and its volume sets.
struct BlendSpaceData
{
    unsigned int mNbAnimations;
    unsigned int mAnimationNamesOffset;
    unsigned int mNbVolumeSets;
    unsigned int mVolumeSetsOffset;
    unsigned int mMaxNbDimensions;

    // 0x8283C0B8
    unsigned int GetMaxNbDimensions() const { return mMaxNbDimensions; }
    // 0x8283C0C8
    unsigned int GetNbAnimations() const { return mNbAnimations; }
    // 0x8283C0D8
    const Util::FastString<36> *GetAnimationNames() const { return (const Util::FastString<36> *)((const char *)this + mAnimationNamesOffset); }
    // 0x8283C0E8
    unsigned int GetNbVolumeSets() const { return mNbVolumeSets; }

    // 0x8283C0F8 (the assert reports line 493 of the original header)
#line 491
    const BlendSpaceVolumeSetData_ *GetVolumeSet(unsigned int index) const
    {
        XCORE_ASSERT(index < mNbVolumeSets);
        const BlendSpaceVolumeSetData_ *volumeSet = (const BlendSpaceVolumeSetData_ *)((const char *)this + mVolumeSetsOffset);

        for (unsigned int i = 0; i < index; ++i)
            volumeSet = volumeSet->GetNext();

        return volumeSet;
    }
};

/// A phase blend node (HT_PHASEBLEND data): the attributes, the blend attribute name and the names
/// of the children it blends by phase.
struct PhaseBlendData
{
    unsigned int mNbAttributes;
    unsigned int mAttributesOffset;
    unsigned int mNbChildren;
    unsigned int mPadding;
    Util::FastString<30> mBlendAttributeName;
    Util::FastString<36> mChildren[1];

    /// The name of the node, from the DataHeaderSt in front of it.
    // 0x8283C1A0
    const Util::FastString<36> &GetName() const { return ((const DataHeaderSt *)((const char *)this - kAlignedDataHeaderSize))->mName; }
};

/// A switch node (HT_SWITCHNODE data): the key it switches on, the names of its children and the
/// key value selecting each child.
struct SwitchNodeData
{
    Util::FastString<30> mSwitchKey;
    unsigned int mChildrenOffset;
    unsigned int mAttrValuesOffset;
    unsigned int mNbChildren;
    unsigned int mPadding;

    // 0x8283C1B0
    unsigned int GetNbChildren() const { return mNbChildren; }
    // 0x82863A10
    Util::FastString<30> GetSwitchKey() const { return mSwitchKey; }
    // 0x8283C1C0
    const Util::FastString<36> *GetChildren() const { return (const Util::FastString<36> *)((const char *)this + mChildrenOffset); }
    // 0x8283C1D0
    const Util::FastString<30> *GetAttrValues() const { return (const Util::FastString<30> *)((const char *)this + mAttrValuesOffset); }
};

/// A curve: a scale and mNbPairs value pairs.
struct CurveHeader
{
    float mScale;
    unsigned int mNbPairs;
    float mValues[1];
};

/// Whether an animation stays loaded.
enum eAnimLifeTime
{
    TRANSIENT = 0,
    PERMANENT = 1,
};

/// The kind of an animation branch point.
enum eBranchType
{
    eBranchType_StartEnd = 0,
    eBracnhType_BranchPoint = 1,
};

/// The priority of an animation channel.
enum eChannelPriority
{
    eChannelPriority_Low = 0,
    eChannelPriority_Med = 1,
    eChannelPriority_High = 2,
};

/// How a transition starts the next animation.
enum eTransType
{
    TRANS_TYPE_DEFAULT = 0,
    TRANS_TYPE_PLAY = 1,
    TRANS_TYPE_BLEND = 2,
    TRANS_TYPE_CHANNELBLEND = 3,
    TRANS_TYPE_SEQUENCE = 4,
};

/// Whether a transition goes over or under the current animation.
enum eTransitionPlacement
{
    OVER = 0,
    UNDER = 1,
};

/// A branch point of an animation: its kind and time.
struct tAnimBranchInfo
{
    eBranchType Type;
    float BranchTime;
};

/// Compressed rotation and translation keys: a quaternion as axis-angle bytes, as three or four
/// quantized shorts, and a translation as three shorts.
struct tQuatAxisAngle
{
    unsigned char data[6];
};

struct tQuatQuantize3
{
    short data[3];
};

struct tQuatQuantize4
{
    short data[4];
};

struct tTransCompressed
{
    short t[3];
};

} // namespace Anim

#endif // ANIM_SHARED_ANIMFORMATS_H
