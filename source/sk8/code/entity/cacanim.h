// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Anim::cCACAnim: the animatable of a create-a-character skater model, posed on top of its bind pose.

#ifndef ENTITY_CACANIM_H
#define ENTITY_CACANIM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/Animatable.h"

namespace Sk8 {

class Entity;

} // namespace Sk8

namespace Anim {

struct DataHeaderSt;
class PlaybackData;

/// The animatable of a create-a-character skater model: animation trees are added to its bind pose
/// (the bind pose SQTs, or a pose header when SetBindPoseHdr gave one).
class cCACAnim : public Animatable
{
protected:
    AnimCmdSys::SQTExt *BindPoseSQTs;
    bool mUseBindPoseOnly;
    const DataHeaderSt *BindPoseHdr;

public:
    cCACAnim(Sk8::Entity *owner, AnimCmdSys::SQTExt *bindpose, bool presentationSide, const char *rigName, const char *playbackDataName);

    virtual ~cCACAnim();

    virtual void Reload();

    virtual AnimTree::Animation *GetAnimTree(PoolStack<AnimTree::Animation> *tree, const Util::FastString<36> &animName);

    void EvalCurrAnimWithPoseBuffer(const PlaybackData *pbd, rw::math::vpu::Matrix44Affine *poseBuffer, bool updateOldTime);

    void SetBindPoseHdr(const DataHeaderSt *BP)
    {
        BindPoseHdr = BP;
    }

    void SetAnimationsOn();

    void SetAnimationsOff();

    void DebugDump(const rw::math::vpu::Vector3 &pos);
};

} // namespace Anim

#endif // ENTITY_CACANIM_H
