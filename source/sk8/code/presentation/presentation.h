// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Presentation: the presentation side of the game (rendering, audio, cameras, the
/// front-end views), fed from the simulation through the data system.

#ifndef PRESENTATION_PRESENTATION_H
#define PRESENTATION_PRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentationtypes.h"
#include "anim/animcsmanager.h"
#include "EASTL/queue.h"
#include "anim/playbackdata.h"
#include "fe/fe_util.h"
#include "presentation/cac/cacpresentation.h"
#include "presentation/challenge/challengepresentation.h"
#include "presentation/lightrig/lightrigpresentation.h"
#include "presentation/livingworld/livingworldpresentation.h"
#include "presentation/particle/particlepresentation.h"
#include "presentation/postfx/postfxpresentation.h"
#include "presentation/ribbon/ribbonpresentation.h"
#include "presentation/skater/skaterpresentation.h"
#include "presentation/transition/transitionpresentation.h"
#include "presentation/unlockable/presunlockablemanager.h"
#include "presentation/viewer/viewerpresentation.h"
#include "presentation/visualdirector/visualdirector.h"
#include "presentation/world/worldpresentation.h"
#include "ropa/ROPAManager.h"
#include "util/arenastatsman.h"
#include "generated/eventsys/messages/cmsgadddebugbestatestack.h"
#include "generated/eventsys/messages/cmsgadddebugfescreenstack.h"
#include "generated/eventsys/messages/cmsgallowobservercam.h"
#include "generated/eventsys/messages/cmsgcleardebugstatestack.h"
#include "generated/eventsys/messages/cmsgdatasysresetsystem.h"
#include "generated/eventsys/messages/cmsgenabledirectionindicator.h"
#include "generated/eventsys/messages/cmsgpresentationtransitionstart.h"
#include "generated/eventsys/messages/cmsgremovecharacter.h"
#include "generated/eventsys/messages/cmsgremovedebugbestatestack.h"
#include "generated/eventsys/messages/cmsgremovedebugfescreenstack.h"
#include "generated/eventsys/messages/cmsgrenderandmorphcharacter.h"
#include "generated/eventsys/messages/cmsgrendercharacter.h"
#include "generated/eventsys/messages/cmsgsetdsstwatermarking.h"
#include "generated/eventsys/messages/cmsgsetmanualcamstate.h"
#include "generated/eventsys/messages/cmsgsetrendermode.h"
#include "generated/eventsys/messages/cmsgsetshoteditorstate.h"
#include "generated/eventsys/messages/cmsgshowassetname.h"
#include "generated/eventsys/messages/cmsgswitchasset.h"
#include "generated/eventsys/messages/cmsgusecacasskater.h"
#include "presentation/presentationmsgenums.h"
#include "generated/eventsys/messages/cmsgmorphasset.h"
#line 54
namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {

class IDataSysClient;
namespace Input {

class InputSK8;

} // namespace Input

class Simulation;

} // namespace Sk8

namespace assman {

class cAssetRequestCallback;

} // namespace assman

class cArena;
class cMsgAddDebugBEStateStack;
class cMsgAddDebugFEScreenStack;
class cMsgAllowObserverCam;
class cMsgClearDebugStateStack;
class cMsgDataSysResetSystem;
class cMsgEnableDirectionIndicator;
class cMsgFEMusicStateChange;
class cMsgJuiceToPres;
class cMsgMorphAsset;
class cMsgPresentationTransitionStart;
class cMsgRemoveCharacter;
class cMsgRemoveDebugBEStateStack;
class cMsgRemoveDebugFEScreenStack;
class cMsgRenderAndMorphCharacter;
class cMsgRenderCharacter;
class cMsgSetDSSTWaterMarking;
class cMsgSetManualCamState;
class cMsgSetRenderMode;
class cMsgSetShotEditorState;
class cMsgShowAssetName;
class cMsgSwitchAsset;
class cMsgUseCaCAsSkater;

namespace Sk8 {

/// The presentation's message queue.
class GamePresentationBroadcaster : public Events::Queues::ThreadSafeSinglePortBroadcaster
{
public:
    // 0x82E4B980
    GamePresentationBroadcaster()
        : Events::Queues::ThreadSafeSinglePortBroadcaster("GamePresentationBroadcaster", Events::Queues::eEQGamePres)
    {
    }
};

/// The presentation (one: CreateInstance / Get / DestroyInstance; the constructor registers
/// msInstance and the destructor clears it).
class Presentation
{
public:
    enum DeferredArenaState
    {
        eDeferredArenaState_DeferredArenaAdded = 0,
        eDeferredArenaState_ProcessPreWorldEntities = 1,
        eDeferredArenaState_ProcessWorldEntities = 2,
        eDeferredArenaState_ProcessPostWorldEntities = 3,
        eDeferredArenaState_Done = 4,
    };

    typedef eastl::queue<pegasus::tInstance *,eastl::deque<pegasus::tInstance *,eastl::allocator,64> > DeferredArenaEnviroInstance_t;
private:
    Hermes::SmartHandle mJuiceToPresHandle;
    static Presentation *msInstance;
    GamePresentationBroadcaster mBroadcaster;
    Hermes::SmartHandle mManualCamStateHandle;
    Hermes::SmartHandle mShotEditorStateHandle;
    Hermes::SmartHandle mRenderCharacterHandle;
    Hermes::SmartHandle mRenderAndMorphCharacterHandle;
    Hermes::SmartHandle mRemoveCharacterHandle;
    Hermes::SmartHandle mMorphCACAssetHandle;
    Hermes::SmartHandle mSwitchCACAssetHandle;
    Hermes::SmartHandle mFEMusicStateChangeHandle;
    Hermes::SmartHandle mUseCaCAsSkaterHandle;
    Hermes::SmartHandle mSetRenderModeHandle;
    Hermes::SmartHandle mEnableDirectionIndicatorHandle;
    Hermes::SmartHandle mPresentationTransitionStartHandle;
    Hermes::SmartHandle mAllowObserverCamHandle;
    Hermes::SmartHandle mDataSysResetSystem;
    Hermes::SmartHandle mDSSTWaterMarkingHandle;
    const Simulation *mSimulation;
    IDataSysClient &mDataSys;
    ManualCamState mManualCamState;
    RibbonPresentation mRibbonPresentation;
    ParticlePresentation mParticlePresentation;
    TransitionPresentation mTransitionPresentation;
    PostfxPresentation mPostfxPresentation;
    LightRigPresentation mLightRigPresentation;
    ChallengePresentation mChallengePresentation;
    PresentationObj<DebugOverlayPresentation> mDebugOverlayPresentation;
    PresentationObj<LivingWorldPresentation> mLivingWorldPresentation;
    PresentationObj<SkaterPresentation> mSkaterPresentation;
    PresentationObj<AudioPresentation> mAudioPresentation;
    PresentationObj<VisualDirector::VDManager> mVisualDirector;
    PresentationObj<SimPresentation> mSimPresentation;
    PresentationObj<CameraPresentation> mCameraPresentation;
    PresentationObj<CACPresentation> mCACPresentation;
    PresentationObj<PresUnlockableManager> mUnlockableManager;
    PresentationObj<WorldPresentation> mWorldPresentation;
    cArena *mDeferredArena;
    assman::cAssetRequestCallback *mDeferredArenaCallback;
    Presentation::DeferredArenaState mDeferredArenaState;
    eastl::queue<pegasus::tInstance *,eastl::deque<pegasus::tInstance *,eastl::allocator,64> > mDeferredArenaEnviroInstances;
    ViewerPresentation mViewerPresentation;
    Anim::PlaybackDataManager mPlaybackDataManager;
    Anim::AnimCmd::AnimCommandSystemManager mAnimCommandSystemManager;
    ROPA::Manager mROPAManager;
    Hermes::SmartHandle mAddDebugFEScrenStackHandle;
    Hermes::SmartHandle mRemoveDebugFEScreenStackHandle;
    Hermes::SmartHandle mAddDebugBEStateStackHandle;
    Hermes::SmartHandle mRemoveDebugBEStateStackHandle;
    Hermes::SmartHandle mShowCACAssetNameHandle;
    Hermes::SmartHandle mReceiveClearDebugStateStackMsgHandle;
    eastl::vector<FE::FEString,eastl::allocator> mFEDebugScreenNames;
    eastl::vector<FE::BEStateDebug,eastl::allocator> mBEStates;
    eastl::vector<FE::BEStateDebug,eastl::allocator> mHUDStates;
    FE::FEStringList mFECACAssetAttribs;
    ArenaStatsMan mArenaStatsMan;

    Presentation(IDataSysClient &datasys, const Simulation *sim);

    ~Presentation();

public:
    // 0x82BF85F8
    /// Replaces the presentation by a new one.
    static Presentation *CreateInstance(IDataSysClient &datasys, const Simulation *sim)
    {
        delete msInstance;
        return new Presentation(datasys, sim);
    }

    // 0x82BF2F68
    static void DestroyInstance()
    {
        delete msInstance;
    }

    // 0x827F49B0
    static Presentation *Get()
    {
        return msInstance;
    }

    void Input(Input::InputSK8 *input, Input::InputSK8 *secondInput);

    void Update(float dT);

    void SyncLivingWorldAnim();

    void DebugDraw();

    void CreateStreamController();

    bool IsInReplay() const;

    bool IsInShotEditor() const;

    ManualCamState GetManualCamState() const
    {
        return mManualCamState;
    }

    GamePresentationBroadcaster &GetBroadcaster() const
    {
        return const_cast<GamePresentationBroadcaster &>(mBroadcaster);
    }

    IDataSysClient &GetDataSys() const
    {
        return mDataSys;
    }

    const SimPresentation &GetSimPresentation() const
    {
        return mSimPresentation.GetObject();
    }

    PresUnlockableManager &GetUnlockableManager()
    {
        return mUnlockableManager.GetObject();
    }

    const PresUnlockableManager &GetUnlockableManager() const;

    SkaterPresentation &GetSkaterPresentation()
    {
        return mSkaterPresentation.GetObject();
    }

    const SkaterPresentation &GetSkaterPresentation() const
    {
        return mSkaterPresentation.GetObject();
    }

    CACPresentation &GetCacPresentation()
    {
        return mCACPresentation.GetObject();
    }

    ViewerPresentation &GetViewerPresentation()
    {
        return mViewerPresentation;
    }

    WorldPresentation &GetWorldPresentation()
    {
        return mWorldPresentation.GetObject();
    }

    const WorldPresentation &GetWorldPresentation() const;

    RibbonPresentation &GetRibbonPresentation()
    {
        return mRibbonPresentation;
    }

    const RibbonPresentation &GetRibbonPresentation() const;

    ParticlePresentation &GetParticlePresentation()
    {
        return mParticlePresentation;
    }

    const ParticlePresentation &GetParticlePresentation() const;

    const AudioPresentation &GetAudioPresentation() const
    {
        return mAudioPresentation.GetObject();
    }

    CameraPresentation &GetCameraPresentation()
    {
        return mCameraPresentation.GetObject();
    }

    const CameraPresentation &GetCameraPresentation() const;

    PostfxPresentation &GetPostfxPresentation()
    {
        return mPostfxPresentation;
    }

    const PostfxPresentation &GetPostfxPresentation() const;

    LightRigPresentation &GetLightRigPresentation()
    {
        return mLightRigPresentation;
    }

    const LightRigPresentation &GetLightRigPresentation() const;

    TransitionPresentation &GetTransitionPresentation();

    const TransitionPresentation &GetTransitionPresentation() const;

    VisualDirector::VDManager &GetVisualDirectorPresentation()
    {
        return mVisualDirector.GetObject();
    }

    const VisualDirector::VDManager &GetVisualDirectorPresentation() const;

    LivingWorldPresentation &GetLivingWorldPresentation()
    {
        return mLivingWorldPresentation.GetObject();
    }

    const LivingWorldPresentation &GetLivingWorldPresentation() const;

    const ChallengePresentation &GetChallengePresentation() const;

    Anim::PlaybackDataManager &GetPlaybackDataManager()
    {
        return mPlaybackDataManager;
    }

    Anim::AnimCmd::AnimCommandSystemManager &GetACSManager()
    {
        return mAnimCommandSystemManager;
    }

    ROPA::Manager &GetROPAManager()
    {
        return mROPAManager;
    }

    DebugOverlayPresentation &GetDebugOverlayPresentation()
    {
        return mDebugOverlayPresentation.GetObject();
    }

    ArenaStatsMan &GetArenaStatsMan()
    {
        return mArenaStatsMan;
    }

    void GameLoad();

    void GameUnload();

    void RegArena(assman::cAssetID assetID, cArena *arena);

    void RegDeferredArena(assman::cAssetID assetID, cArena *arena, assman::cAssetRequestCallback *callback);

    void FlushDeferredArenas();

    void DRegArena(cArena *arena);

    void RegRecipe(Schema::CharacterSchema *recipe, __int64 remoteId);

    void DRegRecipe(Schema::CharacterSchema *recipe);

    void DisplayFEScreenNames();

    void DisplayBEStateNames();

    void DisplayNISState();

    void DisplayFECACAssetName();

private:
    void ReceiveManualCamStateMsg(const cMsgSetManualCamState &msg);

    void ReceiveRenderCharacterMsg(const cMsgRenderCharacter &msg);

    void ReceiveRenderAndMorphCharacterMsg(const cMsgRenderAndMorphCharacter &msg);

    void ReceiveRemoveCharacterMsg(const cMsgRemoveCharacter &msg);

    void ReceiveMorphCACAssetMsg(const cMsgMorphAsset &msg);

    void ReceiveSwitchCACAssetMsg(const cMsgSwitchAsset &msg);

    void ReceiveFEMusicStateChangeMsg(const cMsgFEMusicStateChange &msg);

    void ReceiveUseCaCAsSkaterMsg(const cMsgUseCaCAsSkater &msg);

    void ReceiveSetRenderModeMsg(const cMsgSetRenderMode &msg);

    void ReceivePresentationTransitionStartMsg(const cMsgPresentationTransitionStart &msg);

    void ReceiveAllowObserverCamMsg(const cMsgAllowObserverCam &msg);

    void ReceiveEnableDirectionIndicatorMsg(const cMsgEnableDirectionIndicator &msg);

    void ReceiveDataSysResetSystemMsg(const cMsgDataSysResetSystem &msg);

    void ReceiveSetDSSTWaterMarking(const cMsgSetDSSTWaterMarking &msg);

    void ReceiveShotEditorStateMsg(const cMsgSetShotEditorState &msg);

    void ReceiveAddDebugFEScreenStackMsg(const cMsgAddDebugFEScreenStack &msg);

    void ReceiveRemoveDebugFEScreenStackMsg(const cMsgRemoveDebugFEScreenStack &msg);

    void ReceiveClearDebugStateStackMsg(const cMsgClearDebugStateStack &msg);

    void ReceiveAddDebugBEStateStackMsg(const cMsgAddDebugBEStateStack &msg);

    void ReceiveRemoveDebugBEStateStackMsg(const cMsgRemoveDebugBEStateStack &msg);

    void ReceiveDrawCACAssetInfoMsg(const cMsgShowAssetName &msg);

    void ReceiveJuiceToPresMsg(const cMsgJuiceToPres &msg);

    void UpdateDeferredArena();
};

} // namespace Sk8

#endif // PRESENTATION_PRESENTATION_H
