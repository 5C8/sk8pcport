// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::CharacterAnimSaver: records the local skater's replay animation (bone names, then
/// one pose per replay frame) into a buffer and saves it as an .anm file.

#include "characteranimsaver.h"

#include "main/simpres/interfaces/idatasysclient.h"
#include "main/simpres/manualtimecontroller.h"
#include "presentation/presentation.h"
#include "scaffold/singletons/thexallocator.h"

namespace Sk8 {
namespace Scene {

// The saved file: a header of four words (magic, version, bone count, frame count), the bone
// names in fixed-size slots, then per frame the local-to-world matrix and one matrix per bone.
enum
{
    kAnimFileMagic = 0x616E6D64,    // 'anmd'
    kAnimFileVersion = 1,
    kAnimFileHeaderSize = 16,
    kBoneNameSize = 32
};

// 0x82F57678
void CASSTimeController::ReadInput(float dT, Sk8::Input::InputSK8 *input1, Sk8::Input::InputSK8 *input2)
{
}

/**
  \brief Starts the save replay at startframe, playing.
  \param pCAS        The saver that records the frames; the replay waits for it.
  \param datasys     The data system the replay frames come from.
  \param startframe  First replay frame to save.
  \param endframe    Last replay frame to save.

  The replay steps one recorded frame at a time (delta 1) from startframe to endframe; ReadInput
  ignores the pads.

  The save has to step every replay frame exactly once and only after the saver has recorded it
  (Update), never in real time. IsInReplay answers false: to the presentation the save is not a
  replay the player watches.
*/
// 0x82F57630
CASSTimeController::CASSTimeController(CharacterAnimSaver *pCAS, const Sk8::IDataSysClient &datasys, unsigned int startframe, unsigned int endframe)
    : mDataSys(datasys)
    , mCurrentReplayFrame(startframe)
    , mStartFrame(startframe)
    , mEndFrame(endframe)
    , mCurrentReplayFrameDelta(1.0f)
    , mStateIsPlay(true)
    , mCAS(pCAS)
{
}

// 0x82F57680
CASSTimeController::~CASSTimeController()
{
}

/// The current replay frame, advancing at normal rate.
// 0x82F57698
Sk8::ITimeController::TimeInfo CASSTimeController::GetTickCount() const
{
    return ITimeController::TimeInfo(mCurrentReplayFrame, mCurrentReplayFrameDelta, 1.0f, ITimeController::kTimeControllerTimeDirection_Advancing);
}

/**
  \brief Steps to the next replay frame once the saver has recorded the current one; stops playing
         at the end frame.
  \param dT  Frame time (unused: the save steps by recorded frames, not by time).
*/
// 0x82F5A820
void CASSTimeController::Update(float dT)
{
    if (mStateIsPlay)
    {
        if (mCurrentReplayFrame >= mEndFrame || mEndFrame < mStartFrame)
        {
            mStateIsPlay = false;
        }
        else if (mCAS->IsFrameRecorded(mCurrentReplayFrame))
        {
            mCurrentReplayFrame = mDataSys.GetNextFrameNumber(mCurrentReplayFrame);
        }
    }
}

// 0x82F576D0
bool CASSTimeController::IsInReplay() const
{
    return false;
}

/**
  \brief Sets up the sizes of a save; the buffer is allocated by StartSaving.
  \param numBones   Bones per pose.
  \param numFrames  Frames to save.
*/
// 0x82F576E0
CharacterAnimSaveSession::CharacterAnimSaveSession(unsigned int numBones, unsigned int numFrames)
    : mNumBones(numBones)
    , mNumFrames(numFrames)
    , mHeaderSize(kAnimFileHeaderSize)
    , mBoneNamesSize(kBoneNameSize * numBones)
    , mPoseFrameSize((numBones + 1) * sizeof(rw::math::vpu::Matrix44))
    , mAllocSize(0)
    , mBuffer(0)
{
}

// 0x82F57730
CharacterAnimSaveSession::~CharacterAnimSaveSession()
{
}

/**
  \brief Allocates the save buffer, clears it and writes the file header.
  \return  Whether the buffer could be allocated.

  The buffer holds the whole save at once: the header, the bone names and every frame's pose, so
  its size grows with the frame range.
*/
// 0x82F5FEE8
bool CharacterAnimSaveSession::StartSaving()
{
    bool result = false;
    XCORE_ASSERT(mBuffer == 0);    // a session saves once

    // The header, the bone names, then one pose frame per frame of the range.
    mAllocSize = mHeaderSize + mBoneNamesSize + mPoseFrameSize * mNumFrames;
    mBuffer = static_cast<char *>(TheXAllocator::Get().GetCoreAllocator(kMemCategory_Scene).Alloc(
        mAllocSize, "CharAnimDataSaveBuffer", EA::Allocator::MEM_PERM));

    if (mBuffer)
    {
        rw::core::stdc::MemClear(mBuffer, mAllocSize);

        // The file header: magic, version, bone count, frame count.
        unsigned int *header = reinterpret_cast<unsigned int *>(mBuffer);
        header[0] = kAnimFileMagic;
        header[1] = kAnimFileVersion;
        header[2] = mNumBones;
        header[3] = mNumFrames;
        result = true;
    }
    else
    {
        // A long frame range may not fit; the caller then deletes the session and nothing is
        // saved.
        XCORE_PRINT("Scene", "[Scene] SkaterAnimSaver alloc of %d bytes failed.\n", mAllocSize);
    }
    return result;
}

/// Writes the bone names (one per bone), upper case, each in a 32-character slot after the header.
// 0x82F68B68
void CharacterAnimSaveSession::SaveBoneNames(const Util::FastString<30> *boneNames)
{
    if (mBuffer)
    {
        char *names = mBuffer + mHeaderSize;
        for (unsigned int bone = 0; bone < mNumBones; ++bone)
        {
            // A FastString<30> packs six characters per word; decode it to text, then copy it
            // into the bone's slot (at most 30 characters and the 0: it always fits).
            char stringBuff[32];
            boneNames[bone].ToUpperString(stringBuff);
            rw::core::stdc::StringnCopy(&names[bone * kBoneNameSize], stringBuff, kBoneNameSize);
        }
    }
}

/// Writes frame frameNumber (from the start of the save): localToWorld, then poseBuffer's mNumBones matrices.
// 0x82F57748
void CharacterAnimSaveSession::SavePoseBuffer(unsigned int frameNumber, const rw::math::vpu::Matrix44 *localToWorld, const rw::math::vpu::Matrix44 *poseBuffer)
{
    if (mBuffer)
    {
        rw::math::vpu::Matrix44 *frame = reinterpret_cast<rw::math::vpu::Matrix44 *>(mBuffer + mHeaderSize + mBoneNamesSize + mPoseFrameSize * frameNumber);
        frame[0] = *localToWorld;
        for (unsigned int bone = 0; bone < mNumBones; ++bone)
        {
            frame[bone + 1] = poseBuffer[bone];
        }
    }
}

/// Saves the buffer to SkaterAnimData<n>.anm and frees it (mBuffer keeps the freed pointer: the
/// session is deleted right after).
// 0x82F60060
void CharacterAnimSaveSession::FinishSaving()
{
    static int gRollNum = 0;
    XCORE_ASSERT(mBuffer != 0);

    // No directory: the file goes to the default save location; gRollNum numbers the files
    // saved this run (SkaterAnimData0.anm, SkaterAnimData1.anm, ...).
    char directory_name[8];
    directory_name[0] = '\0';
    char file_name[128];
    sprintf(file_name, "%s%s%d.anm", directory_name, "SkaterAnimData", gRollNum);
    ++gRollNum;

    // An existing file of the same name (from an earlier run) is overwritten.
    xcore::FileLoader &fileLoader =
        SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    if (fileLoader.SyncSave(file_name, mBuffer, mAllocSize,
                            xcore::FileLoader::kSaveMode_Overwrite))
    {
        XCORE_PRINT("Scene", "[Scene] Saved %s\n", file_name);
    }
    else
    {
        XCORE_PRINT("Scene", "[Scene] Failed to save %s\n", file_name);
    }

    TheXAllocator::Get().GetCoreAllocator(kMemCategory_Scene).Free(mBuffer, 0);
}

/// Creates an idle saver (no session).
// 0x82F57830
CharacterAnimSaver::CharacterAnimSaver() : mCharacterAnimSaveSession(0), mNumBones(0), mStartFrame(0), mCurrentFrame(0), mEndFrame(0)
{
}

// 0x82F57888
CharacterAnimSaver::~CharacterAnimSaver()
{
}

// 0x82F578A0
void CharacterAnimSaver::Init()
{
}

// 0x82F578A8
void CharacterAnimSaver::Purge()
{
}

// 0x82F578B0
bool CharacterAnimSaver::IsFrameRecorded(unsigned int frame)
{
    XCORE_ASSERT_MSG(mCurrentFrame >= frame, "[Scene] mCurrentFrame should always be >= frame.");
    bool recorded = false;
    if (mCurrentFrame > frame)
        recorded = true;
    return recorded;
}

/**
  \brief Called by the skater presentation before it hands over a frame's pose.
  \param numBones  Bones of the pose; must be the count the save was started with.

  Per replay frame, while IsSaving answers true, the skater presentation calls SaveFrameBegin,
  SavePoseBuffer and SaveFrameEnd; the CASSTimeController steps the replay only after
  SaveFrameEnd has counted the frame (IsFrameRecorded).
  Nothing is written here.
*/
// 0x82F57928
void CharacterAnimSaver::SaveFrameBegin(unsigned int numBones)
{
    XCORE_ASSERT(mCharacterAnimSaveSession != 0);
    XCORE_ASSERT(mNumBones == numBones);
}
// 0x82F60218
void CharacterAnimSaver::SaveFrameEnd()
{
    XCORE_ASSERT(mCharacterAnimSaveSession != 0);

    if (mCurrentFrame == mEndFrame)
    {
        mCharacterAnimSaveSession->FinishSaving();
        delete mCharacterAnimSaveSession;
        mCharacterAnimSaveSession = 0;

        // The end frame is recorded: the file is saved, and the replay goes back to the
        // player's control (a manual time controller) at the last frame the data system
        // wrote.

        Presentation *presentation = Presentation::Get();
        XCORE_ASSERT(presentation);
        presentation->GetDataSys().SetTimeController(new ManualTimeController(presentation->GetDataSys(), presentation->GetDataSys().GetLastFrameNumberWritten()));
    }
    else
    {
        ++mCurrentFrame;
    }
}
// 0x82F579A8
void CharacterAnimSaver::SavePoseBuffer(const rw::math::vpu::Matrix44 *localToWorld, const rw::math::vpu::Matrix44 *poseBuffer)
{
    XCORE_ASSERT(mCharacterAnimSaveSession != 0);
    XCORE_ASSERT(poseBuffer);
    mCharacterAnimSaveSession->SavePoseBuffer(mCurrentFrame - mStartFrame, localToWorld, poseBuffer);
}

// 0x82F68EC8
void CharacterAnimSaver::SaveReplaySkaterAnim(int startFrame, int endFrame)
{
    XCORE_ASSERT(mCharacterAnimSaveSession == 0);

    // The local skater's hierarchy gives the bone count and the bone names.
    SkaterPresentation &skaterPresentation = Presentation::Get()->GetSkaterPresentation();
    const Anim::PoseBufferExt<rw::math::vpu::Matrix44> &poseBuffer = skaterPresentation.GetSkaterPoseBuffer(skaterPresentation.GetLocalPlayerIndex());
    mNumBones = poseBuffer.GetHierarchy()->GetNbBones();

    mCharacterAnimSaveSession = new (kMemCategory_Scene, "CharacterAnimData", EA::Allocator::MEM_PERM) CharacterAnimSaveSession(mNumBones, endFrame - startFrame + 1);
    if (mCharacterAnimSaveSession->StartSaving())
    {
        mCharacterAnimSaveSession->SaveBoneNames(poseBuffer.GetHierarchy()->GetNames());

        // The frames are counted from startFrame: SaveFrameEnd saves the file once the end
        // frame is recorded.
        mCurrentFrame = startFrame;
        mStartFrame = startFrame;
        mEndFrame = endFrame;

        // A CASSTimeController steps the replay through the range as the frames are recorded,
        // in place of the player's time controller.
        Presentation *presentation = Presentation::Get();
        XCORE_ASSERT(presentation);
        presentation->GetDataSys().SetTimeController(new (kMemCategory_Scene, "CASSTimeController", EA::Allocator::MEM_TEMP) CASSTimeController(this, presentation->GetDataSys(), mStartFrame, mEndFrame));
    }
    else
    {
        delete mCharacterAnimSaveSession;
        mCharacterAnimSaveSession = 0;
    }
}

} // namespace Scene
} // namespace Sk8
