// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::AnimTree::BlendSpace: animation node that blends clips in a blend space.

#ifndef ANIM_ANIMTREE_BLENDSPACE_H
#define ANIM_ANIMTREE_BLENDSPACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "animcmd/vectorutilities.h"
#include "physics/output/data/physout_filtered.h"
#include "singletons/thejobmanager.h"

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Attribute;
class Attributes;
class BlendPoseBuffer;
class Clip;
struct tAnimationEvalParams;

} // namespace AnimTree

struct BlendSpaceData;
struct BlendSpaceVolumeData_;
struct BlendSpaceVolumeSetData_;
struct DataHeaderSt;
class NVector;
class NVectorStack;
class cAnimDebugDumper;

namespace AnimTree {

/// Animation node that blends clips in a blend space: the blend space data (mBSD) holds volume sets whose volumes are
/// simplexes of (dimensions + 1) clips; UpdateParametrisation turns the attribute values (mAttributes) into blend
/// coefficients (mBlendcoefs) for the current volume (SolveVolume, Projection), and Eval evaluates the volume's clips
/// and blends them with these coefficients. SetVolumeSet selects the volume set by name, SetClip assigns the clip of
/// an index.
class BlendSpace : public Animation
{
    Anim::DataHeaderSt *mHeader;
    const Anim::BlendSpaceData *mBSD;
    const Anim::BlendSpaceVolumeSetData_ *mCurrentVolumeSet;
    const Anim::BlendSpaceVolumeData_ *mCurrentVolume;
    AnimProperty *mAnimProperties;
    Anim::NVectorStack *mVectorStack;
    Anim::NVector *mBlendcoefs;
    Anim::NVector *mAttributes;
    Clip **mClips;
    float mTime;

public:
    BlendSpace();

    virtual ~BlendSpace();

    void Init(Anim::DataHeaderSt *hdr);

    virtual void AddTime(float dt, AnimProperty *animProp);

    virtual void Eval(const tAnimationEvalParams &params, bool doEval);

    virtual void EvalBlendPose(BlendPoseBuffer &buffer);

    virtual float GetLength() const;

    virtual float GetTime() const;

    virtual void SetTime(float time);

    virtual void SetSpeed(float speed);

    virtual void GetAttributes(Attributes &attributes, unsigned char f) const;

    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const;

    virtual bool SetAttributes(const SettableAtts &atts);

    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const;

    void SetVolumeSet(const Util::FastString<36> &volumeSetName);

    void SetClip(unsigned int clipIdx, Clip *clip);

private:
    void UpdateParametrisation();

    void Projection(const Anim::BlendSpaceVolumeData_ *vol, const Anim::NVector *coords, Anim::NVector *result);

    bool SolveVolume(const Anim::BlendSpaceVolumeData_ *vol, Anim::NVector *mAttributes, Anim::NVector *coords, Anim::NVector *temp);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_BLENDSPACE_H
