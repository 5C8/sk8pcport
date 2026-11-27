// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The player physics sound controller and the board/player 3D position controllers.

#ifndef AUDIO_SFXCTL_SFXCTL_PHYSICS_HPP
#define AUDIO_SFXCTL_SFXCTL_PHYSICS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl_3dobjpos.hpp"
#include "physics/output/data/physout_collision.h"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;

// Defined in audio/music/musictasks.h, whose include chain is far heavier than this header:
// declared ahead (MSVC forward-declared enums) for the members and getters below.
enum eAudioMaterialTypes : int;
enum eWheelType : int;
enum eSk8Characters : int;

/// 3D position controller that places a sound at the player's skateboard.
class SFXCTL_3DBoardPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C14A0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DBoardPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);
};

/// 3D position controller that places a sound at the player skater.
class SFXCTL_3DPlayerPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1490
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DPlayerPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);
};

/// Sound controller that samples the player's physics output each update (position, speeds,
/// wheels, grinds, tricks, impacts, contact materials, wipeouts) for the skater sound objects.
class SFXCTL_PlayerPhysics : public SFXCTL
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_3DPlayerPos *mpSFXCTLPlayerPosition;
    SFXCTL_3DBoardPos *mpSFXCTLBoardPosition;
    CSTATE_Player *mpPlayerState;
    rw::math::vpu::Vector3 mvPosition;
    rw::math::vpu::Vector3 mvPrevPosition;
    rw::math::vpu::Vector3 mvForward;
    rw::math::vpu::Vector3 mvVelocity;
    rw::math::vpu::Vector3 mvPrevVelocity;
    rw::math::vpu::Vector3 mvAcceleration;
    rw::math::vpu::Vector3 mvBoardPosition;
    rw::math::vpu::Vector3 mvBoardForward;
    rw::math::vpu::Vector3 mvBoardVelocity;
    Sk8::Physics::eGrindType mGrindType;
    int mNumwheelsOnGround;
    float mTurn;
    float mBoardSpeed;
    float mPlayerSpeed;
    float mGameSpeed;
    bool mIsRewinding;
    float mGrindImpact;
    float mWheelSlide;
    float mTimeInAir;
    float mTimeToLand;
    float mPrevTimeInAir[4];
    float mJumpHeight;
    float mDeckTilt;
    float mRightFootYSpeed;
    float mLeftFootYSpeed;
    float mRightFootAngularSpeed;
    float mLeftFootAngularSpeed;
    float mDistance;
    float mTorsoAngVel;
    bool mInAir;
    bool mbIsPushing;
    bool mbPushStarted;
    bool mbIsFootBraking;
    bool mbIsGenerallyPushing;
    bool mbIsManualBraking;
    bool mbIsManual;
    bool mbIsRailGrind;
    bool mbWasRailGrind;
    bool mbIsPerformingTrick;
    bool mbIsTrickWithScrape;
    int mTrickType;
    rw::math::vpu::Vector3 mWheelPos[4];
    int mImpactLevel[4];
    bool mLanded[4];
    float mJumpFraction;
    rw::math::vpu::Vector3 mDeckLocalXYZAngularSpeed;
    Sk8::Physics::SkeletonCollisionInfoAudio mSkeletonCollisionInfo;
    bool mbFrontTruckInContact;
    bool mbBackTruckInContact;
    bool mbDeckInContact;
    bool mLeftFootOnDeck;
    bool mRightFootOnDeck;
    eAudioMaterialTypes mWheelMaterial[4];
    pegasus::tSurfacePatternType mSurfacePattern[4];
    eAudioMaterialTypes mFrontTruckMaterial;
    eAudioMaterialTypes mBackTruckMaterial;
    eAudioMaterialTypes mDeckMaterial;
    float mDeckSlideSpeed;
    float mDeckContactForce;
    bool mbIsWipingOut;
    bool mbIsWipeOutOver;
    float mWheelOcclusion;
    eWheelType mWheelHardness;
    bool mbIsGrabbingLeft;
    bool mbIsGrabbingRight;
    bool mbIsReverting;
    eAudioMaterialTypes mGrindMaterial;
    int mScore;
    int mLineScore;
    eSk8Characters mCharacterType;
    bool mIsAvoidingByBraking;
    bool mIsAvoidingByTurning;
    bool mIsCelebrating;
    bool mWipeoutSeen;
    bool mRespawnSeen;
    bool mBigTrickSeen;
    bool mBigTrickCompleted;
    bool mCanSeePlayer;
    float mCompression;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C14B0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_PlayerPhysics::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXCTL_PlayerPhysics();

    virtual ~SFXCTL_PlayerPhysics();

    virtual void InitSFX();

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void UpdateParams(float t);

    virtual void Detach();

    // 0x8290C848
    rw::math::vpu::Vector3 GetPosition()
    {
        return mvPosition;
    }

    // 0x8290C860
    rw::math::vpu::Vector3 GetVelocity()
    {
        return mvVelocity;
    }

    // 0x8290C878
    rw::math::vpu::Vector3 GetAcceleration()
    {
        return mvAcceleration;
    }

    // 0x8290C890
    rw::math::vpu::Vector3 GetBoardPosition()
    {
        return mvBoardPosition;
    }

    rw::math::vpu::Vector3 GetBoardForward()
    {
        return mvBoardForward;
    }

    rw::math::vpu::Vector3 GetBoardVelocity()
    {
        return mvBoardVelocity;
    }

    // 0x8290C8A8
    float GetTurn()
    {
        return mTurn;
    }

    // 0x8290C8B8
    bool GetInAir()
    {
        return mInAir;
    }

    // 0x8290C8C8
    bool IsPushing()
    {
        return mbIsPushing;
    }

    // 0x8290C8D8
    bool IsPushStarted()
    {
        return mbPushStarted;
    }

    // 0x8290C8E8
    float GetDistance()
    {
        return mDistance;
    }

    // 0x8290C8F8
    float GetBoardSpeed()
    {
        return mBoardSpeed;
    }

    // 0x8290C908
    float GetPlayerSpeed()
    {
        return mPlayerSpeed;
    }

    // 0x8290C918
    float GetGameSpeed()
    {
        return mGameSpeed;
    }

    // 0x8290C928
    bool IsRewinding()
    {
        return mIsRewinding;
    }

    // 0x8290C938
    bool IsFootBrake()
    {
        return mbIsFootBraking;
    }

    // 0x8290C948
    bool IsManualBrake()
    {
        return mbIsManualBraking;
    }

    // 0x8290C958
    bool IsGenerallyPushing()
    {
        return mbIsGenerallyPushing;
    }

    // 0x8290C968
    bool IsManual()
    {
        return mbIsManual;
    }

    // 0x8290C978
    bool IsRailGrind()
    {
        return mbIsRailGrind;
    }

    // 0x8290C988
    Sk8::Physics::eGrindType GetGrindType()
    {
        return mGrindType;
    }

    // 0x8290C998
    float GetGrindImpact()
    {
        return mGrindImpact;
    }

    // 0x8290C9A8
    bool WasRailGrind()
    {
        return mbWasRailGrind;
    }

    // 0x8290C9B8
    int GetNumWheelsOnGround()
    {
        return mNumwheelsOnGround;
    }

    // 0x8290C9C8
    rw::math::vpu::Vector3 GetWheelPos(Sk8::Physics::eWheelIndex wheel)
    {
        return mWheelPos[wheel];
    }

    // 0x8290C9E8
    float GetWheelSlide()
    {
        return mWheelSlide;
    }

    // 0x8290C9F8
    float GetTimeInAir()
    {
        return mTimeInAir;
    }

    // 0x8290CA08
    float GetTimeToLand()
    {
        return mTimeToLand;
    }

    // 0x8290CA18
    float GetJumpHeight()
    {
        return mJumpHeight;
    }

    // 0x8290CA28
    float GetTorsoAngularVel()
    {
        return mTorsoAngVel;
    }

    // 0x8290CA38
    bool IsPerformingTrick()
    {
        return mbIsPerformingTrick;
    }

    // 0x8290CA48
    bool IsTrickWithScrape()
    {
        return mbIsTrickWithScrape;
    }

    // 0x8290CA58
    int TrickType()
    {
        return mTrickType;
    }

    // 0x8290CA68
    int GetImpactLevel(int index)
    {
        return mImpactLevel[index];
    }

    // 0x8290CA80
    bool GetLanded(int index)
    {
        return mLanded[index];
    }

    // 0x8290CA90
    float GetJumpFraction()
    {
        return mJumpFraction;
    }

    // 0x8290CAA0
    float GetDeckTilt()
    {
        return mDeckTilt;
    }

    // 0x8290CAB0
    rw::math::vpu::Vector3 GetDeckLocalXYZAngularSpeed()
    {
        return mDeckLocalXYZAngularSpeed;
    }

    // 0x8290CAC8
    float GetLeftFootYSpeed()
    {
        return mLeftFootYSpeed;
    }

    // 0x8290CAD8
    float GetRightFootYSpeed()
    {
        return mRightFootYSpeed;
    }

    // 0x8290CAE8
    float GetLeftFootAngularSpeed()
    {
        return mLeftFootAngularSpeed;
    }

    // 0x8290CAF8
    float GetRightFootAngularSpeed()
    {
        return mRightFootAngularSpeed;
    }

    // 0x8290CB08
    const Sk8::Physics::SkeletonCollisionInfoAudio &GetSkeletonCollisionInfo()
    {
        return mSkeletonCollisionInfo;
    }

    const bool IsFrontTruckInContact()
    {
        return mbFrontTruckInContact;
    }

    bool IsBackTruckInContact()
    {
        return mbBackTruckInContact;
    }

    bool IsDeckInContact()
    {
        return mbDeckInContact;
    }

    // 0x8290CB18
    bool IsLeftFootOnDeck()
    {
        return mLeftFootOnDeck;
    }

    // 0x8290CB28
    bool IsRightFootOnDeck()
    {
        return mRightFootOnDeck;
    }

    // 0x8290CB38
    eAudioMaterialTypes GetWheelMaterial(int index)
    {
        return mWheelMaterial[index];
    }

    // 0x8290CB50
    pegasus::tSurfacePatternType GetSurfacePattern(int index)
    {
        return mSurfacePattern[index];
    }

    eAudioMaterialTypes GetFrontTruckMaterial()
    {
        return mFrontTruckMaterial;
    }

    eAudioMaterialTypes GetBackTruckMaterial()
    {
        return mBackTruckMaterial;
    }

    // 0x8290CB68
    eAudioMaterialTypes GetDeckMaterial()
    {
        return mDeckMaterial;
    }

    float GetDeckSlideSpeed()
    {
        return mDeckSlideSpeed;
    }

    // 0x8290CB78
    float GetDeckContactForce()
    {
        return mDeckContactForce;
    }

    // 0x8290CB88
    bool IsWipingOut()
    {
        return mbIsWipingOut;
    }

    // 0x8290CB98
    bool IsWipeOutOver()
    {
        return mbIsWipeOutOver;
    }

    // Out of line in SFXCTL_Physics.cpp (0x8292B888): the local skater's wheel type, else the NPC
    // wheel type. (The generator had an inline body returning mWheelHardness here.)
    eWheelType GetWheelType();


    // 0x8290CBA8
    float GetWheelOcclusion()
    {
        return mWheelOcclusion;
    }

    // 0x8290CBB8
    bool GetIsGrabbingRight()
    {
        return mbIsGrabbingRight;
    }

    // 0x8290CBC8
    bool GetIsGrabbingLeft()
    {
        return mbIsGrabbingLeft;
    }

    // 0x8290CBD8
    bool GetIsReverting()
    {
        return mbIsReverting;
    }

    // 0x8290CBE8
    eAudioMaterialTypes GetGrindMaterial()
    {
        return mGrindMaterial;
    }

    bool InBailState();

    int GetCurrentScore()
    {
        return mScore;
    }

    int GetLineScore()
    {
        return mLineScore;
    }

    eSk8Characters GetCharacterType()
    {
        return mCharacterType;
    }

    // 0x8290CBF8
    bool IsAvoidingByBraking()
    {
        return mIsAvoidingByBraking;
    }

    // 0x8290CC08
    bool IsAvoidingByTurning()
    {
        return mIsAvoidingByTurning;
    }

    bool IsCelebrating()
    {
        return mIsCelebrating;
    }

    // 0x8290CC18
    bool WipeoutSeen()
    {
        return mWipeoutSeen;
    }

    bool RespawnSeen()
    {
        return mRespawnSeen;
    }

    // 0x8290CC28
    bool BigTrickSeen()
    {
        return mBigTrickSeen;
    }

    // 0x8290CC38
    bool BigTrickCompleted()
    {
        return mBigTrickCompleted;
    }

    // 0x8290CC48
    bool CanSeePlayer()
    {
        return mCanSeePlayer;
    }

    // 0x8290CC58
    float GetCompression()
    {
        return mCompression;
    }

private:
    void Reset();

    int ConvertToImpactLevelFromTime(float time) const;

    void UpdateWheelLevelFromTime(Sk8::Physics::eWheelIndex wheel, float time, float delta);

    void CalculateWheelOcclusion(rw::math::vpu::Vector3 boardUp, rw::math::vpu::Vector3 boardLook);

    void UpdateNicotine();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_PHYSICS_HPP
