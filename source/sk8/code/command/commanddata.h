// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data blocks that Commands carry (spawn, teleport, input, contacts, ...) and Sk8 game-wide
/// enums and small types the PDB has without a home header.

#ifndef COMMAND_COMMANDDATA_H
#define COMMAND_COMMANDDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/aiclienttype.h"
#include "assman/assetid.h"
#include "audio/music/musictasks.h"
#include "entity/Entity.h"
#include "entity/iskatermotiongraph.h"
#include "fe/fe_audio.h"   // eFEMusicState, eFESoundMessage
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/matrix44affine.h"
#include "scaffold/core/input/paddefs.h"

namespace Sk8 {
namespace Render {

struct MeshContext;

/// Vertex stream formats of the render module (position and normal streams of the mesh commands).
enum VFormat
{
    VF_UNKNOWN = 0,
    VF_FLOAT4 = 1,
    VF_FLOAT3 = 2,
    VF_FLOAT16_4 = 3,
    VF_11_11_10 = 4,
    VF_SHORT2 = 5,
    VF_SHORT4N = 6,
    VF_UBYTE4 = 7,
};

} // namespace Render

namespace FE {

/// HUD visibility a back-end state asks for.
enum eHUDState
{
    eHUDState_Show = 0,
    eHUDState_Hide = 1,
    eHUDState_HideExceptOnline = 2,
    eHUDState_Ignore = 3,
};

} // namespace FE

namespace BE {

/// Create-a-character part slots (clothes, accessories, board parts).
enum PARTSLOT
{
    ARM = 0,
    BELT = 1,
    FEET = 2,
    GLASSES = 3,
    HAIR = 4,
    HAT = 5,
    LEG = 6,
    BOTTOM = 7,
    ROSTRAL = 8,
    SKATE_DECK = 9,
    SKATE_TRUCK = 10,
    SKATE_WHEEL = 11,
    OUTER_TORSO = 12,
    WRISTBAND = 13,
    MAX_PARTSLOT = 14,
};

} // namespace BE

class ByteStream;

/// Command data (DATA_TYPE 10): spawns an AI skater: player slot, recipe, transform, AI client
/// type and skater profile name.
class AiSpawnData
{
public:
    enum
    {
        DATA_TYPE = 10,
    };

    int mPlayerIndex;
    int mRecipeId;
    rw::math::vpu::Matrix44Affine mWhere;
    AI::AIClientType mClientType;
    static const unsigned int mSkaterProfileNameMaxLength = 32;
    char mSkaterProfileName[mSkaterProfileNameMaxLength];

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Command data (DATA_TYPE 11): removes the AI skater of a player slot.
class AiUnSpawnData
{
public:
    enum
    {
        DATA_TYPE = 11,
    };

    int mPlayerIndex;

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// An audio material and its reflected-surface settings (audio table entry).
struct AudioSurfaceMap
{
    Audio::eAudioMaterialTypes Surface;
    Audio::tAudioReflectedSurfaces Type;
};

/// Parameters of a morph-target vertex blend job: source/destination vertex buffers, strides and
/// attribute offsets, vertex formats, the morph target offsets and weights (16-byte aligned).
struct __declspec(align(16)) BlendJobParams_t
{
    char *vSourceVertex;
    char *vDestVertex;
    unsigned int uiVertexStride;
    unsigned int uiBlendStride;
    unsigned int uiVNormalOffset;
    unsigned int uiBNormalOffset;
    unsigned int uiBWeightOffset;
    Render::VFormat posFormat;
    Render::VFormat normFormat;
    char *vBlendOffsets[10];
    float *vMorphMultipliers;
    unsigned int nNumMorphTargets;
    unsigned int nNumVerts;
    char padding[8];
};

/// Command channel ids: the skater manager, then one game input / physics skeleton / physics
/// skateboard channel per player slot (_0 + PlayerIndex, _Ghost = slot 6).
enum CommandIDs
{
    CommandID_Invalid = 0,
    CommandID_SkaterManager = 1,
    CommandID_GameInput_0 = 10,
    CommandID_GameInput_Ghost = 16,
    CommandID_PhysicsSkeleton_0 = 40,
    CommandID_PhysicsSkeleton_Ghost = 46,
    CommandID_PhysicsSkateboard_0 = 50,
    CommandID_PhysicsSkateboard_Ghost = 56,
    CommandID_Count = 57,
    CommandID_LAST = 255,
};

/// Command data (DATA_TYPE 12): one contact point, its normal and the body part index.
class ContactData
{
public:
    enum
    {
        DATA_TYPE = 12,
    };

    rw::math::vpu::Vector3 mPoint;
    rw::math::vpu::Vector3 mNormal;
    int mPartIndex;

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Placeholder Entity: overrides Reload and the position/transform accessors.
class DummyActor : public Entity
{
    virtual void Reload();

    virtual rw::math::vpu::Vector3 GetPosition() const;

    virtual rw::math::vpu::Matrix44Affine GetTransform() const;

    virtual void SetPosition(const rw::math::vpu::Vector3 &);

    virtual void SetTransform(const rw::math::vpu::Matrix44Affine &);
};

/// Front end sound message and the menu sound it plays (table entry).
struct FEMessageToSoundTrigger
{
    FE::eFESoundMessage FEMessage;
    Audio::eMenuSound SoundTrigger;
};

/// Command data (DATA_TYPE 9): spawns the ghost skater for a simulation player slot at a transform.
class GhostSpawnData
{
public:
    enum
    {
        DATA_TYPE = 9,
    };

    int mSimPlayerIndex;
    rw::math::vpu::Matrix44Affine mWhere;

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// State of the manual (free) camera.
enum ManualCamState
{
    MCS_Off = 0,
    MCS_On = 1,
    MCS_Teleport = 2,
};

/// The application modules the game moves between (install, app init, debug, boot flow, FE, game).
enum ModuleTypes
{
    MODULE_Invalid = 0,
    MODULE_Install = 1,
    MODULE_AppInit = 2,
    MODULE_Debug = 3,
    MODULE_BootFlow = 4,
    MODULE_FE = 5,
    MODULE_Game = 6,
    MODULE_Count = 7,
};

/// Head and torso morph weights of a character (16-byte aligned).
struct __declspec(align(16)) MorphInfo
{
    float m_HeadMorphInfo[8];
    float m_TorsoMorphInfo[8];
};

/// Which part of the character a morph applies to.
enum MorphType
{
    MORPH_TYPE_NONE = 0,
    MORPH_TYPE_HEAD = 1,
    MORPH_TYPE_BODY = 2,
};

/// Party play (hot seat) limits.
enum PartyPlayLimits
{
    MAX_PARTY_PLAYERS = 4,
};

/// Player slots: 0 to 5 for players, 6 for the ghost skater.
enum PlayerIndex
{
    PLAYER_INVALID = -1,
    PLAYER_0 = 0,
    PLAYER_GHOST = 6,
    PLAYER_COUNT = 7,
};

/// Command data (DATA_TYPE 1): a player's pad state (InputDevices::CacheLine).
class PlayerInputData
{
public:
    enum
    {
        DATA_TYPE = 1,
    };

    InputDevices::CacheLine mCacheLine;

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Command data (DATA_TYPE 2): a player's input gained focus; no payload.
class PlayerInputGainFocusData
{
public:
    enum
    {
        DATA_TYPE = 2,
    };

    void Pack(ByteStream &bs) const
    {
    }

    void Unpack(ByteStream &);
};

/// Command data (DATA_TYPE 7): pins or unpins a player's skater.
class PlayerPinData
{
public:
    enum
    {
        DATA_TYPE = 7,
    };

    int mPlayerIndex;
    bool mPin;

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Command data (DATA_TYPE 8): sets a player's skater transform.
class PlayerSetTransformData
{
public:
    enum
    {
        DATA_TYPE = 8,
    };

    int mPlayerIndex;
    rw::math::vpu::Matrix44Affine mTransform;

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Command data (DATA_TYPE 3): spawns a player's skater at a transform.
class PlayerSpawnData
{
public:
    enum
    {
        DATA_TYPE = 3,
    };

    int mPlayerIndex;
    rw::math::vpu::Matrix44Affine mWhere;

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Command data (DATA_TYPE 5): teleports a player's skater to a transform with the given foot
/// forward. Defaults to no player, right foot forward and the identity transform.
class PlayerTeleportData
{
public:
    enum
    {
        DATA_TYPE = 5,
    };

    int mPlayerIndex;
    Skater::FootForward mFootForward;
    rw::math::vpu::Matrix44Affine mWhere;

    PlayerTeleportData()
    : mPlayerIndex(-1),
      mFootForward(Skater::FOOTFORWARD_RIGHT),
      mWhere(rw::math::vpu::GetMatrix44Affine_Identity())
    {
    }

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Command data (DATA_TYPE 4): removes a player's skater (mDisconnected: the player disconnected).
class PlayerUnSpawnData
{
public:
    enum
    {
        DATA_TYPE = 4,
    };

    int mPlayerIndex;
    bool mDisconnected;

    PlayerUnSpawnData()
    : mPlayerIndex(-1),
      mDisconnected(false)
    {
    }

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Command data (DATA_TYPE 6): makes a player's skater wipe out.
class PlayerWipeoutData
{
public:
    enum
    {
        DATA_TYPE = 6,
    };

    int mPlayerIndex;

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Sources of presentation requests.
enum PresentationSource
{
    PS_Invalid = 0,
    PS_DebugOverlay = 1,
    PS_LivingWorld = 2,
    PS_Skater = 3,
    PS_Audio = 4,
    PS_VisualDirector = 5,
    PS_Simulation = 6,
    PS_Camera = 7,
    PS_CAC = 8,
    PS_Unlockables = 9,
    PS_World = 10,
    PS_Last = 11,
    PS_Count = 10,
};

/// Render sort entry: radix sort key and the mesh context it orders.
struct SORT_KEY_TYPE
{
    typedef unsigned int radix_type;
    unsigned int mKey;
    Render::MeshContext *mpMshCntxt;
};

/// Command data (DATA_TYPE 13): the skateboard's contact points and normals (at most 25).
class SkateboardContactsData
{
public:
    enum
    {
        DATA_TYPE = 13,
    };

    unsigned int mCount;
    rw::math::vpu::Vector3 mPoint[25];
    rw::math::vpu::Vector3 mNormal[25];

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Command data (DATA_TYPE 14): the skeleton's contact points, normals and body part indices
/// (at most 23).
class SkeletonContactsData
{
public:
    enum
    {
        DATA_TYPE = 14,
    };

    unsigned int mCount;
    int mPartIndex[23];
    rw::math::vpu::Vector3 mPoint[23];
    rw::math::vpu::Vector3 mNormal[23];

    void Pack(ByteStream &bs) const;

    void Unpack(ByteStream &bs);
};

/// Orders bounding box points by height (y up).
struct SortBBoxPointsByYUp
{
    bool operator()(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &) const;
};

/// Comparator for HAL string ids (unsigned int).
struct SortHALIDStrings
{
    bool operator()(const unsigned int &, const unsigned int &) const;
};

/// Vertex layout: position and normal formats and offsets, and the vertex stride.
struct VertexDescData
{
    Render::VFormat posFormat;
    Render::VFormat normFormat;
    unsigned int uiPosOffset;
    unsigned int uiNormOffset;
    unsigned int uiStride;
};

/// Back end state stack operations.
enum eBEStateAction
{
    eBEStateAction_None = 0,
    eBEStateAction_Pop = 1,
    eBEStateAction_Push = 2,
    eBEStateAction_Set = 3,
    eBEStateAction_PopTo = 4,
    eBEStateAction_PopToPrevious = 5,
};

/// Where the backpack menu opens (logbook, spot bible, trick tutorial).
enum eBackPackMode
{
    eBackPack_DoNothing = 0,
    eBackPack_GotoLogbook = 1,
    eBackPack_GotoSpotBible = 2,
    eBackPack_GotoTrickTutorial = 3,
};

/// The "101" tutorial messages shown the first time something happens.
enum eChallenge101
{
    eChallenge101_NewPersonalBest = 0,
    eChallenge101_NewTrick = 1,
    eChallenge101_NewSpot = 2,
    eChallenge101_NewChallenge = 3,
    eChallenge101_SequenceScoring = 4,
    eChallenge101_FilmMenu = 5,
    eChallenge101_TrainStation = 6,
    eChallenge101_Coverage = 7,
    eChallenge101_ChallengePools = 8,
    eChallenge101_SponsorshipChallenge = 9,
    eChallenge101_PickSponsor = 10,
    eChallenge101_ChangeSponsor = 11,
    eChallenge101_SponsorPicked = 12,
    eChallenge101_XGamesOpportunity = 13,
    eChallenge101_SessionMarker = 14,
    eChallenge101_RepeatedTrick = 15,
    eChallenge101_ThrasherFilm = 16,
    eChallenge101_ReplayingPastChallenges = 17,
    eChallenge101_SecurityGuards = 18,
    eChallenge101_1stBeatenOTS = 19,
    eChallenge101_ShoeSponsor = 20,
    eChallenge101_WheelSponsor = 21,
    eChallenge101_TruckSponsor = 22,
    eChallenge101_SecondBoardSponsor = 23,
    eChallenge101_DEMOComplete = 24,
    eChallenge101_MegaCompound = 25,
    eChallenge101_ProModelBoard = 26,
    eChallenge101_XGamesStreetSkate = 27,
    eChallenge101_XGamesMegaRamp = 28,
    eChallenge101_XGamesComplete = 29,
    eChallenge101_GameComplete = 30,
    eChallenge101_SkateProLadderOpen = 31,
    eChallenge101_SkateProLadderMoreAvailable = 32,
    eChallenge101_SkateProLadderNoMoreAvailable = 33,
    eChallenge101_SkateProLadderComplete = 34,
    eChallenge101_Unknown = 35,
};

/// The playable characters: the pros and the created (CAC) skater.
enum eCharacter
{
    eCharacter_Character01 = 0,
    eCharacter_Character02 = 1,
    eCharacter_Character03 = 2,
    eCharacter_Character04 = 3,
    eCharacter_Character05 = 4,
    eCharacter_Character06 = 5,
    eCharacter_Character07 = 6,
    eCharacter_Character08 = 7,
    eCharacter_Character09 = 8,
    eCharacter_Character10 = 9,
    eCharacter_Character11 = 10,
    eCharacter_Character12 = 11,
    eCharacter_Character13 = 12,
    eCharacter_Character14 = 13,
    eCharacter_Character15 = 14,
    eCharacter_Character16 = 15,
    eCharacter_Character17 = 16,
    eCharacter_Character18 = 17,
    eCharacter_Character19 = 18,
    eCharacter_Character20 = 19,
    eCharacter_Character21 = 20,
    eCharacter_Character22 = 21,
    eCharacter_Character23 = 22,
    eCharacter_Character24 = 23,
    eCharacter_Character25 = 24,
    eCharacter_Character26 = 25,
    eCharacter_Character27 = 26,
    eCharacter_Character28 = 27,
    eCharacter_CACSkater = 28,
    eCharacter_Total = 29,
};

/// Character update flags: recipe, transform, update without rendering, screenshot, morphs.
enum eCommand
{
    updateRecipe = 1,
    updateTrans = 2,
    updateWithoutRender = 4,
    updateScreenshot = 8,
    updateMorphs = 16,
};

/// Progress of the current trick.
enum eCurrentTrickUpdateStatus
{
    eTrickUpdate_None = 0,
    eTrickUpdate_Start = 1,
    eTrickUpdate_Active = 2,
    eTrickUpdate_Landed = 3,
    eTrickUpdate_RestartFromBail = 4,
};

/// Entity types; the low bits are base kinds (static 1, skinned 2) that derived types include.
enum eEntityType
{
    eEntTypOther = 0,
    eEntTypStatic = 1,
    eEntTypSkinned = 2,
    eEntTypCAC = 6,
    eEntTypSkyBox = 9,
    eEntTypWorld = 17,
    eEntTypSkater = 34,
    eEntTypPedest = 66,
    eEntTypVehicle = 130,
    eEntTypNISChar = 258,
    eEntTypRibbon = 513,
};

/// Free skate locations.
enum eFreeSkateLocation
{
    eFreeSkateLocation_location01 = 0,
    eFreeSkateLocation_location02 = 1,
    eFreeSkateLocation_location03 = 2,
    eFreeSkateLocation_location04 = 3,
    eFreeSkateLocation_location05 = 4,
    eFreeSkateLocation_location06 = 5,
    eFreeSkateLocation_location07 = 6,
    eFreeSkateLocation_location08 = 7,
    eFreeSkateLocation_location09 = 8,
    eFreeSkateLocation_Total = 9,
};

/// Free skate option screen pages.
enum eFreeSkateOptionState
{
    eFreeSkateOptionState_character = 0,
    eFreeSkateOptionState_location = 1,
    eFreeSkateOptionState_settings = 2,
};

/// What a loading screen is loading for.
enum eLoadingState
{
    kLOADING_STATE_INIT = 0,
    kLOADING_STATE_GAMELOAD = 1,
    kLOADING_STATE_REPLAY_LOAD = 2,
    kLOADING_STATE_GAMEUNLOAD = 3,
    kLOADING_STATE_STREAMINGSTALLED = 4,
    kLOADING_STATE_RESTARTCHALLENGE = 5,
    kLOADING_STATE_TELEPORT = 6,
    kLOADING_STATE_NIS = 7,
    kLOADING_STATE_REPLAYVIEW_ENTER = 8,
    kLOADING_STATE_REPLAYVIEW_EXIT = 9,
    kLOADING_STATE_STARTNEWPARTYPLAYCHALLENGE = 10,
    kLOADING_STATE_TRANSITIONMANGER = 11,
    kLOADING_STATE_CACLOAD = 12,
    kLOADING_STATE_CACUNLOAD = 13,
    kLOADING_STATE_NUM = 14,
};

/// Party play selection screens.
enum ePartyPlaySelection
{
    ePartyPlaySelection_Normal = 0,
    ePartyPlaySelection_Location = 1,
    ePartyPlaySelection_Game = 2,
};

/// Party play setup steps.
enum ePartyPlayState
{
    ePartyPlay_NumberOfPlayers = 0,
    ePartyPlay_ControllerSelect = 1,
    ePartyPlay_ProSelect = 2,
    ePartyPlay_GameSelect = 3,
    ePartyPlay_LocationSelect = 4,
    ePartyPlay_ToGame = 5,
};

/// Pause flags (simulation, Apt, challenge, encoding, data system restore).
enum ePauseFlag
{
    kPAUSE_FLAG_NONE = 0,
    kPAUSE_FLAG_SIM = 1,
    kPAUSE_FLAG_APT = 2,
    kPAUSE_FLAG_CHALLENGE = 4,
    kPAUSE_FLAG_ENCODING = 8,
    kPAUSE_FLAG_DATASYSRESTORE = 16,
    kPAUSE_FLAG_ALL = -1,
};

/// Pause states: what the game is paused for.
enum ePauseState
{
    kPAUSE_STATE_INIT = 0,
    kPAUSE_STATE_CAC_FLOW = 1,
    kPAUSE_STATE_MENUSYS = 2,
    kPAUSE_STATE_FRONTEND = 3,
    kPAUSE_STATE_WORLDPREPARE = 4,
    kPAUSE_STATE_CHALLENGE = 5,
    kPAUSE_STATE_MANUALCAM = 6,
    kPAUSE_STATE_REPLAY = 7,
    kPAUSE_STATE_SHOTEDIT = 8,
    kPAUSE_STATE_SINGLESTEP = 9,
    kPAUSE_STATE_FOCUSSTALLED = 10,
    kPAUSE_STATE_NIS = 11,
    kPAUSE_STATE_ONLINE = 12,
    kPAUSE_STATE_CAREER_INTRO = 13,
    kPAUSE_STATE_GAMELOAD = 14,
    kPAUSE_STATE_GAMEUNLOAD = 15,
    kPAUSE_STATE_CONTROLLERPULLED = 16,
    kPAUSE_STATE_PROGRESSION_FLOW = 17,
    kPAUSE_STATE_SYSTEM_INTERUPT = 18,
    kPAUSE_STATE_TRANSITIONMANAGER = 19,
    kPAUSE_STATE_QUICKLOAD = 20,
    kPAUSE_STATE_REPLAYLOAD = 21,
    kPAUSE_STATE_NUM = 22,
};

/// Side a pedestrian is hit from.
enum ePedCollisionDirection
{
    ePedCollisionDirection_FromFront = 0,
    ePedCollisionDirection_FromBack = 1,
    ePedCollisionDirection_FromLeft = 2,
    ePedCollisionDirection_FromRight = 3,
    ePedCollisionDirection_Count = 4,
};

/// How hard a pedestrian is hit.
enum ePedCollisionForce
{
    ePedCollisionForce_Knockdown = 0,
    ePedCollisionForce_Standing = 1,
    ePedCollisionForce_Count = 2,
};

/// Character recipe kinds: morph or standard.
enum eRecipeType
{
    morphRecipe = 0,
    stdRecipe = 1,
};

/// Load and visibility state of a ring asset.
enum eRingAssetStatus
{
    eRingAssetStatus_None = 0,
    eRingAssetStatus_Loading = 1,
    eRingAssetStatus_Loaded = 2,
    eRingAssetStatus_Visible = 3,
    eRingAssetStatus_Hidden = 4,
};

/// Sidekick video player modes.
enum eSidekickVideoPlayerMode
{
    eSidekickVideo_WatchVideo = 0,
    eSidekickVideo_RateVideo = 1,
};

/// How a transition ends.
enum eTransitionEndParam
{
    TRANSITION_END_PARAM_NORMAL = 0,
    TRANSITION_END_PARAM_EXTERNALRELEASE = 1,
    TRANSITION_END_PARAM_ACTIVATEONLY = 2,
    TRANSITION_END_PARAM_COUNT = 3,
};

/// Game transitions (enter/leave game, teleport, load screens).
enum eTransitionType
{
    TRANSITION_TYPE_NONE = 0,
    TRANSITION_TYPE_ENTER_GAME = 1,
    TRANSITION_TYPE_LEAVE_GAME = 2,
    TRANSITION_TYPE_TELEPORT = 3,
    TRANSITION_TYPE_LOADSCREEN = 4,
    TRANSITION_TYPE_NISLOADSCREEN = 5,
    TRANSITION_TYPE_COUNT = 6,
};

/// How tricks are shown on screen.
enum eTrickDisplayMode
{
    eTrickDisplayMode_Default = 0,
    eTrickDisplayMode_Sequence = 1,
};

/// How the player left create-a-skater.
enum eUserAcceptStatus
{
    eUserAcceptStatus_None = 0,
    eUserAcceptStatus_BackOutOfCAC = 1,
    eUserAcceptStatus_AcceptChangesWithoutSave = 2,
};

/// Direction of a visual transition (in or out).
enum eVisualTransitionDirection
{
    VISUAL_TRANSITION_DIRECTION_NONE = 0,
    VISUAL_TRANSITION_DIRECTION_IN = 1,
    VISUAL_TRANSITION_DIRECTION_OUT = 2,
    VISUAL_TRANSITION_DIRECTION_COUNT = 3,
};

/// Visual transition effects (black/white fade, paint drip).
enum eVisualTransitionType
{
    VISUAL_TRANSITION_TYPE_NONE = 0,
    VISUAL_TRANSITION_TYPE_BLACK_FADE = 1,
    VISUAL_TRANSITION_TYPE_WHITE_FADE = 2,
    VISUAL_TRANSITION_TYPE_PAINT_DRIP = 3,
    VISUAL_TRANSITION_TYPE_COUNT = 4,
};

/// Front end state settings: pause, chyron, transition, HUD state, music state and input routing.
struct sFEStateInfo
{
    bool mbPause;
    bool mbEnableChyron;
    bool mbTransition;
    FE::eHUDState mShowHUD;
    bool mbHUDStack;
    FE::eFEMusicState mFEMusicState;
    bool mbInputToActionscript;
};

/// Title and description strings of an online challenge template.
struct sOnlineChallengeTemplates
{
    const char *mTitle;
    const char *mDescription;
};

/// Morph values of one create-a-skater part slot.
struct tMorphInfo
{
    BE::PARTSLOT eCACMorphSlot;
    float vMorphVals[24];
};

/// A pedestrian collision: force and direction.
struct tPedSkaterCollisionInfo
{
    ePedCollisionForce Force;
    ePedCollisionDirection CollisionDirection;
};

/// A part switch: slot name and the recipes of the parts removed and added.
struct tSwitchInfo
{
    char slotName[16];
    assman::cAssetID rmvPartsRecipeID;
    assman::cAssetID addPartsRecipeID;
};

} // namespace Sk8

#endif // COMMAND_COMMANDDATA_H
