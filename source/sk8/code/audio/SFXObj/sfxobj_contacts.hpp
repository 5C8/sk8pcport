// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The contacts sound object: the skater's board, wheel, foot, hand and body contact sounds (ollies, lands, pushes, scrapes, catches, grabs, collisions and grunts).

#ifndef AUDIO_SFXOBJ_SFXOBJ_CONTACTS_HPP
#define AUDIO_SFXOBJ_SFXOBJ_CONTACTS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/splicer/generated/sk8_foot_catch.hpp"
#include "audio/splicer/spliceobjects.h"
#include "generated/attribsys/classes/aud_contacts.h"
#include "generated/attribsys/classes/aud_materials.h"
#include "generated/attribsys/classes/aud_rails.h"
#include "physics/physdata.h"

namespace Csis {

class Class_foot_drag;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_PlayerPhysics;

/// Air state of one of the skater's feet, for the foot catch sounds.
struct tFootInfo
{
    enum eFeet
    {
        eFeet_Right = 0,
        eFeet_Left = 1,
        eFeet_Both = 2,
        eFeet_MaxNumSplices = 3,
    };

    bool bWasInAir;
    float mTimeInAir;

    // 0x82912F10
    void Init()
    {
        mTimeInAir = 0.0f;
        bWasInAir = false;
    }
};

/// The splice played when the skater comes out of a manual, and its land type.
struct tOutofManual
{
    Splice *mpOutOfManual;
    eOllieLandType landtype;

    // 0x82912F58
    void Reset()
    {
        mpOutOfManual = NULL;
        landtype = eOllieLandType_Concrete_Hard;
    }
};

/// A wheel hit (land) splice with how many wheels hit, how hard, and on what surface.
struct tWheelHitInfo
{
    Splice *pSplice;
    eNumWheels numWheels;
    eWheelHitLevel level;
    eOllieLandType landtype;

    // 0x82912F30
    void Reset()
    {
        pSplice = NULL;
        level = eWheelHitLevel_MAX;
        numWheels = eNumWheels_Max;
        landtype = eOllieLandType_Concrete_Hard;
    }
};

/// Sound object of the skater's contacts: ollies and lands, wheel hits, pushes, foot drags and scrapes,
/// foot catches, hand grabs, body and board collisions, grunts and the speech reactions to them,
/// tuned from the aud_contacts, aud_rails and aud_materials attributes. The nested types hold the
/// state of one push, ollie or hand grab splice.
class SFXObj_Contacts : public SFXObjBase
{
public:
    struct tFootPush
    {
        eFootDragSurface surface;
        Splice *mpSplice;
    };

    struct tOllie
    {
        Splice *mpOllie;
        int level;
        eOLMaterial material;

        // 0x82912F70
        void Init()
        {
            mpOllie = NULL;
            level = 0;
            material = eOLMaterial_Concrete;
        }
    };

    struct tHandGrab
    {
        enum eHands
        {
            eHand_Left = 0,
            eHand_Right = 1,
            eHand_Count = 2,
        };

        Splice *mpHandGrab;
        bool mbWasGrabbing;

        // 0x82912FB0
        void Init()
        {
            mpHandGrab = NULL;
            mbWasGrabbing = false;
        }

        // 0x82924E90
        void SafeDestroy()
        {
            if (mpHandGrab != NULL)
            {
                delete mpHandGrab;
                mpHandGrab = NULL;
            }
        }
    };

protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Player *mpPlayerState;
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    tOutofManual mOutOfManual;
    Splice *mpOllieL4;
    Splice *mpLandL4;
    SFXObj_Contacts::tOllie mOllie;
    SFXObj_Contacts::tFootPush mPushOn;
    SFXObj_Contacts::tFootPush mPushOff;
    Splice *mpScrape;
    Splice *mpFootCatch[3];
    Splice *mpFootScrape[2];
    Splice *mpGrunt;
    bool mLastInAir;
    bool mLastInManual;
    bool mLastInGrind;
    bool mLastWasPushing;
    float mTimeSinceLandBuffer;
    Csis::Class_foot_drag *mpFootDrag;
    Attrib::Gen::aud_contacts mContactsAttrib;
    Attrib::Gen::aud_rails mRailsAttrib;
    Attrib::Gen::aud_materials mMaterialsAttrib;
    bool mWheelPlayed[4];
    bool mL3Triggered;
    tWheelHitInfo mpLand[4];
    tWheelHitInfo mpLvlThrSweetener;
    float mBodyPartCollisionCounter[8];
    float mBoardCollisionCounter;
    int mNumFramesOfNoCollision;
    float mL1Min;
    float mL1Max;
    float mL3Min;
    float mL3Max;
    float mL4Min;
    float mL4Max;
    float mL1BoardMin;
    float mL1BoardMax;
    float mL3BoardMin;
    float mL3BoardMax;
    float mL4BoardMin;
    float mL4BoardMax;
    float mBoneCrackBigMin;
    float mBoneCrackBigMax;
    float mBoneCrackSmallMin;
    float mBoneCrackSmallMax;
    float mBoneSnapMin;
    float mBoneSnapMax;
    float mFaceHitL1Min;
    float mFaceHitL1Max;
    float mFaceHitL3Min;
    float mFaceHitL3Max;
    float mTimeInAir;
    bool mbWasWipingOut;
    tFootInfo mFeet[2];
    unsigned int mNumFeetOnBoard;
    unsigned int mNumFeetScraping;
    SFXObj_Contacts::tHandGrab mHandGrabsOn[2];
    SFXObj_Contacts::tHandGrab mHandGrabsOff[2];
    bool mbCheckForWipeOutOver;
    bool mbWasWipeOut;
    bool mbWasHeadHitDuringWipeout;
    bool mbWasGroinHitDuringWipeout;
    bool mbWasVehicleHitDuringWipeout;
    bool mbWasNPCHitDuringWipeout;
    bool mbWasPesonalBest;
    bool mbFirstCollision;
    bool mbInBailLastUpdate;
    bool mPlayedProximitySpeech;
    float mSpeechTimer;
    bool mbFirstGrunt;
    int mLandTick;
    bool mbWasBail;
    int mBailCount;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1460
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Contacts::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Contacts();

    virtual ~SFXObj_Contacts();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

private:
    virtual int GetAzimuthFromMixer(int enumval);

    virtual int GetPitchFromMixer(int enumval);

    void LoadData();

    virtual void Destroy();

    void CheckForWheelHits(bool manual);

    void CheckForJumpsAndLands();

    void UpdateJumpsAndLands();

    void TakeOffGround();

    void TakeOffRail();

    void LandGround();

    void LandRail();

    int GetSpliceIndexForLand(eNumWheels numWheels, eWheelHitLevel level, SPLICE_TYPE &splice, eOllieLandType &landtype);

    int GetSpliceIndexForOllie(int level, SPLICE_TYPE &splice, eOLMaterial &material);

    void PlayFootScrapeSound(unsigned int feetscraping, tFootInfo::eFeet foot);

    void CheckForFootScrapes();

    void UpdateFootScrapes();

    bool CheckForManual();

    void UpdateManual();

    void CheckForStops();

    void UpdateStops();

    bool PlayFootDragForPowerSlide();

    void NewPushOnSplice(SPLICE_TYPE type, int index, eFootDragSurface surf);

    void NewPushOffSplice(SPLICE_TYPE type, int index, eFootDragSurface surf);

    void CheckForPushes();

    void UpdatePushes();

    void PlayFootCatchHelper(float speed, tFootInfo::eFeet foot);

    void PlayFootCatch(SK8_Foot_Catch startindex, int arrayindex, float speed, tFootInfo::eFeet foot);

    void CheckForFootCatches();

    void UpdateFootCatches();

    void CheckForCollisions();

    void CheckForBodyCollisions();

    void CheckForBoardCollisions();

    void CheckForCameraManSpeech();

    eCollisionLevel GetCollisionLevel(eAudioMaterialTypes material, float force, float L1Min, float L1Max, float L3Min, float L3Max, float L4Min, float L4Max, float &lowValue, float &highValue);

    void PlayWheelHit(eNumWheels numWheels, eWheelHitLevel level, bool check);

    void MarkAsHit(int *pCurLanded, eNumWheels numWheels);

    int GetVolForWheelHit(eNumWheels numWheels, eWheelHitLevel level, eOllieLandType landtype);

    eOllieLandType GetOllieLandType();

    eFootDragSurface GetFootDragSurface(bool ismanualbrake);

    eFootDragSurface GetPushSurface();

    eAudioMaterialTypes GetRailMaterial(Sk8::Physics::eGrindType grindType);

    void PlayGrunt();

    // 0x82912F90
    bool PlayingGrunt()
    {
        return mpGrunt != 0;
    }

    void UpdateGrunts();

    void GetForceValues(Sk8::Physics::SkeletonCollisionPart part);

    void UpdateIntensityValues();

    int FormatLevelForString(eCollisionLevel level);

    void CheckForHandGrabs();

    void UpdateHandGrabs();

    void PlayHandGrabOnSound(SFXObj_Contacts::tHandGrab::eHands hand, bool inair);

    void PlayHandGrabOffSound(SFXObj_Contacts::tHandGrab::eHands hand);

    bool IsPersonalBest();

    bool AddInL4();

    int GetOllieL4Index();

    int GetLandL4Index();

    void CheckForScore();

    void CheckForReactionToScoreSpeech();

    void ProximitySpeech(float t);
};

extern const char *gSurfaceTypeStrings[84];

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_CONTACTS_HPP
