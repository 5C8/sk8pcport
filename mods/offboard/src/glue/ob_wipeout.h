// glue/ob_wipeout.h - the sk83 view of Skate 1's Wipeout (proxy; see glue/ob_skeleton.h for the rules). The decomp's view
// is src/port/inc/obshared/physics/systems/physicswipeout.h (not included).
//
// sk83 has 33 request slots, Skate 1 23 (mWipeoutRequest[23], kWipeoutNames[23]): sk83's off-board types 23..32 must not
// reach Skate 1's Wipeout. RequestWipeout keeps the sk83 type in the mod's own arrays (mWipeoutRequest[33] / values /
// counter) and registers the MAPPED Skate 1 type on Skate 1's Wipeout (MOD_DESIGN 1.8 "Wipeout types").
#pragma once

namespace Sk8 {
namespace Physics {
class Wipeout;
class TrajectorySelector;
class Reckoning;
}
namespace OB {
namespace Physics {

class Skateboard;
class Skeleton;
class Reckoning;
struct ProcessedPhysIn;

/// The physics_wipeout fields the OffBoard checks read, by the decomp's names (generated/attribsys/classes/
/// physics_wipeout.h of the decomp, names by use). PORT-FIX: Skate 1's physics_wipeout class lacks the sk83 OffBoard
/// fields; they are the mod's ext class offboard_ext_physics_wipeout (vault names, tools/data/vault_spec.py
/// NAMED_BY_USE). The Air* fields are Skate 1's own physics_wipeout fields (same names).
struct WipeoutAttribsOB
{
    float Wipeout_OffBoardVehicleScalar;          // +0x60 ext Wipeout_OB_VehicleScalar
    float Wipeout_OffBoardVehicleContact;         // +0x64 ext Wipeout_OB_VehicleContact
    float Wipeout_OffBoardSkeletonMaxDisp;        // +0x68 ext Wipeout_OB_SkeletonMaxDisp
    float Wipeout_OffBoardSkeletonMaxContactArms; // +0x6C ext Wipeout_OB_SkeletonMaxContactArms
    float Wipeout_OffBoardSkeletonMaxContact;     // +0x70 ext Wipeout_OB_SkeletonMaxContact
    float Wipeout_OffBoardMinSpeed;               // +0x74 ext Wipeout_OB_MinSpeed
    float Wipeout_OffBoardMaxSquash;              // +0x78 ext Wipeout_OB_MaxSquash
    float Wipeout_OffBoardAirSkeletonMaxDisp;     // +0x7C ext Wipeout_OB_Air_SkelMaxDisp
    float Wipeout_OffBoardAirSkeletonMaxContact;  // +0x80 ext Wipeout_OB_Air_SkelMaxContact
    float Wipeout_OffBoardAirMinSpeed;            // +0x84 ext Wipeout_OB_Air_MinSpeed
    float Wipeout_AirSkeletonMaxDisp;             // +0xE8 Skate 1 physics_wipeout
    float Wipeout_AirSkeletonMaxContactArms;      // +0xEC Skate 1
    float Wipeout_AirSkeletonMaxContact;          // +0xF0 Skate 1
    float Wipeout_AirMaxSquash;                   // +0xF4 Skate 1
    /// +0x140 (lane B "name by use", PhysState_LandingOnDeck): ext MaxSpeedLandingOnBoard. UNCERTAIN: the vault
    /// mapping (vault_spec.py) does not list +0x140; MaxSpeedLandingOnBoard is the one sk83 field of that role.
    float Wipeout_OffBoardLandingMaxFallSpeed;
};
/// The "default" collection's values (Skate 1 TheGlobalAttributeCollection physics_wipeout_default + the ext class).
WipeoutAttribsOB GetWipeoutAttribsOB();

class Wipeout
{
public:
    /// sk83 numbers (Skate 2's up to 22; sk83 adds 23..32).
    enum WipeoutType
    {
        kWipeoutSkeletonContact = 0,
        kWipeoutSkeletonDisplacement = 1,
        kWipeoutHeavyLanding = 6,
        kWipeoutVehicleCollision = 7,
        kWipeoutOffBalance = 11,
        kWipeoutSkeletonSquashed = 18,
        kWipeoutTooFastOffBoard = 23,
        kWipeoutFailureToGoOffboard = 24,
        kWipeoutOB_BadGround = 25,
        kWipeoutOB_DeathLeap = 26,
        kWipeoutOB_LandingTooFast = 27,
        kWipeoutOB_NotUpright = 28,
        kWipeoutOB_LandedOnDeck = 29,
        kWipeoutOB_30 = 30,
        kWipeoutOB_31 = 31,
        kWipeoutOB_32 = 32,
        kNumWipeoutTypes = 33
    };

    /// sk83 values (Skate 1: NOSTATE 0, GROUND 1, AIR 2, GRIND 3). PORT-FIX: WIPEOUT_OFFBOARD is the mod's; it is
    /// kept in mWipeoutStateOB and Skate 1's mWipeoutState is left as Skate 1 set it (Skate 1 switches on it).
    enum eWipeoutState
    {
        WIPEOUT_NOSTATE = 0,
        WIPEOUT_GROUND = 1,
        WIPEOUT_AIR = 2,
        WIPEOUT_TRICK = 3,
        WIPEOUT_OFFBOARD = 4,
        WIPEOUT_GRIND = 5
    };

    explicit Wipeout(::Sk8::Physics::Wipeout &s1);

    ::Sk8::Physics::Wipeout *mS1;

    ::Sk8::Physics::TrajectorySelector *&mTrajectorySelector;   // & Skate 1
    Skateboard *mSkateboard;                                   // the player's proxy
    Skeleton *mSkeleton;                                       // the player's proxy
    Reckoning *mReckoning;                                     // Skate 1's, seen as the decomp's class
    const ProcessedPhysIn *mProcessedPhysIn;                   // the player's sk83 PPI view
    bool mWipeoutRequest[kNumWipeoutTypes];                    // sk83 numbering (the mod's log; Skate 1 gets the mapped type)
    float mWipeoutRequestValues[kNumWipeoutTypes];
    float &mInvincibleTimer;                                   // & Skate 1
    int &mDeckInContactCounter;                                // & Skate 1
    unsigned int mWipeoutRequestCounter;
    float &mOffBalanceTotal;                                   // & Skate 1
    eWipeoutState mWipeoutState;                               // sk83 state of the OffBoard checks (see eWipeoutState)

    void CheckForOffBoardWipeout();                // 0x830701C8
    void CheckForOffBoardAirWipeout();             // 0x83066C58
    void CheckForSkeletonCollisionWipeoutAir();    // 0x83066AA0

    /// Skate 1 type for an sk83 type (MOD_DESIGN 1.8): NotUpright / BadGround -> OffBalance; DeathLeap /
    /// LandingTooFast -> HeavyLanding; LandedOnDeck -> BadAngleLanding; the other sk83-only types (TooFastOffBoard,
    /// FailureToGoOffboard, 30..32) -> OffBalance; 0..22 unchanged.
    static int MapToSkate1(int sk83Type);

    /// Inline in the original (every check writes the three members in this order); the mod also registers the mapped
    /// type on Skate 1's Wipeout (glue/ob_views.cpp).
    void RequestWipeout(WipeoutType type, float value)
    {
        mWipeoutRequest[type] = true;
        mWipeoutRequestValues[type] = value;
        mWipeoutRequestCounter = mWipeoutRequestCounter + 1;
        RegisterOnSkate1(type);
    }
    void RegisterOnSkate1(int sk83Type);
    /// Clears the mod's sk83-numbered requests (with Skate 1's ClearWipeoutRequests: H09 / the caller).
    void ClearRequestsOB();

private:
    void CheckForOffBoardVehicleWipeout();         // 0x83067160
};

} // namespace Physics
} // namespace OB
} // namespace Sk8
