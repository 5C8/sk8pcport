// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_entity_animation: generated accessors for the "livingworld_entity_animation" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "anim/shared/animformats.h"
#include "livingworld/datatypes.h"
#include "sk8extern/anim/animclipblock.h"
#include "sk8extern/anim/animtransitioninfo.h"

namespace Attrib {

namespace Debug {

/// Empty companion of the attribute class in Attrib::Debug: the PDB records it (size 1, a
/// constructor only), but no function or data symbol of the binary refers to it.
class livingworld_entity_animation
{
};

} // namespace Debug

namespace Gen {

/// Animation setup of a living world pedestrian (Sk8::cPedAnimData, also as override data from
/// Sk8::Behaviours::OverrideAnimData): locomotion states, walk, brisk walk, run, slow run and flee
/// branches (turns by 45, 90, 135 and 180 degrees with their out time offsets, stand to walk and
/// walk to stand), flee speeds, converse and spectate clip blocks, hit reactions and collision
/// thresholds, wipeout recovery and get-up collision intervals and ground restart times, and debug
/// animation info; read by Sk8::Pedestrian, Sk8::Behaviours::PedestrianColliding and
/// Sk8::LivingWorld::IntentGen.
class livingworld_entity_animation : private Attrib::Instance
{
    typedef const char *TypeOf_Alert;
    typedef bool TypeOf_AllowRun;
    typedef const char *TypeOf_Ambient;
    typedef const char *TypeOf_AvoidBackDefault;
    typedef const char *TypeOf_AvoidBackFromRun;
    typedef const char *TypeOf_AvoidBackFromStand;
    typedef const char *TypeOf_AvoidForwardDefault;
    typedef const char *TypeOf_AvoidForwardFromRun;
    typedef const char *TypeOf_AvoidForwardFromStand;
    typedef const char *TypeOf_AvoidLeftDefault;
    typedef const char *TypeOf_AvoidLeftFromRun;
    typedef const char *TypeOf_AvoidLeftFromStand;
    typedef const char *TypeOf_AvoidRightDefault;
    typedef const char *TypeOf_AvoidRightFromRun;
    typedef const char *TypeOf_AvoidRightFromStand;
    typedef Anim::tAnimBranchInfo TypeOf_BriskWalkBranchInfo;
    typedef Anim::tAnimBranchInfo TypeOf_ChaseTiredBranchInfo;
    typedef const char *TypeOf_ChaseTiredCyc;
    typedef const char *TypeOf_ChaseTiredInto;
    typedef const char *TypeOf_ChaseTiredOut;
    typedef const char *TypeOf_CollisionBackStanding;
    typedef const char *TypeOf_CollisionFwdStanding;
    typedef float TypeOf_CollisionKnockdownOffset;
    typedef const char *TypeOf_CollisionLeftStanding;
    typedef const char *TypeOf_CollisionRightStanding;
    typedef const char *TypeOf_ConverseCellRightCyc;
    typedef const char *TypeOf_ConverseCellRightInto;
    typedef const char *TypeOf_ConverseCellRightOut;
    typedef Anim::tAnimClipBlock TypeOf_ConverseNegitiveBlock;
    typedef Anim::tAnimClipBlock TypeOf_ConverseNeutralBlock;
    typedef Anim::tAnimClipBlock TypeOf_ConversePositiveBlock;
    typedef const char *TypeOf_CrouchCollisionBack;
    typedef const char *TypeOf_CrouchCollisionFwd;
    typedef const char *TypeOf_CrouchCollisionLeft;
    typedef const char *TypeOf_CrouchCollisionRight;
    typedef Attrib::RefSpec TypeOf_DebugAnimInfo;
    typedef const char *TypeOf_Disappoint;
    typedef const char *TypeOf_FleeFromAlertIdle;
    typedef float TypeOf_FleeSpeedFast;
    typedef float TypeOf_FleeSpeedInitial;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTiredBranchInfo;
    typedef const char *TypeOf_FleeTiredCyc;
    typedef const char *TypeOf_FleeTiredInto;
    typedef const char *TypeOf_FleeTiredOut;
    typedef const char *TypeOf_FleeToAlertIdle;
    typedef const char *TypeOf_FleeTurnL135;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTurnL135BranchInfo;
    typedef float TypeOf_FleeTurnL135OutTimeOffset;
    typedef const char *TypeOf_FleeTurnL180;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTurnL180BranchInfo;
    typedef float TypeOf_FleeTurnL180OutTimeOffset;
    typedef const char *TypeOf_FleeTurnL45;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTurnL45BranchInfo;
    typedef float TypeOf_FleeTurnL45OutTimeOffset;
    typedef const char *TypeOf_FleeTurnL90;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTurnL90BranchInfo;
    typedef float TypeOf_FleeTurnL90OutTimeOffset;
    typedef const char *TypeOf_FleeTurnR135;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTurnR135BranchInfo;
    typedef float TypeOf_FleeTurnR135OutTimeOffset;
    typedef const char *TypeOf_FleeTurnR180;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTurnR180BranchInfo;
    typedef float TypeOf_FleeTurnR180OutTimeOffset;
    typedef const char *TypeOf_FleeTurnR45;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTurnR45BranchInfo;
    typedef float TypeOf_FleeTurnR45OutTimeOffset;
    typedef const char *TypeOf_FleeTurnR90;
    typedef Anim::tAnimBranchInfo TypeOf_FleeTurnR90BranchInfo;
    typedef float TypeOf_FleeTurnR90OutTimeOffset;
    typedef const char *TypeOf_FwdBriskWalkCyc;
    typedef const char *TypeOf_FwdFleeCyc;
    typedef const char *TypeOf_FwdRunCyc;
    typedef const char *TypeOf_FwdRunFastCyc;
    typedef const char *TypeOf_FwdRunMedCyc;
    typedef const char *TypeOf_FwdRunSlowCyc;
    typedef const char *TypeOf_FwdWalkCyc;
    typedef const char *TypeOf_GreetNegitive;
    typedef const char *TypeOf_GreetNeutral;
    typedef const char *TypeOf_GreetPositive;
    typedef const char *TypeOf_IdleBasicCyc;
    typedef const char *TypeOf_IdleListenCyc;
    typedef const char *TypeOf_IdleLookCyc;
    typedef float TypeOf_LightCollisionThreshold;
    typedef const char *TypeOf_LightHitLeftBackChannel;
    typedef const char *TypeOf_LightHitLeftChannel;
    typedef const char *TypeOf_LightHitRightBackChannel;
    typedef const char *TypeOf_LightHitRightChannel;
    typedef Sk8::LivingWorld::tLocomotionSpeedIntentMapping TypeOf_LocomotionStates;
    typedef const char *TypeOf_MotionGraphFile;
    typedef const char *TypeOf_PlayerRecNeg;
    typedef const char *TypeOf_PlayerRecPos;
    typedef const char *TypeOf_RunTurnL135;
    typedef Anim::tAnimBranchInfo TypeOf_RunTurnL135BranchInfo;
    typedef float TypeOf_RunTurnL135OutTimeOffset;
    typedef const char *TypeOf_RunTurnL180;
    typedef Anim::tAnimBranchInfo TypeOf_RunTurnL180BranchInfo;
    typedef float TypeOf_RunTurnL180OutTimeOffset;
    typedef const char *TypeOf_RunTurnL45;
    typedef Anim::tAnimBranchInfo TypeOf_RunTurnL45BranchInfo;
    typedef float TypeOf_RunTurnL45OutTimeOffset;
    typedef const char *TypeOf_RunTurnL90;
    typedef Anim::tAnimBranchInfo TypeOf_RunTurnL90BranchInfo;
    typedef float TypeOf_RunTurnL90OutTimeOffset;
    typedef const char *TypeOf_RunTurnR135;
    typedef Anim::tAnimBranchInfo TypeOf_RunTurnR135BranchInfo;
    typedef float TypeOf_RunTurnR135OutTimeOffset;
    typedef const char *TypeOf_RunTurnR180;
    typedef Anim::tAnimBranchInfo TypeOf_RunTurnR180BranchInfo;
    typedef float TypeOf_RunTurnR180OutTimeOffset;
    typedef const char *TypeOf_RunTurnR45;
    typedef Anim::tAnimBranchInfo TypeOf_RunTurnR45BranchInfo;
    typedef float TypeOf_RunTurnR45OutTimeOffset;
    typedef const char *TypeOf_RunTurnR90;
    typedef Anim::tAnimBranchInfo TypeOf_RunTurnR90BranchInfo;
    typedef float TypeOf_RunTurnR90OutTimeOffset;
    typedef const char *TypeOf_SGAlertFromIdle;
    typedef const char *TypeOf_SGAlertFromWalk;
    typedef const char *TypeOf_SGRadioChannel;
    typedef Anim::tAnimBranchInfo TypeOf_SlowRunTurn135BranchInfo;
    typedef const char *TypeOf_SlowRunTurnL135;
    typedef float TypeOf_SlowRunTurnL135OutTimeOffset;
    typedef const char *TypeOf_SlowRunTurnL180;
    typedef Anim::tAnimBranchInfo TypeOf_SlowRunTurnL180BranchInfo;
    typedef float TypeOf_SlowRunTurnL180OutTimeOffset;
    typedef const char *TypeOf_SlowRunTurnL45;
    typedef Anim::tAnimBranchInfo TypeOf_SlowRunTurnL45BranchInfo;
    typedef float TypeOf_SlowRunTurnL45OutTimeOffset;
    typedef const char *TypeOf_SlowRunTurnL90;
    typedef Anim::tAnimBranchInfo TypeOf_SlowRunTurnL90BranchInfo;
    typedef float TypeOf_SlowRunTurnL90OutTimeOffset;
    typedef const char *TypeOf_SlowRunTurnR135;
    typedef Anim::tAnimBranchInfo TypeOf_SlowRunTurnR135BranchInfo;
    typedef float TypeOf_SlowRunTurnR135OutTimeOffset;
    typedef const char *TypeOf_SlowRunTurnR180;
    typedef Anim::tAnimBranchInfo TypeOf_SlowRunTurnR180BranchInfo;
    typedef float TypeOf_SlowRunTurnR180OutTimeOffset;
    typedef const char *TypeOf_SlowRunTurnR45;
    typedef Anim::tAnimBranchInfo TypeOf_SlowRunTurnR45BranchInfo;
    typedef float TypeOf_SlowRunTurnR45OutTimeOffset;
    typedef const char *TypeOf_SlowRunTurnR90;
    typedef Anim::tAnimBranchInfo TypeOf_SlowRunTurnR90BranchInfo;
    typedef float TypeOf_SlowRunTurnR90OutTimeOffset;
    typedef Anim::tAnimClipBlock TypeOf_SpectateIdleBlock;
    typedef Anim::tAnimClipBlock TypeOf_SpectateLongCheerBlock;
    typedef Anim::tAnimClipBlock TypeOf_SpectateShortCheerBlock;
    typedef const char *TypeOf_Stand2Walk;
    typedef const char *TypeOf_Stand2WalkL135;
    typedef float TypeOf_Stand2WalkL135OutTimeOffset;
    typedef const char *TypeOf_Stand2WalkL180;
    typedef float TypeOf_Stand2WalkL180OutTimeOffset;
    typedef const char *TypeOf_Stand2WalkL45;
    typedef float TypeOf_Stand2WalkL45OutTimeOffset;
    typedef const char *TypeOf_Stand2WalkL90;
    typedef float TypeOf_Stand2WalkL90OutTimeOffset;
    typedef float TypeOf_Stand2WalkOutTimeOffset;
    typedef const char *TypeOf_Stand2WalkR135;
    typedef float TypeOf_Stand2WalkR135OutTimeOffset;
    typedef const char *TypeOf_Stand2WalkR180;
    typedef float TypeOf_Stand2WalkR180OutTimeOffset;
    typedef const char *TypeOf_Stand2WalkR45;
    typedef float TypeOf_Stand2WalkR45OutTimeOffset;
    typedef const char *TypeOf_Stand2WalkR90;
    typedef float TypeOf_Stand2WalkR90OutTimeOffset;
    typedef const char *TypeOf_StandTurnL135;
    typedef const char *TypeOf_StandTurnL180;
    typedef const char *TypeOf_StandTurnL45;
    typedef const char *TypeOf_StandTurnL90;
    typedef const char *TypeOf_StandTurnR135;
    typedef const char *TypeOf_StandTurnR180;
    typedef const char *TypeOf_StandTurnR45;
    typedef const char *TypeOf_StandTurnR90;
    typedef const char *TypeOf_TakedownCheckLeft;
    typedef const char *TypeOf_TakedownCheckLeftFail;
    typedef const char *TypeOf_TakedownCheckLeftSuccess;
    typedef const char *TypeOf_TakedownCheckRight;
    typedef const char *TypeOf_TakedownCheckRightFail;
    typedef const char *TypeOf_TakedownCheckRightSuccess;
    typedef const char *TypeOf_TakedownDiveFwd;
    typedef const char *TypeOf_TakedownDiveFwdFail;
    typedef const char *TypeOf_TakedownDiveFwdSuccess;
    typedef const char *TypeOf_TakedownFwd;
    typedef const char *TypeOf_TakedownFwdFail;
    typedef const char *TypeOf_TakedownFwdSuccess;
    typedef const char *TypeOf_TakedownLeft;
    typedef const char *TypeOf_TakedownLeftFail;
    typedef const char *TypeOf_TakedownLeftSuccess;
    typedef const char *TypeOf_TakedownRight;
    typedef const char *TypeOf_TakedownRightFail;
    typedef const char *TypeOf_TakedownRightSuccess;
    typedef const char *TypeOf_Taunt;
    typedef bool TypeOf_UseKnockdownHitReactions;
    typedef bool TypeOf_UseLightHitReactions;
    typedef const char *TypeOf_Walk2Stand;
    typedef Anim::tAnimBranchInfo TypeOf_Walk2StandBranchInfo;
    typedef Anim::tAnimTransitionInfo TypeOf_WalkTurnL135Info;
    typedef Anim::tAnimTransitionInfo TypeOf_WalkTurnL180Info;
    typedef Anim::tAnimTransitionInfo TypeOf_WalkTurnL45Info;
    typedef Anim::tAnimTransitionInfo TypeOf_WalkTurnL90Info;
    typedef Anim::tAnimTransitionInfo TypeOf_WalkTurnR135Info;
    typedef Anim::tAnimTransitionInfo TypeOf_WalkTurnR180Info;
    typedef Anim::tAnimTransitionInfo TypeOf_WalkTurnR45Info;
    typedef Anim::tAnimTransitionInfo TypeOf_WalkTurnR90Info;
    typedef const char *TypeOf_WarnForward;
    typedef const char *TypeOf_WarnLeft;
    typedef const char *TypeOf_WarnRight;
    typedef const char *TypeOf_WarnStandFwd;
    typedef const char *TypeOf_WarnStandLeft;
    typedef const char *TypeOf_WarnStandRight;
    typedef float TypeOf_WipeoutAngularCollisionThreshold;
    typedef float TypeOf_WipeoutAttemptRecoveryTime;
    typedef const char *TypeOf_WipeoutBackCrouch;
    typedef const char *TypeOf_WipeoutBackFall;
    typedef const char *TypeOf_WipeoutBackGetUp;
    typedef Sk8::LivingWorld::tRecoveryCollisionIntervals TypeOf_WipeoutBackGetUpCollisionIntervals;
    typedef const char *TypeOf_WipeoutBackGroundCyc;
    typedef float TypeOf_WipeoutBackGroundRestartTime;
    typedef const char *TypeOf_WipeoutFwdCrouch;
    typedef const char *TypeOf_WipeoutFwdFall;
    typedef const char *TypeOf_WipeoutFwdGetUp;
    typedef Sk8::LivingWorld::tRecoveryCollisionIntervals TypeOf_WipeoutFwdGetUpCollisionIntervals;
    typedef const char *TypeOf_WipeoutFwdGroundCyc;
    typedef float TypeOf_WipeoutFwdGroundRestartTime;
    typedef const char *TypeOf_WipeoutLeftCrouch;
    typedef const char *TypeOf_WipeoutLeftFall;
    typedef const char *TypeOf_WipeoutLeftGetUp;
    typedef Sk8::LivingWorld::tRecoveryCollisionIntervals TypeOf_WipeoutLeftGetUpCollisionIntervals;
    typedef const char *TypeOf_WipeoutLeftGroundCyc;
    typedef float TypeOf_WipeoutLeftGroundRestartTime;
    typedef float TypeOf_WipeoutLinearCollisionThreshold;
    typedef const char *TypeOf_WipeoutRightCrouch;
    typedef const char *TypeOf_WipeoutRightFall;
    typedef const char *TypeOf_WipeoutRightGetUp;
    typedef Sk8::LivingWorld::tRecoveryCollisionIntervals TypeOf_WipeoutRightGetUpCollisionIntervals;
    typedef const char *TypeOf_WipeoutRightGroundCyc;
    typedef float TypeOf_WipeoutRightGroundRestartTime;

public:
    // 0x82B202A8
    static unsigned __int64 ClassKey()
    {
        return 0x53E332F67B8124B2ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    livingworld_entity_animation(unsigned __int64, unsigned int);

    // 0x82AC71A0
    livingworld_entity_animation(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    livingworld_entity_animation(const Attrib::Instance &);

    livingworld_entity_animation(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82AC71E0
    ~livingworld_entity_animation()
    {
    }

    // 0x82B26F98
    unsigned __int64 GetClass() const
    {
        return ClassKey();
    }

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82B866D8
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    // 0x82AC71E8
    void Change(const Attrib::RefSpec &refSpec)
    {
        Attrib::Instance::Change(refSpec);
    }

    // 0x82B76FA0
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const livingworld_entity_animation &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_entity_animation &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_entity_animation &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    const char *const &Alert(unsigned int) const;

    bool Alert(const char *&, unsigned int) const;

    bool Alert(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_Alert() const;

    bool Set_Alert(const char *const &, unsigned int);

    const bool &AllowRun() const;

    bool AllowRun(bool &) const;

    bool AllowRun(Attrib::TAttrib<bool> &) const;

    bool Set_AllowRun(const bool &);

    const char *const &Ambient(unsigned int) const;

    bool Ambient(const char *&, unsigned int) const;

    bool Ambient(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_Ambient() const;

    bool Set_Ambient(const char *const &, unsigned int);

    const char *const &AvoidBackDefault() const;

    bool AvoidBackDefault(const char *&) const;

    bool AvoidBackDefault(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidBackDefault(const char *const &);

    const char *const &AvoidBackFromRun() const;

    bool AvoidBackFromRun(const char *&) const;

    bool AvoidBackFromRun(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidBackFromRun(const char *const &);

    const char *const &AvoidBackFromStand() const;

    bool AvoidBackFromStand(const char *&) const;

    bool AvoidBackFromStand(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidBackFromStand(const char *const &);

    const char *const &AvoidForwardDefault() const;

    bool AvoidForwardDefault(const char *&) const;

    bool AvoidForwardDefault(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidForwardDefault(const char *const &);

    const char *const &AvoidForwardFromRun() const;

    bool AvoidForwardFromRun(const char *&) const;

    bool AvoidForwardFromRun(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidForwardFromRun(const char *const &);

    const char *const &AvoidForwardFromStand() const;

    bool AvoidForwardFromStand(const char *&) const;

    bool AvoidForwardFromStand(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidForwardFromStand(const char *const &);

    const char *const &AvoidLeftDefault() const;

    bool AvoidLeftDefault(const char *&) const;

    bool AvoidLeftDefault(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidLeftDefault(const char *const &);

    const char *const &AvoidLeftFromRun() const;

    bool AvoidLeftFromRun(const char *&) const;

    bool AvoidLeftFromRun(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidLeftFromRun(const char *const &);

    const char *const &AvoidLeftFromStand() const;

    bool AvoidLeftFromStand(const char *&) const;

    bool AvoidLeftFromStand(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidLeftFromStand(const char *const &);

    const char *const &AvoidRightDefault() const;

    bool AvoidRightDefault(const char *&) const;

    bool AvoidRightDefault(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidRightDefault(const char *const &);

    const char *const &AvoidRightFromRun() const;

    bool AvoidRightFromRun(const char *&) const;

    bool AvoidRightFromRun(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidRightFromRun(const char *const &);

    const char *const &AvoidRightFromStand() const;

    bool AvoidRightFromStand(const char *&) const;

    bool AvoidRightFromStand(Attrib::TAttrib<char const *> &) const;

    bool Set_AvoidRightFromStand(const char *const &);

    const Anim::tAnimBranchInfo &BriskWalkBranchInfo() const;

    bool BriskWalkBranchInfo(Anim::tAnimBranchInfo &) const;

    bool BriskWalkBranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_BriskWalkBranchInfo(const Anim::tAnimBranchInfo &);

    const Anim::tAnimBranchInfo &ChaseTiredBranchInfo() const;

    bool ChaseTiredBranchInfo(Anim::tAnimBranchInfo &) const;

    bool ChaseTiredBranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_ChaseTiredBranchInfo(const Anim::tAnimBranchInfo &);

    const char *const &ChaseTiredCyc() const;

    bool ChaseTiredCyc(const char *&) const;

    bool ChaseTiredCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_ChaseTiredCyc(const char *const &);

    const char *const &ChaseTiredInto() const;

    bool ChaseTiredInto(const char *&) const;

    bool ChaseTiredInto(Attrib::TAttrib<char const *> &) const;

    bool Set_ChaseTiredInto(const char *const &);

    const char *const &ChaseTiredOut() const;

    bool ChaseTiredOut(const char *&) const;

    bool ChaseTiredOut(Attrib::TAttrib<char const *> &) const;

    bool Set_ChaseTiredOut(const char *const &);

    const char *const &CollisionBackStanding() const;

    bool CollisionBackStanding(const char *&) const;

    bool CollisionBackStanding(Attrib::TAttrib<char const *> &) const;

    bool Set_CollisionBackStanding(const char *const &);

    const char *const &CollisionFwdStanding() const;

    bool CollisionFwdStanding(const char *&) const;

    bool CollisionFwdStanding(Attrib::TAttrib<char const *> &) const;

    bool Set_CollisionFwdStanding(const char *const &);

    // 0x82B742A0
    const float &CollisionKnockdownOffset() const
    {
        const TypeOf_CollisionKnockdownOffset *value = static_cast<const TypeOf_CollisionKnockdownOffset *>(GetAttributePointer(0xA062915263CE2BECull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_CollisionKnockdownOffset *>(Attrib::DefaultDataArea(sizeof(TypeOf_CollisionKnockdownOffset)));
    }

    bool CollisionKnockdownOffset(float &) const;

    bool CollisionKnockdownOffset(Attrib::TAttrib<float> &) const;

    bool Set_CollisionKnockdownOffset(const float &);

    const char *const &CollisionLeftStanding() const;

    bool CollisionLeftStanding(const char *&) const;

    bool CollisionLeftStanding(Attrib::TAttrib<char const *> &) const;

    bool Set_CollisionLeftStanding(const char *const &);

    const char *const &CollisionRightStanding() const;

    bool CollisionRightStanding(const char *&) const;

    bool CollisionRightStanding(Attrib::TAttrib<char const *> &) const;

    bool Set_CollisionRightStanding(const char *const &);

    const char *const &ConverseCellRightCyc() const;

    bool ConverseCellRightCyc(const char *&) const;

    bool ConverseCellRightCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_ConverseCellRightCyc(const char *const &);

    const char *const &ConverseCellRightInto() const;

    bool ConverseCellRightInto(const char *&) const;

    bool ConverseCellRightInto(Attrib::TAttrib<char const *> &) const;

    bool Set_ConverseCellRightInto(const char *const &);

    const char *const &ConverseCellRightOut() const;

    bool ConverseCellRightOut(const char *&) const;

    bool ConverseCellRightOut(Attrib::TAttrib<char const *> &) const;

    bool Set_ConverseCellRightOut(const char *const &);

    const Anim::tAnimClipBlock &ConverseNegitiveBlock(unsigned int) const;

    bool ConverseNegitiveBlock(Anim::tAnimClipBlock &, unsigned int) const;

    bool ConverseNegitiveBlock(Attrib::TAttrib<Anim::tAnimClipBlock> &) const;

    unsigned int Num_ConverseNegitiveBlock() const;

    bool Set_ConverseNegitiveBlock(const Anim::tAnimClipBlock &, unsigned int);

    const Anim::tAnimClipBlock &ConverseNeutralBlock(unsigned int) const;

    bool ConverseNeutralBlock(Anim::tAnimClipBlock &, unsigned int) const;

    bool ConverseNeutralBlock(Attrib::TAttrib<Anim::tAnimClipBlock> &) const;

    unsigned int Num_ConverseNeutralBlock() const;

    bool Set_ConverseNeutralBlock(const Anim::tAnimClipBlock &, unsigned int);

    const Anim::tAnimClipBlock &ConversePositiveBlock(unsigned int) const;

    bool ConversePositiveBlock(Anim::tAnimClipBlock &, unsigned int) const;

    bool ConversePositiveBlock(Attrib::TAttrib<Anim::tAnimClipBlock> &) const;

    unsigned int Num_ConversePositiveBlock() const;

    bool Set_ConversePositiveBlock(const Anim::tAnimClipBlock &, unsigned int);

    const char *const &CrouchCollisionBack() const;

    bool CrouchCollisionBack(const char *&) const;

    bool CrouchCollisionBack(Attrib::TAttrib<char const *> &) const;

    bool Set_CrouchCollisionBack(const char *const &);

    const char *const &CrouchCollisionFwd() const;

    bool CrouchCollisionFwd(const char *&) const;

    bool CrouchCollisionFwd(Attrib::TAttrib<char const *> &) const;

    bool Set_CrouchCollisionFwd(const char *const &);

    const char *const &CrouchCollisionLeft() const;

    bool CrouchCollisionLeft(const char *&) const;

    bool CrouchCollisionLeft(Attrib::TAttrib<char const *> &) const;

    bool Set_CrouchCollisionLeft(const char *const &);

    const char *const &CrouchCollisionRight() const;

    bool CrouchCollisionRight(const char *&) const;

    bool CrouchCollisionRight(Attrib::TAttrib<char const *> &) const;

    bool Set_CrouchCollisionRight(const char *const &);

    // 0x82B202C8
    const Attrib::RefSpec &DebugAnimInfo() const
    {
        const TypeOf_DebugAnimInfo *value = static_cast<const TypeOf_DebugAnimInfo *>(GetAttributePointer(0x5F4530991F700BECull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DebugAnimInfo *>(Attrib::DefaultDataArea(sizeof(TypeOf_DebugAnimInfo)));
    }

    bool DebugAnimInfo(Attrib::RefSpec &) const;

    bool DebugAnimInfo(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_DebugAnimInfo(const Attrib::RefSpec &);

    const char *const &Disappoint() const;

    bool Disappoint(const char *&) const;

    bool Disappoint(Attrib::TAttrib<char const *> &) const;

    bool Set_Disappoint(const char *const &);

    const char *const &FleeFromAlertIdle() const;

    bool FleeFromAlertIdle(const char *&) const;

    bool FleeFromAlertIdle(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeFromAlertIdle(const char *const &);

    const float &FleeSpeedFast() const;

    bool FleeSpeedFast(float &) const;

    bool FleeSpeedFast(Attrib::TAttrib<float> &) const;

    bool Set_FleeSpeedFast(const float &);

    const float &FleeSpeedInitial() const;

    bool FleeSpeedInitial(float &) const;

    bool FleeSpeedInitial(Attrib::TAttrib<float> &) const;

    bool Set_FleeSpeedInitial(const float &);

    const Anim::tAnimBranchInfo &FleeTiredBranchInfo() const;

    bool FleeTiredBranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTiredBranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTiredBranchInfo(const Anim::tAnimBranchInfo &);

    const char *const &FleeTiredCyc() const;

    bool FleeTiredCyc(const char *&) const;

    bool FleeTiredCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTiredCyc(const char *const &);

    const char *const &FleeTiredInto() const;

    bool FleeTiredInto(const char *&) const;

    bool FleeTiredInto(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTiredInto(const char *const &);

    const char *const &FleeTiredOut() const;

    bool FleeTiredOut(const char *&) const;

    bool FleeTiredOut(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTiredOut(const char *const &);

    const char *const &FleeToAlertIdle() const;

    bool FleeToAlertIdle(const char *&) const;

    bool FleeToAlertIdle(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeToAlertIdle(const char *const &);

    const char *const &FleeTurnL135() const;

    bool FleeTurnL135(const char *&) const;

    bool FleeTurnL135(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTurnL135(const char *const &);

    const Anim::tAnimBranchInfo &FleeTurnL135BranchInfo() const;

    bool FleeTurnL135BranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTurnL135BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTurnL135BranchInfo(const Anim::tAnimBranchInfo &);

    const float &FleeTurnL135OutTimeOffset() const;

    bool FleeTurnL135OutTimeOffset(float &) const;

    bool FleeTurnL135OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_FleeTurnL135OutTimeOffset(const float &);

    const char *const &FleeTurnL180() const;

    bool FleeTurnL180(const char *&) const;

    bool FleeTurnL180(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTurnL180(const char *const &);

    const Anim::tAnimBranchInfo &FleeTurnL180BranchInfo() const;

    bool FleeTurnL180BranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTurnL180BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTurnL180BranchInfo(const Anim::tAnimBranchInfo &);

    const float &FleeTurnL180OutTimeOffset() const;

    bool FleeTurnL180OutTimeOffset(float &) const;

    bool FleeTurnL180OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_FleeTurnL180OutTimeOffset(const float &);

    const char *const &FleeTurnL45() const;

    bool FleeTurnL45(const char *&) const;

    bool FleeTurnL45(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTurnL45(const char *const &);

    const Anim::tAnimBranchInfo &FleeTurnL45BranchInfo() const;

    bool FleeTurnL45BranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTurnL45BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTurnL45BranchInfo(const Anim::tAnimBranchInfo &);

    const float &FleeTurnL45OutTimeOffset() const;

    bool FleeTurnL45OutTimeOffset(float &) const;

    bool FleeTurnL45OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_FleeTurnL45OutTimeOffset(const float &);

    const char *const &FleeTurnL90() const;

    bool FleeTurnL90(const char *&) const;

    bool FleeTurnL90(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTurnL90(const char *const &);

    const Anim::tAnimBranchInfo &FleeTurnL90BranchInfo() const;

    bool FleeTurnL90BranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTurnL90BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTurnL90BranchInfo(const Anim::tAnimBranchInfo &);

    const float &FleeTurnL90OutTimeOffset() const;

    bool FleeTurnL90OutTimeOffset(float &) const;

    bool FleeTurnL90OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_FleeTurnL90OutTimeOffset(const float &);

    const char *const &FleeTurnR135() const;

    bool FleeTurnR135(const char *&) const;

    bool FleeTurnR135(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTurnR135(const char *const &);

    const Anim::tAnimBranchInfo &FleeTurnR135BranchInfo() const;

    bool FleeTurnR135BranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTurnR135BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTurnR135BranchInfo(const Anim::tAnimBranchInfo &);

    const float &FleeTurnR135OutTimeOffset() const;

    bool FleeTurnR135OutTimeOffset(float &) const;

    bool FleeTurnR135OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_FleeTurnR135OutTimeOffset(const float &);

    const char *const &FleeTurnR180() const;

    bool FleeTurnR180(const char *&) const;

    bool FleeTurnR180(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTurnR180(const char *const &);

    const Anim::tAnimBranchInfo &FleeTurnR180BranchInfo() const;

    bool FleeTurnR180BranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTurnR180BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTurnR180BranchInfo(const Anim::tAnimBranchInfo &);

    const float &FleeTurnR180OutTimeOffset() const;

    bool FleeTurnR180OutTimeOffset(float &) const;

    bool FleeTurnR180OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_FleeTurnR180OutTimeOffset(const float &);

    const char *const &FleeTurnR45() const;

    bool FleeTurnR45(const char *&) const;

    bool FleeTurnR45(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTurnR45(const char *const &);

    const Anim::tAnimBranchInfo &FleeTurnR45BranchInfo() const;

    bool FleeTurnR45BranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTurnR45BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTurnR45BranchInfo(const Anim::tAnimBranchInfo &);

    const float &FleeTurnR45OutTimeOffset() const;

    bool FleeTurnR45OutTimeOffset(float &) const;

    bool FleeTurnR45OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_FleeTurnR45OutTimeOffset(const float &);

    const char *const &FleeTurnR90() const;

    bool FleeTurnR90(const char *&) const;

    bool FleeTurnR90(Attrib::TAttrib<char const *> &) const;

    bool Set_FleeTurnR90(const char *const &);

    const Anim::tAnimBranchInfo &FleeTurnR90BranchInfo() const;

    bool FleeTurnR90BranchInfo(Anim::tAnimBranchInfo &) const;

    bool FleeTurnR90BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_FleeTurnR90BranchInfo(const Anim::tAnimBranchInfo &);

    const float &FleeTurnR90OutTimeOffset() const;

    bool FleeTurnR90OutTimeOffset(float &) const;

    bool FleeTurnR90OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_FleeTurnR90OutTimeOffset(const float &);

    const char *const &FwdBriskWalkCyc() const;

    bool FwdBriskWalkCyc(const char *&) const;

    bool FwdBriskWalkCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_FwdBriskWalkCyc(const char *const &);

    const char *const &FwdFleeCyc() const;

    bool FwdFleeCyc(const char *&) const;

    bool FwdFleeCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_FwdFleeCyc(const char *const &);

    const char *const &FwdRunCyc() const;

    bool FwdRunCyc(const char *&) const;

    bool FwdRunCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_FwdRunCyc(const char *const &);

    const char *const &FwdRunFastCyc() const;

    bool FwdRunFastCyc(const char *&) const;

    bool FwdRunFastCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_FwdRunFastCyc(const char *const &);

    const char *const &FwdRunMedCyc() const;

    bool FwdRunMedCyc(const char *&) const;

    bool FwdRunMedCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_FwdRunMedCyc(const char *const &);

    const char *const &FwdRunSlowCyc() const;

    bool FwdRunSlowCyc(const char *&) const;

    bool FwdRunSlowCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_FwdRunSlowCyc(const char *const &);

    const char *const &FwdWalkCyc() const;

    bool FwdWalkCyc(const char *&) const;

    bool FwdWalkCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_FwdWalkCyc(const char *const &);

    const char *const &GreetNegitive(unsigned int) const;

    bool GreetNegitive(const char *&, unsigned int) const;

    bool GreetNegitive(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_GreetNegitive() const;

    bool Set_GreetNegitive(const char *const &, unsigned int);

    const char *const &GreetNeutral(unsigned int) const;

    bool GreetNeutral(const char *&, unsigned int) const;

    bool GreetNeutral(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_GreetNeutral() const;

    bool Set_GreetNeutral(const char *const &, unsigned int);

    const char *const &GreetPositive(unsigned int) const;

    bool GreetPositive(const char *&, unsigned int) const;

    bool GreetPositive(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_GreetPositive() const;

    bool Set_GreetPositive(const char *const &, unsigned int);

    const char *const &IdleBasicCyc(unsigned int) const;

    bool IdleBasicCyc(const char *&, unsigned int) const;

    bool IdleBasicCyc(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_IdleBasicCyc() const;

    bool Set_IdleBasicCyc(const char *const &, unsigned int);

    const char *const &IdleListenCyc() const;

    bool IdleListenCyc(const char *&) const;

    bool IdleListenCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_IdleListenCyc(const char *const &);

    const char *const &IdleLookCyc() const;

    bool IdleLookCyc(const char *&) const;

    bool IdleLookCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_IdleLookCyc(const char *const &);

    const float &LightCollisionThreshold() const;

    bool LightCollisionThreshold(float &) const;

    bool LightCollisionThreshold(Attrib::TAttrib<float> &) const;

    bool Set_LightCollisionThreshold(const float &);

    const char *const &LightHitLeftBackChannel() const;

    bool LightHitLeftBackChannel(const char *&) const;

    bool LightHitLeftBackChannel(Attrib::TAttrib<char const *> &) const;

    bool Set_LightHitLeftBackChannel(const char *const &);

    const char *const &LightHitLeftChannel(unsigned int) const;

    bool LightHitLeftChannel(const char *&, unsigned int) const;

    bool LightHitLeftChannel(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_LightHitLeftChannel() const;

    bool Set_LightHitLeftChannel(const char *const &, unsigned int);

    const char *const &LightHitRightBackChannel() const;

    bool LightHitRightBackChannel(const char *&) const;

    bool LightHitRightBackChannel(Attrib::TAttrib<char const *> &) const;

    bool Set_LightHitRightBackChannel(const char *const &);

    const char *const &LightHitRightChannel(unsigned int) const;

    bool LightHitRightChannel(const char *&, unsigned int) const;

    bool LightHitRightChannel(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_LightHitRightChannel() const;

    bool Set_LightHitRightChannel(const char *const &, unsigned int);

    // 0x82B73448
    const Sk8::LivingWorld::tLocomotionSpeedIntentMapping &LocomotionStates(unsigned int index) const
    {
        const TypeOf_LocomotionStates *value = static_cast<const TypeOf_LocomotionStates *>(GetAttributePointer(0x9C9A4F2CB1CC45DEull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LocomotionStates *>(Attrib::DefaultDataArea(sizeof(TypeOf_LocomotionStates)));
    }

    bool LocomotionStates(Sk8::LivingWorld::tLocomotionSpeedIntentMapping &, unsigned int) const;

    bool LocomotionStates(Attrib::TAttrib<Sk8::LivingWorld::tLocomotionSpeedIntentMapping> &) const;

    // 0x82B734A8
    unsigned int Num_LocomotionStates() const
    {
        return Get(0x9C9A4F2CB1CC45DEull).GetLength();
    }

    bool Set_LocomotionStates(const Sk8::LivingWorld::tLocomotionSpeedIntentMapping &, unsigned int);

    // 0x82B20328
    const char *const &MotionGraphFile() const
    {
        const TypeOf_MotionGraphFile *value = static_cast<const TypeOf_MotionGraphFile *>(GetAttributePointer(0x2DD939585B3E7B42ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MotionGraphFile *>(Attrib::DefaultDataArea(sizeof(TypeOf_MotionGraphFile)));
    }

    bool MotionGraphFile(const char *&) const;

    bool MotionGraphFile(Attrib::TAttrib<char const *> &) const;

    bool Set_MotionGraphFile(const char *const &);

    const char *const &PlayerRecNeg(unsigned int) const;

    bool PlayerRecNeg(const char *&, unsigned int) const;

    bool PlayerRecNeg(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_PlayerRecNeg() const;

    bool Set_PlayerRecNeg(const char *const &, unsigned int);

    const char *const &PlayerRecPos(unsigned int) const;

    bool PlayerRecPos(const char *&, unsigned int) const;

    bool PlayerRecPos(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_PlayerRecPos() const;

    bool Set_PlayerRecPos(const char *const &, unsigned int);

    const char *const &RunTurnL135() const;

    bool RunTurnL135(const char *&) const;

    bool RunTurnL135(Attrib::TAttrib<char const *> &) const;

    bool Set_RunTurnL135(const char *const &);

    const Anim::tAnimBranchInfo &RunTurnL135BranchInfo() const;

    bool RunTurnL135BranchInfo(Anim::tAnimBranchInfo &) const;

    bool RunTurnL135BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_RunTurnL135BranchInfo(const Anim::tAnimBranchInfo &);

    const float &RunTurnL135OutTimeOffset() const;

    bool RunTurnL135OutTimeOffset(float &) const;

    bool RunTurnL135OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_RunTurnL135OutTimeOffset(const float &);

    const char *const &RunTurnL180() const;

    bool RunTurnL180(const char *&) const;

    bool RunTurnL180(Attrib::TAttrib<char const *> &) const;

    bool Set_RunTurnL180(const char *const &);

    const Anim::tAnimBranchInfo &RunTurnL180BranchInfo() const;

    bool RunTurnL180BranchInfo(Anim::tAnimBranchInfo &) const;

    bool RunTurnL180BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_RunTurnL180BranchInfo(const Anim::tAnimBranchInfo &);

    const float &RunTurnL180OutTimeOffset() const;

    bool RunTurnL180OutTimeOffset(float &) const;

    bool RunTurnL180OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_RunTurnL180OutTimeOffset(const float &);

    const char *const &RunTurnL45() const;

    bool RunTurnL45(const char *&) const;

    bool RunTurnL45(Attrib::TAttrib<char const *> &) const;

    bool Set_RunTurnL45(const char *const &);

    const Anim::tAnimBranchInfo &RunTurnL45BranchInfo() const;

    bool RunTurnL45BranchInfo(Anim::tAnimBranchInfo &) const;

    bool RunTurnL45BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_RunTurnL45BranchInfo(const Anim::tAnimBranchInfo &);

    const float &RunTurnL45OutTimeOffset() const;

    bool RunTurnL45OutTimeOffset(float &) const;

    bool RunTurnL45OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_RunTurnL45OutTimeOffset(const float &);

    const char *const &RunTurnL90() const;

    bool RunTurnL90(const char *&) const;

    bool RunTurnL90(Attrib::TAttrib<char const *> &) const;

    bool Set_RunTurnL90(const char *const &);

    const Anim::tAnimBranchInfo &RunTurnL90BranchInfo() const;

    bool RunTurnL90BranchInfo(Anim::tAnimBranchInfo &) const;

    bool RunTurnL90BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_RunTurnL90BranchInfo(const Anim::tAnimBranchInfo &);

    const float &RunTurnL90OutTimeOffset() const;

    bool RunTurnL90OutTimeOffset(float &) const;

    bool RunTurnL90OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_RunTurnL90OutTimeOffset(const float &);

    const char *const &RunTurnR135() const;

    bool RunTurnR135(const char *&) const;

    bool RunTurnR135(Attrib::TAttrib<char const *> &) const;

    bool Set_RunTurnR135(const char *const &);

    const Anim::tAnimBranchInfo &RunTurnR135BranchInfo() const;

    bool RunTurnR135BranchInfo(Anim::tAnimBranchInfo &) const;

    bool RunTurnR135BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_RunTurnR135BranchInfo(const Anim::tAnimBranchInfo &);

    const float &RunTurnR135OutTimeOffset() const;

    bool RunTurnR135OutTimeOffset(float &) const;

    bool RunTurnR135OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_RunTurnR135OutTimeOffset(const float &);

    const char *const &RunTurnR180() const;

    bool RunTurnR180(const char *&) const;

    bool RunTurnR180(Attrib::TAttrib<char const *> &) const;

    bool Set_RunTurnR180(const char *const &);

    const Anim::tAnimBranchInfo &RunTurnR180BranchInfo() const;

    bool RunTurnR180BranchInfo(Anim::tAnimBranchInfo &) const;

    bool RunTurnR180BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_RunTurnR180BranchInfo(const Anim::tAnimBranchInfo &);

    const float &RunTurnR180OutTimeOffset() const;

    bool RunTurnR180OutTimeOffset(float &) const;

    bool RunTurnR180OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_RunTurnR180OutTimeOffset(const float &);

    const char *const &RunTurnR45() const;

    bool RunTurnR45(const char *&) const;

    bool RunTurnR45(Attrib::TAttrib<char const *> &) const;

    bool Set_RunTurnR45(const char *const &);

    const Anim::tAnimBranchInfo &RunTurnR45BranchInfo() const;

    bool RunTurnR45BranchInfo(Anim::tAnimBranchInfo &) const;

    bool RunTurnR45BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_RunTurnR45BranchInfo(const Anim::tAnimBranchInfo &);

    const float &RunTurnR45OutTimeOffset() const;

    bool RunTurnR45OutTimeOffset(float &) const;

    bool RunTurnR45OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_RunTurnR45OutTimeOffset(const float &);

    const char *const &RunTurnR90() const;

    bool RunTurnR90(const char *&) const;

    bool RunTurnR90(Attrib::TAttrib<char const *> &) const;

    bool Set_RunTurnR90(const char *const &);

    const Anim::tAnimBranchInfo &RunTurnR90BranchInfo() const;

    bool RunTurnR90BranchInfo(Anim::tAnimBranchInfo &) const;

    bool RunTurnR90BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_RunTurnR90BranchInfo(const Anim::tAnimBranchInfo &);

    const float &RunTurnR90OutTimeOffset() const;

    bool RunTurnR90OutTimeOffset(float &) const;

    bool RunTurnR90OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_RunTurnR90OutTimeOffset(const float &);

    const char *const &SGAlertFromIdle() const;

    bool SGAlertFromIdle(const char *&) const;

    bool SGAlertFromIdle(Attrib::TAttrib<char const *> &) const;

    bool Set_SGAlertFromIdle(const char *const &);

    const char *const &SGAlertFromWalk() const;

    bool SGAlertFromWalk(const char *&) const;

    bool SGAlertFromWalk(Attrib::TAttrib<char const *> &) const;

    bool Set_SGAlertFromWalk(const char *const &);

    const char *const &SGRadioChannel() const;

    bool SGRadioChannel(const char *&) const;

    bool SGRadioChannel(Attrib::TAttrib<char const *> &) const;

    bool Set_SGRadioChannel(const char *const &);

    const Anim::tAnimBranchInfo &SlowRunTurn135BranchInfo() const;

    bool SlowRunTurn135BranchInfo(Anim::tAnimBranchInfo &) const;

    bool SlowRunTurn135BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_SlowRunTurn135BranchInfo(const Anim::tAnimBranchInfo &);

    const char *const &SlowRunTurnL135() const;

    bool SlowRunTurnL135(const char *&) const;

    bool SlowRunTurnL135(Attrib::TAttrib<char const *> &) const;

    bool Set_SlowRunTurnL135(const char *const &);

    const float &SlowRunTurnL135OutTimeOffset() const;

    bool SlowRunTurnL135OutTimeOffset(float &) const;

    bool SlowRunTurnL135OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_SlowRunTurnL135OutTimeOffset(const float &);

    const char *const &SlowRunTurnL180() const;

    bool SlowRunTurnL180(const char *&) const;

    bool SlowRunTurnL180(Attrib::TAttrib<char const *> &) const;

    bool Set_SlowRunTurnL180(const char *const &);

    const Anim::tAnimBranchInfo &SlowRunTurnL180BranchInfo() const;

    bool SlowRunTurnL180BranchInfo(Anim::tAnimBranchInfo &) const;

    bool SlowRunTurnL180BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_SlowRunTurnL180BranchInfo(const Anim::tAnimBranchInfo &);

    const float &SlowRunTurnL180OutTimeOffset() const;

    bool SlowRunTurnL180OutTimeOffset(float &) const;

    bool SlowRunTurnL180OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_SlowRunTurnL180OutTimeOffset(const float &);

    const char *const &SlowRunTurnL45() const;

    bool SlowRunTurnL45(const char *&) const;

    bool SlowRunTurnL45(Attrib::TAttrib<char const *> &) const;

    bool Set_SlowRunTurnL45(const char *const &);

    const Anim::tAnimBranchInfo &SlowRunTurnL45BranchInfo() const;

    bool SlowRunTurnL45BranchInfo(Anim::tAnimBranchInfo &) const;

    bool SlowRunTurnL45BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_SlowRunTurnL45BranchInfo(const Anim::tAnimBranchInfo &);

    const float &SlowRunTurnL45OutTimeOffset() const;

    bool SlowRunTurnL45OutTimeOffset(float &) const;

    bool SlowRunTurnL45OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_SlowRunTurnL45OutTimeOffset(const float &);

    const char *const &SlowRunTurnL90() const;

    bool SlowRunTurnL90(const char *&) const;

    bool SlowRunTurnL90(Attrib::TAttrib<char const *> &) const;

    bool Set_SlowRunTurnL90(const char *const &);

    const Anim::tAnimBranchInfo &SlowRunTurnL90BranchInfo() const;

    bool SlowRunTurnL90BranchInfo(Anim::tAnimBranchInfo &) const;

    bool SlowRunTurnL90BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_SlowRunTurnL90BranchInfo(const Anim::tAnimBranchInfo &);

    const float &SlowRunTurnL90OutTimeOffset() const;

    bool SlowRunTurnL90OutTimeOffset(float &) const;

    bool SlowRunTurnL90OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_SlowRunTurnL90OutTimeOffset(const float &);

    const char *const &SlowRunTurnR135() const;

    bool SlowRunTurnR135(const char *&) const;

    bool SlowRunTurnR135(Attrib::TAttrib<char const *> &) const;

    bool Set_SlowRunTurnR135(const char *const &);

    const Anim::tAnimBranchInfo &SlowRunTurnR135BranchInfo() const;

    bool SlowRunTurnR135BranchInfo(Anim::tAnimBranchInfo &) const;

    bool SlowRunTurnR135BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_SlowRunTurnR135BranchInfo(const Anim::tAnimBranchInfo &);

    const float &SlowRunTurnR135OutTimeOffset() const;

    bool SlowRunTurnR135OutTimeOffset(float &) const;

    bool SlowRunTurnR135OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_SlowRunTurnR135OutTimeOffset(const float &);

    const char *const &SlowRunTurnR180() const;

    bool SlowRunTurnR180(const char *&) const;

    bool SlowRunTurnR180(Attrib::TAttrib<char const *> &) const;

    bool Set_SlowRunTurnR180(const char *const &);

    const Anim::tAnimBranchInfo &SlowRunTurnR180BranchInfo() const;

    bool SlowRunTurnR180BranchInfo(Anim::tAnimBranchInfo &) const;

    bool SlowRunTurnR180BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_SlowRunTurnR180BranchInfo(const Anim::tAnimBranchInfo &);

    const float &SlowRunTurnR180OutTimeOffset() const;

    bool SlowRunTurnR180OutTimeOffset(float &) const;

    bool SlowRunTurnR180OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_SlowRunTurnR180OutTimeOffset(const float &);

    const char *const &SlowRunTurnR45() const;

    bool SlowRunTurnR45(const char *&) const;

    bool SlowRunTurnR45(Attrib::TAttrib<char const *> &) const;

    bool Set_SlowRunTurnR45(const char *const &);

    const Anim::tAnimBranchInfo &SlowRunTurnR45BranchInfo() const;

    bool SlowRunTurnR45BranchInfo(Anim::tAnimBranchInfo &) const;

    bool SlowRunTurnR45BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_SlowRunTurnR45BranchInfo(const Anim::tAnimBranchInfo &);

    const float &SlowRunTurnR45OutTimeOffset() const;

    bool SlowRunTurnR45OutTimeOffset(float &) const;

    bool SlowRunTurnR45OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_SlowRunTurnR45OutTimeOffset(const float &);

    const char *const &SlowRunTurnR90() const;

    bool SlowRunTurnR90(const char *&) const;

    bool SlowRunTurnR90(Attrib::TAttrib<char const *> &) const;

    bool Set_SlowRunTurnR90(const char *const &);

    const Anim::tAnimBranchInfo &SlowRunTurnR90BranchInfo() const;

    bool SlowRunTurnR90BranchInfo(Anim::tAnimBranchInfo &) const;

    bool SlowRunTurnR90BranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_SlowRunTurnR90BranchInfo(const Anim::tAnimBranchInfo &);

    const float &SlowRunTurnR90OutTimeOffset() const;

    bool SlowRunTurnR90OutTimeOffset(float &) const;

    bool SlowRunTurnR90OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_SlowRunTurnR90OutTimeOffset(const float &);

    const Anim::tAnimClipBlock &SpectateIdleBlock(unsigned int) const;

    bool SpectateIdleBlock(Anim::tAnimClipBlock &, unsigned int) const;

    bool SpectateIdleBlock(Attrib::TAttrib<Anim::tAnimClipBlock> &) const;

    unsigned int Num_SpectateIdleBlock() const;

    bool Set_SpectateIdleBlock(const Anim::tAnimClipBlock &, unsigned int);

    const Anim::tAnimClipBlock &SpectateLongCheerBlock(unsigned int) const;

    bool SpectateLongCheerBlock(Anim::tAnimClipBlock &, unsigned int) const;

    bool SpectateLongCheerBlock(Attrib::TAttrib<Anim::tAnimClipBlock> &) const;

    unsigned int Num_SpectateLongCheerBlock() const;

    bool Set_SpectateLongCheerBlock(const Anim::tAnimClipBlock &, unsigned int);

    const Anim::tAnimClipBlock &SpectateShortCheerBlock(unsigned int) const;

    bool SpectateShortCheerBlock(Anim::tAnimClipBlock &, unsigned int) const;

    bool SpectateShortCheerBlock(Attrib::TAttrib<Anim::tAnimClipBlock> &) const;

    unsigned int Num_SpectateShortCheerBlock() const;

    bool Set_SpectateShortCheerBlock(const Anim::tAnimClipBlock &, unsigned int);

    const char *const &Stand2Walk() const;

    bool Stand2Walk(const char *&) const;

    bool Stand2Walk(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2Walk(const char *const &);

    const char *const &Stand2WalkL135() const;

    bool Stand2WalkL135(const char *&) const;

    bool Stand2WalkL135(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2WalkL135(const char *const &);

    const float &Stand2WalkL135OutTimeOffset() const;

    bool Stand2WalkL135OutTimeOffset(float &) const;

    bool Stand2WalkL135OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkL135OutTimeOffset(const float &);

    const char *const &Stand2WalkL180() const;

    bool Stand2WalkL180(const char *&) const;

    bool Stand2WalkL180(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2WalkL180(const char *const &);

    const float &Stand2WalkL180OutTimeOffset() const;

    bool Stand2WalkL180OutTimeOffset(float &) const;

    bool Stand2WalkL180OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkL180OutTimeOffset(const float &);

    const char *const &Stand2WalkL45() const;

    bool Stand2WalkL45(const char *&) const;

    bool Stand2WalkL45(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2WalkL45(const char *const &);

    const float &Stand2WalkL45OutTimeOffset() const;

    bool Stand2WalkL45OutTimeOffset(float &) const;

    bool Stand2WalkL45OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkL45OutTimeOffset(const float &);

    const char *const &Stand2WalkL90() const;

    bool Stand2WalkL90(const char *&) const;

    bool Stand2WalkL90(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2WalkL90(const char *const &);

    const float &Stand2WalkL90OutTimeOffset() const;

    bool Stand2WalkL90OutTimeOffset(float &) const;

    bool Stand2WalkL90OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkL90OutTimeOffset(const float &);

    const float &Stand2WalkOutTimeOffset() const;

    bool Stand2WalkOutTimeOffset(float &) const;

    bool Stand2WalkOutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkOutTimeOffset(const float &);

    const char *const &Stand2WalkR135() const;

    bool Stand2WalkR135(const char *&) const;

    bool Stand2WalkR135(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2WalkR135(const char *const &);

    const float &Stand2WalkR135OutTimeOffset() const;

    bool Stand2WalkR135OutTimeOffset(float &) const;

    bool Stand2WalkR135OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkR135OutTimeOffset(const float &);

    const char *const &Stand2WalkR180() const;

    bool Stand2WalkR180(const char *&) const;

    bool Stand2WalkR180(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2WalkR180(const char *const &);

    const float &Stand2WalkR180OutTimeOffset() const;

    bool Stand2WalkR180OutTimeOffset(float &) const;

    bool Stand2WalkR180OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkR180OutTimeOffset(const float &);

    const char *const &Stand2WalkR45() const;

    bool Stand2WalkR45(const char *&) const;

    bool Stand2WalkR45(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2WalkR45(const char *const &);

    const float &Stand2WalkR45OutTimeOffset() const;

    bool Stand2WalkR45OutTimeOffset(float &) const;

    bool Stand2WalkR45OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkR45OutTimeOffset(const float &);

    const char *const &Stand2WalkR90() const;

    bool Stand2WalkR90(const char *&) const;

    bool Stand2WalkR90(Attrib::TAttrib<char const *> &) const;

    bool Set_Stand2WalkR90(const char *const &);

    const float &Stand2WalkR90OutTimeOffset() const;

    bool Stand2WalkR90OutTimeOffset(float &) const;

    bool Stand2WalkR90OutTimeOffset(Attrib::TAttrib<float> &) const;

    bool Set_Stand2WalkR90OutTimeOffset(const float &);

    const char *const &StandTurnL135() const;

    bool StandTurnL135(const char *&) const;

    bool StandTurnL135(Attrib::TAttrib<char const *> &) const;

    bool Set_StandTurnL135(const char *const &);

    const char *const &StandTurnL180() const;

    bool StandTurnL180(const char *&) const;

    bool StandTurnL180(Attrib::TAttrib<char const *> &) const;

    bool Set_StandTurnL180(const char *const &);

    const char *const &StandTurnL45() const;

    bool StandTurnL45(const char *&) const;

    bool StandTurnL45(Attrib::TAttrib<char const *> &) const;

    bool Set_StandTurnL45(const char *const &);

    const char *const &StandTurnL90() const;

    bool StandTurnL90(const char *&) const;

    bool StandTurnL90(Attrib::TAttrib<char const *> &) const;

    bool Set_StandTurnL90(const char *const &);

    const char *const &StandTurnR135() const;

    bool StandTurnR135(const char *&) const;

    bool StandTurnR135(Attrib::TAttrib<char const *> &) const;

    bool Set_StandTurnR135(const char *const &);

    const char *const &StandTurnR180() const;

    bool StandTurnR180(const char *&) const;

    bool StandTurnR180(Attrib::TAttrib<char const *> &) const;

    bool Set_StandTurnR180(const char *const &);

    const char *const &StandTurnR45() const;

    bool StandTurnR45(const char *&) const;

    bool StandTurnR45(Attrib::TAttrib<char const *> &) const;

    bool Set_StandTurnR45(const char *const &);

    const char *const &StandTurnR90() const;

    bool StandTurnR90(const char *&) const;

    bool StandTurnR90(Attrib::TAttrib<char const *> &) const;

    bool Set_StandTurnR90(const char *const &);

    const char *const &TakedownCheckLeft() const;

    bool TakedownCheckLeft(const char *&) const;

    bool TakedownCheckLeft(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownCheckLeft(const char *const &);

    const char *const &TakedownCheckLeftFail() const;

    bool TakedownCheckLeftFail(const char *&) const;

    bool TakedownCheckLeftFail(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownCheckLeftFail(const char *const &);

    const char *const &TakedownCheckLeftSuccess() const;

    bool TakedownCheckLeftSuccess(const char *&) const;

    bool TakedownCheckLeftSuccess(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownCheckLeftSuccess(const char *const &);

    const char *const &TakedownCheckRight() const;

    bool TakedownCheckRight(const char *&) const;

    bool TakedownCheckRight(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownCheckRight(const char *const &);

    const char *const &TakedownCheckRightFail() const;

    bool TakedownCheckRightFail(const char *&) const;

    bool TakedownCheckRightFail(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownCheckRightFail(const char *const &);

    const char *const &TakedownCheckRightSuccess() const;

    bool TakedownCheckRightSuccess(const char *&) const;

    bool TakedownCheckRightSuccess(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownCheckRightSuccess(const char *const &);

    const char *const &TakedownDiveFwd() const;

    bool TakedownDiveFwd(const char *&) const;

    bool TakedownDiveFwd(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownDiveFwd(const char *const &);

    const char *const &TakedownDiveFwdFail() const;

    bool TakedownDiveFwdFail(const char *&) const;

    bool TakedownDiveFwdFail(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownDiveFwdFail(const char *const &);

    const char *const &TakedownDiveFwdSuccess() const;

    bool TakedownDiveFwdSuccess(const char *&) const;

    bool TakedownDiveFwdSuccess(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownDiveFwdSuccess(const char *const &);

    const char *const &TakedownFwd() const;

    bool TakedownFwd(const char *&) const;

    bool TakedownFwd(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownFwd(const char *const &);

    const char *const &TakedownFwdFail() const;

    bool TakedownFwdFail(const char *&) const;

    bool TakedownFwdFail(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownFwdFail(const char *const &);

    const char *const &TakedownFwdSuccess() const;

    bool TakedownFwdSuccess(const char *&) const;

    bool TakedownFwdSuccess(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownFwdSuccess(const char *const &);

    const char *const &TakedownLeft() const;

    bool TakedownLeft(const char *&) const;

    bool TakedownLeft(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownLeft(const char *const &);

    const char *const &TakedownLeftFail() const;

    bool TakedownLeftFail(const char *&) const;

    bool TakedownLeftFail(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownLeftFail(const char *const &);

    const char *const &TakedownLeftSuccess() const;

    bool TakedownLeftSuccess(const char *&) const;

    bool TakedownLeftSuccess(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownLeftSuccess(const char *const &);

    const char *const &TakedownRight() const;

    bool TakedownRight(const char *&) const;

    bool TakedownRight(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownRight(const char *const &);

    const char *const &TakedownRightFail() const;

    bool TakedownRightFail(const char *&) const;

    bool TakedownRightFail(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownRightFail(const char *const &);

    const char *const &TakedownRightSuccess() const;

    bool TakedownRightSuccess(const char *&) const;

    bool TakedownRightSuccess(Attrib::TAttrib<char const *> &) const;

    bool Set_TakedownRightSuccess(const char *const &);

    const char *const &Taunt() const;

    bool Taunt(const char *&) const;

    bool Taunt(Attrib::TAttrib<char const *> &) const;

    bool Set_Taunt(const char *const &);

    // 0x82B20388
    const bool &UseKnockdownHitReactions() const
    {
        const TypeOf_UseKnockdownHitReactions *value = static_cast<const TypeOf_UseKnockdownHitReactions *>(GetAttributePointer(0x5B92564B352A9FAAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UseKnockdownHitReactions *>(Attrib::DefaultDataArea(sizeof(TypeOf_UseKnockdownHitReactions)));
    }

    bool UseKnockdownHitReactions(bool &) const;

    bool UseKnockdownHitReactions(Attrib::TAttrib<bool> &) const;

    bool Set_UseKnockdownHitReactions(const bool &);

    // 0x82B203E8
    const bool &UseLightHitReactions() const
    {
        const TypeOf_UseLightHitReactions *value = static_cast<const TypeOf_UseLightHitReactions *>(GetAttributePointer(0x6CC7E8F2E8D52BDDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_UseLightHitReactions *>(Attrib::DefaultDataArea(sizeof(TypeOf_UseLightHitReactions)));
    }

    bool UseLightHitReactions(bool &) const;

    bool UseLightHitReactions(Attrib::TAttrib<bool> &) const;

    bool Set_UseLightHitReactions(const bool &);

    const char *const &Walk2Stand() const;

    bool Walk2Stand(const char *&) const;

    bool Walk2Stand(Attrib::TAttrib<char const *> &) const;

    bool Set_Walk2Stand(const char *const &);

    const Anim::tAnimBranchInfo &Walk2StandBranchInfo() const;

    bool Walk2StandBranchInfo(Anim::tAnimBranchInfo &) const;

    bool Walk2StandBranchInfo(Attrib::TAttrib<Anim::tAnimBranchInfo> &) const;

    bool Set_Walk2StandBranchInfo(const Anim::tAnimBranchInfo &);

    const Anim::tAnimTransitionInfo &WalkTurnL135Info() const;

    bool WalkTurnL135Info(Anim::tAnimTransitionInfo &) const;

    bool WalkTurnL135Info(Attrib::TAttrib<Anim::tAnimTransitionInfo> &) const;

    bool Set_WalkTurnL135Info(const Anim::tAnimTransitionInfo &);

    const Anim::tAnimTransitionInfo &WalkTurnL180Info() const;

    bool WalkTurnL180Info(Anim::tAnimTransitionInfo &) const;

    bool WalkTurnL180Info(Attrib::TAttrib<Anim::tAnimTransitionInfo> &) const;

    bool Set_WalkTurnL180Info(const Anim::tAnimTransitionInfo &);

    const Anim::tAnimTransitionInfo &WalkTurnL45Info() const;

    bool WalkTurnL45Info(Anim::tAnimTransitionInfo &) const;

    bool WalkTurnL45Info(Attrib::TAttrib<Anim::tAnimTransitionInfo> &) const;

    bool Set_WalkTurnL45Info(const Anim::tAnimTransitionInfo &);

    const Anim::tAnimTransitionInfo &WalkTurnL90Info() const;

    bool WalkTurnL90Info(Anim::tAnimTransitionInfo &) const;

    bool WalkTurnL90Info(Attrib::TAttrib<Anim::tAnimTransitionInfo> &) const;

    bool Set_WalkTurnL90Info(const Anim::tAnimTransitionInfo &);

    const Anim::tAnimTransitionInfo &WalkTurnR135Info() const;

    bool WalkTurnR135Info(Anim::tAnimTransitionInfo &) const;

    bool WalkTurnR135Info(Attrib::TAttrib<Anim::tAnimTransitionInfo> &) const;

    bool Set_WalkTurnR135Info(const Anim::tAnimTransitionInfo &);

    const Anim::tAnimTransitionInfo &WalkTurnR180Info() const;

    bool WalkTurnR180Info(Anim::tAnimTransitionInfo &) const;

    bool WalkTurnR180Info(Attrib::TAttrib<Anim::tAnimTransitionInfo> &) const;

    bool Set_WalkTurnR180Info(const Anim::tAnimTransitionInfo &);

    const Anim::tAnimTransitionInfo &WalkTurnR45Info() const;

    bool WalkTurnR45Info(Anim::tAnimTransitionInfo &) const;

    bool WalkTurnR45Info(Attrib::TAttrib<Anim::tAnimTransitionInfo> &) const;

    bool Set_WalkTurnR45Info(const Anim::tAnimTransitionInfo &);

    const Anim::tAnimTransitionInfo &WalkTurnR90Info() const;

    bool WalkTurnR90Info(Anim::tAnimTransitionInfo &) const;

    bool WalkTurnR90Info(Attrib::TAttrib<Anim::tAnimTransitionInfo> &) const;

    bool Set_WalkTurnR90Info(const Anim::tAnimTransitionInfo &);

    const char *const &WarnForward(unsigned int) const;

    bool WarnForward(const char *&, unsigned int) const;

    bool WarnForward(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_WarnForward() const;

    bool Set_WarnForward(const char *const &, unsigned int);

    const char *const &WarnLeft(unsigned int) const;

    bool WarnLeft(const char *&, unsigned int) const;

    bool WarnLeft(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_WarnLeft() const;

    bool Set_WarnLeft(const char *const &, unsigned int);

    const char *const &WarnRight(unsigned int) const;

    bool WarnRight(const char *&, unsigned int) const;

    bool WarnRight(Attrib::TAttrib<char const *> &) const;

    unsigned int Num_WarnRight() const;

    bool Set_WarnRight(const char *const &, unsigned int);

    const char *const &WarnStandFwd() const;

    bool WarnStandFwd(const char *&) const;

    bool WarnStandFwd(Attrib::TAttrib<char const *> &) const;

    bool Set_WarnStandFwd(const char *const &);

    const char *const &WarnStandLeft() const;

    bool WarnStandLeft(const char *&) const;

    bool WarnStandLeft(Attrib::TAttrib<char const *> &) const;

    bool Set_WarnStandLeft(const char *const &);

    const char *const &WarnStandRight() const;

    bool WarnStandRight(const char *&) const;

    bool WarnStandRight(Attrib::TAttrib<char const *> &) const;

    bool Set_WarnStandRight(const char *const &);

    // 0x82B20448
    const float &WipeoutAngularCollisionThreshold() const
    {
        const TypeOf_WipeoutAngularCollisionThreshold *value = static_cast<const TypeOf_WipeoutAngularCollisionThreshold *>(GetAttributePointer(0x7C5E39ECE5A5572Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WipeoutAngularCollisionThreshold *>(Attrib::DefaultDataArea(sizeof(TypeOf_WipeoutAngularCollisionThreshold)));
    }

    bool WipeoutAngularCollisionThreshold(float &) const;

    bool WipeoutAngularCollisionThreshold(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutAngularCollisionThreshold(const float &);

    // 0x82B74300
    const float &WipeoutAttemptRecoveryTime() const
    {
        const TypeOf_WipeoutAttemptRecoveryTime *value = static_cast<const TypeOf_WipeoutAttemptRecoveryTime *>(GetAttributePointer(0xAD3C483F0C9DAD67ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WipeoutAttemptRecoveryTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_WipeoutAttemptRecoveryTime)));
    }

    bool WipeoutAttemptRecoveryTime(float &) const;

    bool WipeoutAttemptRecoveryTime(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutAttemptRecoveryTime(const float &);

    const char *const &WipeoutBackCrouch() const;

    bool WipeoutBackCrouch(const char *&) const;

    bool WipeoutBackCrouch(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutBackCrouch(const char *const &);

    const char *const &WipeoutBackFall() const;

    bool WipeoutBackFall(const char *&) const;

    bool WipeoutBackFall(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutBackFall(const char *const &);

    const char *const &WipeoutBackGetUp() const;

    bool WipeoutBackGetUp(const char *&) const;

    bool WipeoutBackGetUp(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutBackGetUp(const char *const &);

    // 0x82B74360
    const Sk8::LivingWorld::tRecoveryCollisionIntervals &WipeoutBackGetUpCollisionIntervals() const
    {
        const TypeOf_WipeoutBackGetUpCollisionIntervals *value = static_cast<const TypeOf_WipeoutBackGetUpCollisionIntervals *>(GetAttributePointer(0x74C0B72217A7704Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WipeoutBackGetUpCollisionIntervals *>(Attrib::DefaultDataArea(sizeof(TypeOf_WipeoutBackGetUpCollisionIntervals)));
    }

    bool WipeoutBackGetUpCollisionIntervals(Sk8::LivingWorld::tRecoveryCollisionIntervals &) const;

    bool WipeoutBackGetUpCollisionIntervals(Attrib::TAttrib<Sk8::LivingWorld::tRecoveryCollisionIntervals> &) const;

    bool Set_WipeoutBackGetUpCollisionIntervals(const Sk8::LivingWorld::tRecoveryCollisionIntervals &);

    const char *const &WipeoutBackGroundCyc() const;

    bool WipeoutBackGroundCyc(const char *&) const;

    bool WipeoutBackGroundCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutBackGroundCyc(const char *const &);

    const float &WipeoutBackGroundRestartTime() const;

    bool WipeoutBackGroundRestartTime(float &) const;

    bool WipeoutBackGroundRestartTime(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutBackGroundRestartTime(const float &);

    const char *const &WipeoutFwdCrouch() const;

    bool WipeoutFwdCrouch(const char *&) const;

    bool WipeoutFwdCrouch(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutFwdCrouch(const char *const &);

    const char *const &WipeoutFwdFall() const;

    bool WipeoutFwdFall(const char *&) const;

    bool WipeoutFwdFall(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutFwdFall(const char *const &);

    const char *const &WipeoutFwdGetUp() const;

    bool WipeoutFwdGetUp(const char *&) const;

    bool WipeoutFwdGetUp(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutFwdGetUp(const char *const &);

    // 0x82B743C0
    const Sk8::LivingWorld::tRecoveryCollisionIntervals &WipeoutFwdGetUpCollisionIntervals() const
    {
        const TypeOf_WipeoutFwdGetUpCollisionIntervals *value = static_cast<const TypeOf_WipeoutFwdGetUpCollisionIntervals *>(GetAttributePointer(0xE37F00409DEAB4D2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WipeoutFwdGetUpCollisionIntervals *>(Attrib::DefaultDataArea(sizeof(TypeOf_WipeoutFwdGetUpCollisionIntervals)));
    }

    bool WipeoutFwdGetUpCollisionIntervals(Sk8::LivingWorld::tRecoveryCollisionIntervals &) const;

    bool WipeoutFwdGetUpCollisionIntervals(Attrib::TAttrib<Sk8::LivingWorld::tRecoveryCollisionIntervals> &) const;

    bool Set_WipeoutFwdGetUpCollisionIntervals(const Sk8::LivingWorld::tRecoveryCollisionIntervals &);

    const char *const &WipeoutFwdGroundCyc() const;

    bool WipeoutFwdGroundCyc(const char *&) const;

    bool WipeoutFwdGroundCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutFwdGroundCyc(const char *const &);

    const float &WipeoutFwdGroundRestartTime() const;

    bool WipeoutFwdGroundRestartTime(float &) const;

    bool WipeoutFwdGroundRestartTime(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutFwdGroundRestartTime(const float &);

    const char *const &WipeoutLeftCrouch() const;

    bool WipeoutLeftCrouch(const char *&) const;

    bool WipeoutLeftCrouch(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutLeftCrouch(const char *const &);

    const char *const &WipeoutLeftFall() const;

    bool WipeoutLeftFall(const char *&) const;

    bool WipeoutLeftFall(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutLeftFall(const char *const &);

    const char *const &WipeoutLeftGetUp() const;

    bool WipeoutLeftGetUp(const char *&) const;

    bool WipeoutLeftGetUp(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutLeftGetUp(const char *const &);

    // 0x82B74420
    const Sk8::LivingWorld::tRecoveryCollisionIntervals &WipeoutLeftGetUpCollisionIntervals() const
    {
        const TypeOf_WipeoutLeftGetUpCollisionIntervals *value = static_cast<const TypeOf_WipeoutLeftGetUpCollisionIntervals *>(GetAttributePointer(0x0162B7A9B0C086EEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WipeoutLeftGetUpCollisionIntervals *>(Attrib::DefaultDataArea(sizeof(TypeOf_WipeoutLeftGetUpCollisionIntervals)));
    }

    bool WipeoutLeftGetUpCollisionIntervals(Sk8::LivingWorld::tRecoveryCollisionIntervals &) const;

    bool WipeoutLeftGetUpCollisionIntervals(Attrib::TAttrib<Sk8::LivingWorld::tRecoveryCollisionIntervals> &) const;

    bool Set_WipeoutLeftGetUpCollisionIntervals(const Sk8::LivingWorld::tRecoveryCollisionIntervals &);

    const char *const &WipeoutLeftGroundCyc() const;

    bool WipeoutLeftGroundCyc(const char *&) const;

    bool WipeoutLeftGroundCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutLeftGroundCyc(const char *const &);

    const float &WipeoutLeftGroundRestartTime() const;

    bool WipeoutLeftGroundRestartTime(float &) const;

    bool WipeoutLeftGroundRestartTime(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutLeftGroundRestartTime(const float &);

    // 0x82B204A8
    const float &WipeoutLinearCollisionThreshold() const
    {
        const TypeOf_WipeoutLinearCollisionThreshold *value = static_cast<const TypeOf_WipeoutLinearCollisionThreshold *>(GetAttributePointer(0x541FFA2E9D81C947ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WipeoutLinearCollisionThreshold *>(Attrib::DefaultDataArea(sizeof(TypeOf_WipeoutLinearCollisionThreshold)));
    }

    bool WipeoutLinearCollisionThreshold(float &) const;

    bool WipeoutLinearCollisionThreshold(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutLinearCollisionThreshold(const float &);

    const char *const &WipeoutRightCrouch() const;

    bool WipeoutRightCrouch(const char *&) const;

    bool WipeoutRightCrouch(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutRightCrouch(const char *const &);

    const char *const &WipeoutRightFall() const;

    bool WipeoutRightFall(const char *&) const;

    bool WipeoutRightFall(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutRightFall(const char *const &);

    const char *const &WipeoutRightGetUp() const;

    bool WipeoutRightGetUp(const char *&) const;

    bool WipeoutRightGetUp(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutRightGetUp(const char *const &);

    // 0x82B74480
    const Sk8::LivingWorld::tRecoveryCollisionIntervals &WipeoutRightGetUpCollisionIntervals() const
    {
        const TypeOf_WipeoutRightGetUpCollisionIntervals *value = static_cast<const TypeOf_WipeoutRightGetUpCollisionIntervals *>(GetAttributePointer(0x1451C31894B0B004ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_WipeoutRightGetUpCollisionIntervals *>(Attrib::DefaultDataArea(sizeof(TypeOf_WipeoutRightGetUpCollisionIntervals)));
    }

    bool WipeoutRightGetUpCollisionIntervals(Sk8::LivingWorld::tRecoveryCollisionIntervals &) const;

    bool WipeoutRightGetUpCollisionIntervals(Attrib::TAttrib<Sk8::LivingWorld::tRecoveryCollisionIntervals> &) const;

    bool Set_WipeoutRightGetUpCollisionIntervals(const Sk8::LivingWorld::tRecoveryCollisionIntervals &);

    const char *const &WipeoutRightGroundCyc() const;

    bool WipeoutRightGroundCyc(const char *&) const;

    bool WipeoutRightGroundCyc(Attrib::TAttrib<char const *> &) const;

    bool Set_WipeoutRightGroundCyc(const char *const &);

    const float &WipeoutRightGroundRestartTime() const;

    bool WipeoutRightGroundRestartTime(float &) const;

    bool WipeoutRightGroundRestartTime(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutRightGroundRestartTime(const float &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_entity_animation &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_entity_animation &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_H
