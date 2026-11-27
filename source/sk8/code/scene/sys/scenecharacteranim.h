// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneCharacterAnim: the animation a scene plays on one of its characters.

#ifndef SCENE_SYS_SCENECHARACTERANIM_H
#define SCENE_SYS_SCENECHARACTERANIM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/Animatable.h"
#include "EASTL/string.h"
#include "scaffold/core/memory/eastl_allocator.h"

namespace Sk8 {
namespace Scene {

class SceneCharacter;

} // namespace Scene
} // namespace Sk8

namespace UCOM {

class Object;

} // namespace UCOM

namespace Sk8 {
namespace Scene {

/// The animation of a scene character: plays a scene animation from an anim database on the
/// character's skeleton, with the arm and leg twist bones recomputed from their parents.
class SceneCharacterAnim : public Anim::Animatable
{
    int mLeftArm;
    int mLeftArmTwist;
    int mLeftForeArm;
    int mLeftForeArmTwist;
    int mLeftForeArmTwist1;
    int mLeftUpLeg;
    int mLeftUpLegTwist;
    int mRightArm;
    int mRightArmTwist;
    int mRightForeArm;
    int mRightForeArmTwist;
    int mRightForeArmTwist1;
    int mRightUpLeg;
    int mRightUpLegTwist;
    bool mAnimValid;
    eastl::basic_string<char,xcore::eastl_alloc<39> > mAnimDBName;
    eastl::basic_string<char,xcore::eastl_alloc<39> > mAnimPlayName;
    SceneCharacter *mSceneCharacter;
    int mTrajBoneIndex;
    int mHipsBoneIndex;
    int mSkateboardBoneIndex;
    rw::math::vpu::Vector3 mHipsPos;
    Anim::PoseBufferExt<AnimCmdSys::SQTExt> mBPSQTBuffer;
    Anim::PoseBufferExt<AnimCmdSys::SQTExt> mTwistSQTBuffer;

public:
    SceneCharacterAnim(UCOM::Object *owner, const char *animDBName, const char *animPlayName);

    virtual ~SceneCharacterAnim();

    virtual Anim::AnimTree::Animation *GetAnimTree(PoolStack<Anim::AnimTree::Animation> *tree, const Util::FastString<36> &animName);

    virtual void EvalCurrAnim();

    void SwapAnimation(const char *animDBName, const char *animPlayName);

    void ResetAnim();

    void SetAnimToTime(float time);

    rw::math::vpu::Vector3 GetHipsPosition();

    // 0x82F57470
    bool IsValid()
    {
        return mAnimValid;
    }

private:
    void TwistThatBone(const rw::math::vpu::Quaternion &qBPSrc, const rw::math::vpu::Quaternion &qSrc, const rw::math::vpu::Quaternion &qBPDst, rw::math::vpu::Quaternion &qDst, float ratio);

    void ComputeExpressions();

    void PrintVector3(rw::math::vpu::Vector3 &vec);

    void PrintVector4(rw::math::vpu::Vector4 &vec);

    void PrintMatrix44(rw::math::vpu::Matrix44 &matrix);

    void Init();

    void Purge();
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENECHARACTERANIM_H
