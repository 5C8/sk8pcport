// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::CharacterAnimSaver: saves the replay skater's animation to a file, frame by frame.

#ifndef SCENE_SYS_CHARACTERANIMSAVER_H
#define SCENE_SYS_CHARACTERANIMSAVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/interfaces/itimecontroller.h"
#include "scaffold/util/FastString.h"
#include "scene/icharacteranimsaver.h"

namespace Sk8 {

class IDataSysClient;
namespace Input {

class InputSK8;

} // namespace Input

namespace Scene {

class CharacterAnimSaver;

/// The time controller of a character animation save: steps the replay frame by frame from the start
/// to the end frame while the saver records each frame.
class CASSTimeController : public Sk8::ITimeController
{
    const Sk8::IDataSysClient &mDataSys;
    unsigned int mCurrentReplayFrame;
    unsigned int mStartFrame;
    unsigned int mEndFrame;
    float mCurrentReplayFrameDelta;
    bool mStateIsPlay;
    CharacterAnimSaver *mCAS;

public:
    CASSTimeController(CharacterAnimSaver *pCAS, const Sk8::IDataSysClient &datasys, unsigned int startframe, unsigned int endframe);

    virtual ~CASSTimeController();

    virtual void ReadInput(float dT, Sk8::Input::InputSK8 *input1, Sk8::Input::InputSK8 *input2);

    virtual Sk8::ITimeController::TimeInfo GetTickCount() const;

    virtual void Update(float dT);

    virtual bool IsInReplay() const;
};

/// One save of a character animation: a buffer with a header, the bone names and one pose (a matrix
/// per bone) per frame.
class CharacterAnimSaveSession
{
    unsigned int mNumBones;
    unsigned int mNumFrames;
    unsigned int mHeaderSize;
    unsigned int mBoneNamesSize;
    unsigned int mPoseFrameSize;
    unsigned int mAllocSize;
    char *mBuffer;

public:
    CharacterAnimSaveSession(unsigned int numBones, unsigned int numFrames);

    virtual ~CharacterAnimSaveSession();

    bool StartSaving();

    void SaveBoneNames(const Util::FastString<30> *boneNames);

    void SavePoseBuffer(unsigned int frameNumber, const rw::math::vpu::Matrix44 *localToWorld, const rw::math::vpu::Matrix44 *poseBuffer);

    void FinishSaving();
};

/// Records the replay skater's animation between two replay frames into a CharacterAnimSaveSession.
class CharacterAnimSaver : public ICharacterAnimSaver
{
    CharacterAnimSaveSession *mCharacterAnimSaveSession;
    unsigned int mNumBones;
    unsigned int mStartFrame;
    unsigned int mCurrentFrame;
    unsigned int mEndFrame;

public:
    CharacterAnimSaver();

    virtual ~CharacterAnimSaver();

    virtual void SaveReplaySkaterAnim(int startFrame, int endFrame);

    // 0x82F57868
    virtual bool IsSaving()
    {
        return mCharacterAnimSaveSession != 0;
    }

    virtual void SaveFrameBegin(unsigned int numBones);

    virtual void SavePoseBuffer(const rw::math::vpu::Matrix44 *localToWorld, const rw::math::vpu::Matrix44 *poseBuffer);

    virtual void SaveFrameEnd();

    bool IsFrameRecorded(unsigned int frame);

    void Init();

    void Purge();
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_CHARACTERANIMSAVER_H
