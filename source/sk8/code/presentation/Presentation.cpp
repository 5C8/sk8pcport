// (c) Electronic Arts. All Rights Reserved.
/// \file Presentation.cpp
/// Sk8::Presentation: owns the presentation objects, routes the presentation thread's messages and
/// registers the loaded arenas' assets with the renderer.

#include "presentation.h"

#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "assman/asset.h"
#include "be/be.h"
#include "be/be_game.h"
#include "camera/cameramanager.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/components/minimap.h"
#include "generated/eventsys/messages/cmsgadddebugbestatestack.h"
#include "generated/eventsys/messages/cmsgadddebugfescreenstack.h"
#include "generated/eventsys/messages/cmsgallowobservercam.h"
#include "generated/eventsys/messages/cmsgcleardebugstatestack.h"
#include "generated/eventsys/messages/cmsgdatasysresetsystem.h"
#include "generated/eventsys/messages/cmsgenabledirectionindicator.h"
#include "generated/eventsys/messages/cmsgfemusicstatechange.h"
#include "generated/eventsys/messages/cmsgjuicetopres.h"
#include "generated/eventsys/messages/cmsgmorphasset.h"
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
#include "juice/juiceskatepresmanager.h"
#include "livingworld/livingworldmanager.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/simpres/realtimecontroller.h"
#include "main/simpres/streamercontroller.h"
#include "net/net.h"
#include "physics/phystypes.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "recipes/schemamanager.h"
#include "render/font/font.h"
#include "render/worldshadowman.h"
#include "scene/iscenecamera.h"
#include "scene/scenemanager.h"

#include <string.h>

namespace Sk8 {

Presentation *Presentation::msInstance;

/// Names of the back-end states, indexed by FE::eSk8HUDState (defined in the back end's unit).
extern const char *gBEStateNames[];

} // namespace Sk8

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> > NetworkSingleton;
typedef SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> > TheSkateJuiceMessaging;
typedef SingletonHolder<Juice::SkatePresManager::JuiceSkatePresManager, DynamicMemorySingletonTypeTraits<Juice::SkatePresManager::JuiceSkatePresManager> > TheJuiceSkatePresManager;

// Debug displays of the presentation (console variables).

#line 77
static cVarBoolRef kbEnableFEScreenName("FE", "kbEnableFEScreenName", "Display FE Screen Stack", false, NULL);
static cVarBoolRef kbEnableBEStateName("FE", "kbEnableBEStateName", "Display BE State Stack", false, NULL);
static cVarBoolRef kbEnableNISState("NIS", "kbEnableNISState", "Display NIS State", true, NULL);
static cVarIntRef kDrawCACAssetName_X("FE_CAC", "kDrawCACAssetName_X", "Draw CAC asset fields at X", 300, 0, 1000, NULL);
static cVarIntRef kDrawCACAssetName_Y("FE_CAC", "kDrawCACAssetName_Y", "Draw CAC asset fields at Y", 120, 0, 1000, NULL);
static cVarIntRef kDrawCACAssetName_YStep("FE_CAC", "kDrawCACAssetName_YStep", "Separate CAC asset fields by", 20, 5, 100, NULL);

namespace Sk8 {

enum
{
    /// Enviro instances UpdateDeferredArena hands to the unlockable location manager per update.
    kDeferredEnviroInstancesPerUpdate = 2,
};

/**
  \brief Builds the presentation objects on the data system (each reading its simulation object,
         when there is a simulation), registers the message handlers and the real-time controller.
  \param datasys  The data system the presentation objects read from.
  \param sim      The simulation, or NULL.
*/
// 0x82E5D288
Presentation::Presentation(IDataSysClient &datasys, const Simulation *sim)
    : mSimulation(sim),
      mDataSys(datasys),
      mManualCamState(MCS_Off),
      mDebugOverlayPresentation(mDataSys, PS_DebugOverlay, &SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Instance()),
      mLivingWorldPresentation(mDataSys, PS_LivingWorld, sim != NULL ? &sim->GetLivingWorldManager() : NULL),
      mSkaterPresentation(mDataSys, PS_Skater, sim != NULL ? &sim->GetSkaterManager() : NULL),
      mAudioPresentation(mDataSys, PS_Audio, sim != NULL ? &sim->GetSkaterManager() : NULL),
      mVisualDirector(mDataSys, PS_VisualDirector, sim),
      mSimPresentation(mDataSys, PS_Simulation, sim),
      mCameraPresentation(mDataSys, PS_Camera, sim != NULL ? &sim->GetCameraManager() : NULL),
      mCACPresentation(mDataSys, PS_CAC, sim != NULL ? &SingletonHolder<FE::CaCManager, DynamicMemorySingletonTypeTraits<FE::CaCManager> >::Instance() : NULL),
      mUnlockableManager(mDataSys, PS_Unlockables, sim != NULL ? &sim->GetUnlockableManager() : NULL),
      mWorldPresentation(mDataSys, PS_World, sim != NULL ? &sim->GetLivingWorldManager().GetRAINMan() : NULL),
      mDeferredArena(NULL),
      mDeferredArenaCallback(NULL),
      mDeferredArenaState(eDeferredArenaState_Done)
#line 107
{
    XCORE_ASSERT(msInstance == NULL);
    msInstance = this;

    mManualCamStateHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveManualCamStateMsg, 0);


    mShotEditorStateHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveShotEditorStateMsg, 0);


    mRenderCharacterHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveRenderCharacterMsg, 0);
    mRenderAndMorphCharacterHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveRenderAndMorphCharacterMsg, 0);
    mRemoveCharacterHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveRemoveCharacterMsg, 0);
    mMorphCACAssetHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveMorphCACAssetMsg, 0);
    mSwitchCACAssetHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveSwitchCACAssetMsg, 0);
    mFEMusicStateChangeHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveFEMusicStateChangeMsg, 0);
    mUseCaCAsSkaterHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveUseCaCAsSkaterMsg, 0);
    mSetRenderModeHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveSetRenderModeMsg, 0);
    mEnableDirectionIndicatorHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveEnableDirectionIndicatorMsg, 0);
    mPresentationTransitionStartHandle = mBroadcaster.AddHandler(this, &Presentation::ReceivePresentationTransitionStartMsg, 0);
    mAllowObserverCamHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveAllowObserverCamMsg, 0);
    mDataSysResetSystem = mBroadcaster.AddHandler(this, &Presentation::ReceiveDataSysResetSystemMsg, 0);
    mDSSTWaterMarkingHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveSetDSSTWaterMarking, 0);

    // Debug displays of the front-end screen and back-end state stacks, and of the CAC asset fields.

    mAddDebugFEScrenStackHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveAddDebugFEScreenStackMsg, 0);
    mRemoveDebugFEScreenStackHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveRemoveDebugFEScreenStackMsg, 0);
    mAddDebugBEStateStackHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveAddDebugBEStateStackMsg, 0);
    mRemoveDebugBEStateStackHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveRemoveDebugBEStateStackMsg, 0);
    mShowCACAssetNameHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveDrawCACAssetInfoMsg, 0);
    mReceiveClearDebugStateStackMsgHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveClearDebugStateStackMsg, 0);

    mFEDebugScreenNames.reserve(20);
    mBEStates.reserve(15);
    mHUDStates.reserve(10);

    // Requests of the Juice tool.

    mJuiceToPresHandle = mBroadcaster.AddHandler(this, &Presentation::ReceiveJuiceToPresMsg, 0);


    mChallengePresentation.GetChallengeReplayManager().AddPhotoReplayHandler();
    mChallengePresentation.GetChallengeReplayManager().AddFilmReplayHandler();

    SceneManagerSingleton::Get().Camera()->Init();
    SceneManagerSingleton::Get().AddEventHandlers();

    mDataSys.SetTimeController(new RealTimeController(mDataSys));


    NetworkSingleton::Get().UpdatePresentation(0.0f);

    mSkaterPresentation.GetObject().Init();
    mLivingWorldPresentation.GetObject().Init();
    mUnlockableManager.GetObject().Init();
}

/**
  \brief Shuts the presentation objects down, drops the scene's handlers and the Juice handler.
*/
// 0x82E56230
#line 167
Presentation::~Presentation()
{
    mUnlockableManager.GetObject().DeInit();
    mLivingWorldPresentation.GetObject().DeInit();
    mSkaterPresentation.GetObject().DeInit();
    mParticlePresentation.Purge();
    mRibbonPresentation.Purge();

    SceneManagerSingleton::Get().ReleaseEventHandlers();
    SceneManagerSingleton::Get().Camera()->Purge();


    mJuiceToPresHandle = NULL;


    XCORE_ASSERT(msInstance == this);

    msInstance = NULL;
}

/**
  \brief Whether the time controller is playing a replay.
*/
// 0x82E482E8
#line 186
bool Presentation::IsInReplay() const
{
    if (mDataSys.GetTimeController() == NULL)
        return false;

    return mDataSys.GetTimeController()->IsInReplay();
}

/**
  \brief Whether the camera presentation is in the shot editor.
*/
// 0x82E4BA78
#line 197
bool Presentation::IsInShotEditor() const
{
    return mCameraPresentation.GetObject().InShotEditor();
}

/**
  \brief Feeds the pads to the camera (the second pad drives the manual camera), the time
         controller and the scene.
  \param input        The first pad.
  \param secondInput  The second pad, or NULL.
*/
// 0x82E83690
#line 205
void Presentation::Input(Input::InputSK8 *input, Input::InputSK8 *secondInput)
{
    PROFILE_FUNCTION();

    Input::InputSK8 *cameraInput = (secondInput != NULL && mManualCamState == MCS_On) ? secondInput : input;
    mCameraPresentation.GetObject().Input(cameraInput, IsInReplay(), mManualCamState == MCS_Teleport, mSimulation);

    mDataSys.GetTimeController()->ReadInput(kUpdateTime, input, secondInput);
    SceneManagerSingleton::Get().UpdateInput();
}

/**
  \brief Hands the game's streamer controller to the data system.
*/
// 0x82E48388
#line 218
void Presentation::CreateStreamController()
{

    mDataSys.SetStreamerController(CreateGameStreamerController());
}

/**
  \brief Per-frame update: the deferred arena, the message queue (submissions are ignored while
         a replay plays), then the presentation objects.
  \param dT  Frame time in seconds.
*/
// 0x82E5CD70
#line 226
void Presentation::Update(float dT)
{
    PROFILE_SCOPE(PresentationUpdate);

    UpdateDeferredArena();

    {
        PROFILE_SCOPE(DataRestoreBroadCasterDispatch);

        if (IsInReplay())

            mDataSys.IgnoreSubmissions();





        mBroadcaster.Dispatch();
    }

    mCACPresentation.GetObject().StartMorphJobs();


    SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> >::Get().Update();


    mLivingWorldPresentation.GetObject().Update(dT);

    // The viewer only updates while the marquee preview runs.
    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetEnterMarqueePreviewMode())
        mViewerPresentation.Update();

    mTransitionPresentation.Update(dT);
    mParticlePresentation.Update(dT);
    mWorldPresentation.GetObject().Update(dT);
    mRibbonPresentation.Update(dT);

    NetworkSingleton::Get().UpdatePresentation(dT);

    mCACPresentation.GetObject().Update();
}

// 0x82E56708
#line 276
void Presentation::SyncLivingWorldAnim()
{
    PROFILE_FUNCTION();
    mLivingWorldPresentation.GetObject().SyncAnim();
}

// 0x82E56780
#line 282
void Presentation::DebugDraw()
{
    PROFILE_FUNCTION();
    mLivingWorldPresentation.GetObject().DebugDraw();
    mSkaterPresentation.GetObject().DebugDraw();
    mCACPresentation.GetObject().DebugDrawCAC();
    mVisualDirector.GetObject().GetPresState()->DebugDraw();
    mParticlePresentation.DebugDraw();
}

// 0x82E483F0
#line 295
void Presentation::GameLoad()
{
}

/**
  \brief Flushes the presentation objects' per-game data.
*/
// 0x82E4BA88
#line 302
void Presentation::GameUnload()
{
    mUnlockableManager.GetObject().Flush();
    mSkaterPresentation.GetObject().Flush(true);
    mParticlePresentation.Flush();
    mWorldPresentation.GetObject().Flush();
    mRibbonPresentation.Flush();
    mCACPresentation.GetObject().Flush();
    mLivingWorldPresentation.GetObject().Flush();
    mVisualDirector.GetObject().GetPresState()->Flush();
}

/**
  \brief cMsgSetManualCamState: switches the manual camera and the streamer controller that
         follows it (the camera's when the manual camera is on, the game's otherwise).
*/
// 0x82E4BB10
#line 317
void Presentation::ReceiveManualCamStateMsg(const cMsgSetManualCamState &msg)
{

    mManualCamState = static_cast<ManualCamState>(msg.GetManualCamState());
    mCameraPresentation.GetObject().SetManualCamMode(mManualCamState != MCS_Off);

    if (mManualCamState == MCS_Off)

        mDataSys.SetStreamerController(CreateGameStreamerController());

    else

        mDataSys.SetStreamerController(CreateCameraStreamerController());

}

/**
  \brief cMsgSetShotEditorState: enters or leaves the shot editor camera; the debug overlay is
         hidden while in it.
*/
// 0x82E54A98
#line 336
void Presentation::ReceiveShotEditorStateMsg(const cMsgSetShotEditorState &msg)
{

    mCameraPresentation.GetObject().SetShotEditorCamMode(msg.GetShotEditorState(), mSimulation);


    mDebugOverlayPresentation.GetObject().SetEnabled(!msg.GetShotEditorState());

}

// 0x82E5CF58
#line 350
void Presentation::ReceiveAddDebugFEScreenStackMsg(const cMsgAddDebugFEScreenStack &msg)
{

    mFEDebugScreenNames.push_back(msg.GetScreenName());
}

/**
  \brief cMsgRemoveDebugFEScreenStack: removes the named screen from the debug screen stack.
*/
// 0x82E54B08
#line 358
void Presentation::ReceiveRemoveDebugFEScreenStackMsg(const cMsgRemoveDebugFEScreenStack &msg)
{


    for (unsigned int i = 0; i < mFEDebugScreenNames.size(); ++i)
    {
        if (strcmp(mFEDebugScreenNames[i].c_str(), msg.GetScreenName().c_str()) == 0)
        {




            xcore::vector_eraseback(mFEDebugScreenNames, mFEDebugScreenNames.begin() + i);
        }
    }
}

/**
  \brief cMsgAddDebugBEStateStack: pushes a state on the debug HUD or back-end state stack.
*/
// 0x82E5CFF8
#line 374
void Presentation::ReceiveAddDebugBEStateStackMsg(const cMsgAddDebugBEStateStack &msg)
{


    if (msg.GetBEStateDebug().mIsHUD)

        mHUDStates.push_back(msg.GetBEStateDebug());
    else

        mBEStates.push_back(msg.GetBEStateDebug());

}

// 0x82E51718
#line 388
void Presentation::ReceiveClearDebugStateStackMsg(const cMsgClearDebugStateStack &msg)
{
    mHUDStates.clear();
    mBEStates.clear();
}

/**
  \brief cMsgRemoveDebugBEStateStack: removes the topmost entry of the state from the debug HUD or
         back-end state stack.
*/
// 0x82E51738
#line 392
void Presentation::ReceiveRemoveDebugBEStateStackMsg(const cMsgRemoveDebugBEStateStack &msg)
{
    eastl::vector<FE::BEStateDebug> *states;
    int index;

    if (msg.GetBEStateDebug().mIsHUD)
    {
        states = &mHUDStates;
        for (index = (int)mHUDStates.size() - 1; index >= 0; --index)
        {
            if (msg.GetBEStateDebug().mState == mHUDStates[index].mState)
                break;
        }
    }
    else
    {
        states = &mBEStates;
        for (index = (int)mBEStates.size() - 1; index >= 0; --index)
        {
            if (msg.GetBEStateDebug().mState == mBEStates[index].mState)
                break;
        }
    }

    if (index >= 0)
        xcore::vector_eraseback(*states, states->begin() + index);
}

/**
  \brief cMsgShowAssetName: the CAC asset fields DisplayFECACAssetName shows.
*/
// 0x82E483F8
#line 424
void Presentation::ReceiveDrawCACAssetInfoMsg(const cMsgShowAssetName &msg)
{
    FE::FEStringList assetInfo;    // unused (the binary still builds and destroys it)

    mFECACAssetAttribs = msg.GetAttribList();
}

/**
  \brief Draws the debug front-end screen stack, newest at the top.
*/
// 0x82E56820
#line 431
void Presentation::DisplayFEScreenNames()
{

    if (kbEnableFEScreenName)
    {
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);

        Render::cFont *font = Render::GfxMan->fontMan->GetDebugFont();
        font->SetColor(xcore::tRGBA::kPurple);
        font->SetDrawShadow(true);

        for (unsigned int i = mFEDebugScreenNames.size(); i != 0; --i)
            font->Printf(300.0f, (float)(600 - i * 20), "FE Stack[%d]: %s", i - 1, mFEDebugScreenNames[i - 1].c_str());

        font->SetDrawShadow(false);
    }
}

/**
  \brief Draws the debug back-end and HUD state stacks, newest at the top.
*/
// 0x82E569D0
#line 453
void Presentation::DisplayBEStateNames()
{

    if (kbEnableBEStateName)
    {
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);

        Render::cFont *font = Render::GfxMan->fontMan->GetDebugFont();
        font->SetColor(xcore::tRGBA::kOrange);
        font->SetDrawShadow(true);

        for (unsigned int i = mBEStates.size(); i != 0; --i)
            font->Printf(300.0f, (float)(280 - i * 20), "BE Stack[%d]: %s (Substate: %d)", i - 1, gBEStateNames[mBEStates[i - 1].mState], mBEStates[i - 1].mSubState);

        for (unsigned int i = mHUDStates.size(); i != 0; --i)
            font->Printf(300.0f, (float)(110 - i * 20), "HUD Stack[%d]: %s (Substate: %d)", i - 1, gBEStateNames[mHUDStates[i - 1].mState], mHUDStates[i - 1].mSubState);

        font->SetDrawShadow(false);
    }
}

/**
  \brief Draws the CAC asset fields (cMsgShowAssetName) at the console-variable position.
*/
// 0x82E56D48
#line 481
void Presentation::DisplayFECACAssetName()
{

    int numStrings = mFECACAssetAttribs.Size();

    if (numStrings > 0)
    {
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);

        Render::cFont *font = Render::GfxMan->fontMan->GetDebugFont();
        font->SetColor(xcore::tRGBA::kOrange);
        font->SetDrawShadow(true);

        int x = kDrawCACAssetName_X;
        int y = kDrawCACAssetName_Y;
        int yStep = kDrawCACAssetName_YStep;
        FE::FEString attrStr;
        for (int i = 0; i < numStrings; ++i)
        {
            mFECACAssetAttribs.GetString(attrStr, i);
            font->Printf((float)x, (float)y, "%s", attrStr.c_str());
            y += yStep;
        }

        font->SetDrawShadow(false);
    }
}

// 0x82E51958
#line 508
void Presentation::DisplayNISState()
{
    if (kbEnableNISState)

        SceneManagerSingleton::Get().DisplayNISState();

}

// 0x82E48480
#line 518
void Presentation::ReceiveFEMusicStateChangeMsg(const cMsgFEMusicStateChange &msg)
{
}

// 0x82E519E8
#line 524
void Presentation::ReceiveEnableDirectionIndicatorMsg(const cMsgEnableDirectionIndicator &msg)
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetDirectionIndicator().ReceiveMessage(msg);
}

// 0x82E48488
#line 529
void Presentation::ReceiveDataSysResetSystemMsg(const cMsgDataSysResetSystem &msg)
{
    Get()->GetDataSys().ResetSystem();
}

// 0x82E484B0
#line 534
void Presentation::ReceiveSetDSSTWaterMarking(const cMsgSetDSSTWaterMarking &msg)
{
    Render::RenderMan::Get()->GetPostFX().SetDownSampledWaterMarkEnabled(msg.GetUseWaterMark());
}

/**
  \brief Registers a loaded arena's assets: textures, mini-map tiles, materials, enviro instances
         (unlockable locations), ribbons, waypoints and depth maps.
  \param assetID  The arena's asset ID (unused).
  \param arena    The arena's assets.
*/
// 0x82E54C30
#line 541
void Presentation::RegArena(assman::cAssetID assetID, cArena *arena)
{
    mArenaStatsMan.AddArena(arena);


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_Texture); it.Asset() != NULL; it.Next(kAssetType_Texture))

        Render::RenderMan::Get()->AddTexture(it.Asset()->AssetID());


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_MiniMapTexture); it.Asset() != NULL; it.Next(kAssetType_MiniMapTexture))
    {
        Render::RenderMan::Get()->AddTexture(it.Asset()->AssetID());

        float x, y;
        if (GameAssetManagerSingleton::Get().GetMinimapAssetPosition(it.Asset()->AssetID(), x, y))
        {
            FE::FrontEndManager &frontEnd = FrontEndManagerSingleton::Instance();
            FE::FrontEndMiniMap &miniMap = *frontEnd.GetMiniMap();   // 10/10 (HUD2): HUD::MiniMap &miniMap = static_cast<HUD::MiniMap &>(frontEnd.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap));

            miniMap.AddTileAsset(it.Asset()->AssetID(), (int)x, (int)y);
        }
    }


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_Material); it.Asset() != NULL; it.Next(kAssetType_Material))

        Render::GfxMan->AddMaterial(it.Asset()->AssetObject<pegasus::tRMaterialData>());


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_EnviroInstance); it.Asset() != NULL; it.Next(kAssetType_EnviroInstance))

        mUnlockableManager.GetObject().GetUnlockableLocationMan().AddEnviroInstance(it.Asset()->AssetObject<pegasus::tInstance>());


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_Ribbon); it.Asset() != NULL; it.Next(kAssetType_Ribbon))

        mRibbonPresentation.AddInstance(it.Asset()->AssetID());


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WaypointData); it.Asset() != NULL; it.Next(kAssetType_WaypointData))

        mParticlePresentation.GetWaypointManager().AddWaypointData(it.Asset()->AssetID());


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_DepthMapData); it.Asset() != NULL; it.Next(kAssetType_DepthMapData))
    {
        pegasus::tDepthMapCPUData *depthMap = GameAssetManagerSingleton::Get().GetRegistryObject<pegasus::tDepthMapCPUData>(it.Asset()->AssetID());
        Render::RenderMan::Get()->GetWorldShadowMan()->AddPegasusType(depthMap);
    }
}

/**
  \brief Queues an arena to register over several updates (UpdateDeferredArena); only one can
         be pending.
  \param assetID   The arena's asset ID (unused).
  \param arena     The arena's assets.
  \param callback  Told (with an invalid asset ID) once every asset is registered.
*/
// 0x82E51A70
#line 597
void Presentation::RegDeferredArena(assman::cAssetID assetID, cArena *arena, assman::cAssetRequestCallback *callback)
{
    XCORE_ASSERT(mDeferredArena == NULL);
    XCORE_ASSERT(mDeferredArenaCallback == NULL);
    XCORE_ASSERT(mDeferredArenaState == eDeferredArenaState_Done);
    XCORE_ASSERT(mDeferredArenaEnviroInstances.empty());

    mDeferredArena = arena;
    mDeferredArenaCallback = callback;
    mDeferredArenaState = eDeferredArenaState_DeferredArenaAdded;
}

// 0x82E4BBB0
#line 612
void Presentation::FlushDeferredArenas()
{
    mUnlockableManager.GetObject().GetUnlockableLocationMan().FlushEnviroQueue();
}

/**
  \brief Registers the deferred arena (RegDeferredArena) in steps: textures, mini-map tiles,
         materials and the enviro instances' queue at once; then the queued enviro instances, a
         few per update; then ribbons, waypoints and depth maps, after which the callback is told.
*/
// 0x82E59578
#line 621
void Presentation::UpdateDeferredArena()
{


    switch (mDeferredArenaState)
    {
    case eDeferredArenaState_DeferredArenaAdded:
    case eDeferredArenaState_ProcessPreWorldEntities:
    {
        for (cAssetList::cTypeIterator it = mDeferredArena->Begin(kAssetType_Texture); it.Asset() != NULL; it.Next(kAssetType_Texture))

            Render::RenderMan::Get()->AddTexture(it.Asset()->AssetID());


        for (cAssetList::cTypeIterator it = mDeferredArena->Begin(kAssetType_MiniMapTexture); it.Asset() != NULL; it.Next(kAssetType_MiniMapTexture))
        {
            Render::RenderMan::Get()->AddTexture(it.Asset()->AssetID());

            float x, y;
            if (GameAssetManagerSingleton::Get().GetMinimapAssetPosition(it.Asset()->AssetID(), x, y))
            {
                FE::FrontEndManager &frontEnd = FrontEndManagerSingleton::Instance();
                FE::FrontEndMiniMap &miniMap = *frontEnd.GetMiniMap();   // 10/10 (HUD2): HUD::MiniMap &miniMap = static_cast<HUD::MiniMap &>(frontEnd.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap));

                miniMap.AddTileAsset(it.Asset()->AssetID(), (int)x, (int)y);
            }
        }


        for (cAssetList::cTypeIterator it = mDeferredArena->Begin(kAssetType_Material); it.Asset() != NULL; it.Next(kAssetType_Material))

            Render::GfxMan->AddMaterial(it.Asset()->AssetObject<pegasus::tRMaterialData>());

#line 654
        XCORE_ASSERT(mDeferredArenaEnviroInstances.empty());
        for (cAssetList::cTypeIterator it = mDeferredArena->Begin(kAssetType_EnviroInstance); it.Asset() != NULL; it.Next(kAssetType_EnviroInstance))

            mDeferredArenaEnviroInstances.push(it.Asset()->AssetObject<pegasus::tInstance>());

#line 660
        XCORE_PRINT("Asset", "Number of world presentation entities: %d\n", mDeferredArenaEnviroInstances.size());

        mDeferredArenaState = eDeferredArenaState_ProcessWorldEntities;
    }
        // fall through


    case eDeferredArenaState_ProcessWorldEntities:
    {
        bool allQueued = false;

        for (unsigned int count = 0; count < kDeferredEnviroInstancesPerUpdate; ++count)
        {
            if (mDeferredArenaEnviroInstances.empty())
            {
                mDeferredArenaState = eDeferredArenaState_ProcessPostWorldEntities;
                allQueued = true;
                break;
            }





            pegasus::tInstance *instance = mDeferredArenaEnviroInstances.front();
            mDeferredArenaEnviroInstances.pop();
            mUnlockableManager.GetObject().GetUnlockableLocationMan().AddEnviroInstanceToQueue(instance);
        }




        if (!allQueued)
            break;
    }
        // fall through




    case eDeferredArenaState_ProcessPostWorldEntities:
    {
#line 692
        XCORE_ASSERT(mDeferredArenaEnviroInstances.empty());

        for (cAssetList::cTypeIterator it = mDeferredArena->Begin(kAssetType_Ribbon); it.Asset() != NULL; it.Next(kAssetType_Ribbon))

            mRibbonPresentation.AddInstance(it.Asset()->AssetID());


        for (cAssetList::cTypeIterator it = mDeferredArena->Begin(kAssetType_WaypointData); it.Asset() != NULL; it.Next(kAssetType_WaypointData))

            mParticlePresentation.GetWaypointManager().AddWaypointData(it.Asset()->AssetID());


        for (cAssetList::cTypeIterator it = mDeferredArena->Begin(kAssetType_DepthMapData); it.Asset() != NULL; it.Next(kAssetType_DepthMapData))
        {
            pegasus::tDepthMapCPUData *depthMap = GameAssetManagerSingleton::Get().GetRegistryObject<pegasus::tDepthMapCPUData>(it.Asset()->AssetID());
            Render::RenderMan::Get()->GetWorldShadowMan()->AddPegasusType(depthMap);
        }


        mDeferredArenaState = eDeferredArenaState_Done;
        mDeferredArenaCallback->OnComplete(assman::cAssetID());


        mDeferredArena = NULL;
        mDeferredArenaCallback = NULL;
        break;
    }

    case eDeferredArenaState_Done:
        break;

    default:
#line 721
        XCORE_ASSERT(0);
        break;
    }
}

/**
  \brief Unregisters an arena's assets (the reverse of RegArena).
  \param arena  The arena's assets.
*/
// 0x82E551A0
#line 728
void Presentation::DRegArena(cArena *arena)
{
    mArenaStatsMan.RemoveArena(arena);


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_Ribbon); it.Asset() != NULL; it.Next(kAssetType_Ribbon))
        mRibbonPresentation.RemInstance(it.Asset()->AssetID());

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WaypointData); it.Asset() != NULL; it.Next(kAssetType_WaypointData))

        mParticlePresentation.GetWaypointManager().RemWaypointData(it.Asset()->AssetID());


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_EnviroInstance); it.Asset() != NULL; it.Next(kAssetType_EnviroInstance))

        mUnlockableManager.GetObject().GetUnlockableLocationMan().RemEnviroInstance(it.Asset()->AssetObject<pegasus::tInstance>());


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_Material); it.Asset() != NULL; it.Next(kAssetType_Material))
        Render::GfxMan->RemMaterial(it.Asset()->AssetObject<pegasus::tRMaterialData>());

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_Texture); it.Asset() != NULL; it.Next(kAssetType_Texture))
        Render::RenderMan::Get()->RemTexture(it.Asset()->AssetID());

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_MiniMapTexture); it.Asset() != NULL; it.Next(kAssetType_MiniMapTexture))
    {
        Render::RenderMan::Get()->RemTexture(it.Asset()->AssetID());

        float x, y;
        if (GameAssetManagerSingleton::Get().GetMinimapAssetPosition(it.Asset()->AssetID(), x, y))
        {
            FE::FrontEndManager &frontEnd = FrontEndManagerSingleton::Instance();
            FE::FrontEndMiniMap &miniMap = *frontEnd.GetMiniMap();   // 10/10 (HUD2): HUD::MiniMap &miniMap = static_cast<HUD::MiniMap &>(frontEnd.GetHUDManager2().GetHUD(HUD::eHUDComponent_MiniMap));

            miniMap.RemoveTileAsset((int)x, (int)y);
        }
    }


    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_DepthMapData); it.Asset() != NULL; it.Next(kAssetType_DepthMapData))
    {
        pegasus::tDepthMapCPUData *depthMap = GameAssetManagerSingleton::Get().GetRegistryObject<pegasus::tDepthMapCPUData>(it.Asset()->AssetID());
        Render::RenderMan::Get()->GetWorldShadowMan()->RemovePegasusType(depthMap);
    }
}

// 0x82E484F0
#line 778
void Presentation::RegRecipe(Schema::CharacterSchema *recipe, __int64 remoteId)
{
    // Empty in the shipped game.
}

// 0x82E484F8
#line 813
void Presentation::DRegRecipe(Schema::CharacterSchema *recipe)
{
}

/**
  \brief cMsgRenderAndMorphCharacter: adds a character recipe to the CAC presentation with its
         head and body morphs.
*/
// 0x82E51B60
#line 817
void Presentation::ReceiveRenderAndMorphCharacterMsg(const cMsgRenderAndMorphCharacter &msg)
{

    Schema::CharacterSchema *recipe = GameAssetManagerSingleton::Get().GetRegistryObject<Schema::CharacterSchema>(msg.GetRecipeID());
    if (recipe == NULL)
    {
        XCORE_SPAM("Recipe not found that's a problem");
        return;
    }

    mCACPresentation.GetObject().AddRecipeAndMorph(recipe, msg.GetvMorphInfoHead(), msg.GetvMorphInfoBody(), msg.GetTransformation(), msg.GetCmd());
    mCACPresentation.GetObject().Update();
}

/**
  \brief cMsgRenderCharacter: renders a character recipe in the marquee viewer (marquee preview)
         or the CAC presentation.
*/
// 0x82E51CE8
#line 832
void Presentation::ReceiveRenderCharacterMsg(const cMsgRenderCharacter &msg)
{
    Schema::CharacterSchema *recipe = GameAssetManagerSingleton::Get().GetRegistryObject<Schema::CharacterSchema>(msg.GetRecipeID());
    if (recipe == NULL)
    {
        XCORE_SPAM("Recipe not found that's a problem");
        return;
    }





    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetEnterMarqueePreviewMode())

        mViewerPresentation.UpdateRecipe(recipe, msg.GetRecipeType(), msg.GetTransformation(), msg.GetCommand());

    else

        mCACPresentation.GetObject().UpdateRecipe(recipe, msg.GetRecipeType(), msg.GetTransformation(), msg.GetCommand());
}

// 0x82E48500
#line 859
void Presentation::ReceiveRemoveCharacterMsg(const cMsgRemoveCharacter &msg)
{
}

// 0x82E4BBC0
#line 866
void Presentation::ReceiveMorphCACAssetMsg(const cMsgMorphAsset &msg)
{
    mCACPresentation.GetObject().MorphAssets(msg.GetRecipeID(), msg.GetvMorphInfo());
}

/**
  \brief cMsgUseCaCAsSkater: finishes the CAC character and registers its recipe as the skater's.
*/
// 0x82E4BC30
#line 873
void Presentation::ReceiveUseCaCAsSkaterMsg(const cMsgUseCaCAsSkater &msg)
{
    mCACPresentation.GetObject().FinalizeCAC(msg.GetRecipeID());
    mCACPresentation.GetObject().Flush();
    mSkaterPresentation.GetObject().RegRecipe(msg.GetRecipeID(), msg.GetPeerID());
}

// 0x82E48508
#line 882
void Presentation::ReceiveSetRenderModeMsg(const cMsgSetRenderMode &msg)
{
    Render::RenderMan::Get()->SetRenderMode(msg.GetRenderMode());
}

// 0x82E48548
#line 887
void Presentation::ReceivePresentationTransitionStartMsg(const cMsgPresentationTransitionStart &msg)
{
    mTransitionPresentation.StartTransition(msg.GetVisualTransitionType(), msg.GetVisualTransitionDirection());
}

// 0x82E4BC88
#line 892
void Presentation::ReceiveAllowObserverCamMsg(const cMsgAllowObserverCam &msg)
{
    mCameraPresentation.GetObject().EnableObserverCam(msg.GetAllow());
}

// 0x82E48560
#line 899
void Presentation::ReceiveSwitchCACAssetMsg(const cMsgSwitchAsset &msg)
{
}

/**
  \brief cMsgJuiceToPres: runs a request of the Juice tool on the presentation thread: camera
         queries and commands (answered by SkateJuiceMessaging by message id) and the Juice debug
         lines and texts. The matrix value carries vectors (its x axis a position or offset).
  \param msg  The request.
*/
// 0x82E51E38
#line 910
void Presentation::ReceiveJuiceToPresMsg(const cMsgJuiceToPres &msg)
{
    switch (msg.GetMsgType())
    {
    case Juice::JuiceMessaging::kSET_PRES_FPS_EVENTS:
        TheSkateJuiceMessaging::Get().SetEnableFpsEvents(msg.GetMsgId(), msg.GetMsgType(), msg.GetIntValue(), msg.GetStringValue());
        break;
    case Juice::JuiceMessaging::kGET_CAMERA_POSITION:
        TheSkateJuiceMessaging::Get().GetCameraPosition(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_CAMERA_POSITION:
        Get()->GetCameraPresentation().SetManualCameraData(msg.GetMatrix44AffineValue());
        break;
    case Juice::JuiceMessaging::kENABLE_FREE_CAMERA:
        TheSkateJuiceMessaging::Get().EnableFreeCamera(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kDISABLE_FREE_CAMERA:
        TheSkateJuiceMessaging::Get().DisableFreeCamera(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_CAMERA_ON_SKATER:
    {
        // Points the manual camera, from where it is, at the local skater's hips raised by the
        // matrix value's x axis x.
        SkaterPresentation &skaterPresentation = Get()->GetSkaterPresentation();
        rw::math::vpu::Vector3 target = skaterPresentation.GetHipsPos(skaterPresentation.GetLocalPlayerIndex());
        rw::math::vpu::Matrix44Affine offset = msg.GetMatrix44AffineValue();
        target.SetY(target.GetY() + offset.GetX().GetX());

        CameraPresentation &cameraPresentation = Get()->GetCameraPresentation();
        float fov = cameraPresentation.GetFOVY();
        rw::math::vpu::Matrix44Affine cameraMatrix = cameraPresentation.GetMatrix();
        rw::math::vpu::Vector3 position(cameraMatrix.GetW().GetX(), cameraMatrix.GetW().GetY(), cameraMatrix.GetW().GetZ());

        rw::math::vpu::Vector3 heading = rw::math::vpu::Normalize(target - position);
        rw::math::vpu::Vector3 side = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), heading));
        rw::math::vpu::Vector3 up = rw::math::vpu::Cross(heading, side);
        cameraPresentation.JuiceSetManualCameraData(position, side, up, heading, fov);
        break;
    }
    case Juice::JuiceMessaging::kSET_CAMERA_ON_PED:
        TheSkateJuiceMessaging::Get().SetCameraOnPed(msg.GetMsgId(), msg.GetMatrix44AffineValue().GetX());
        break;
    case Juice::JuiceMessaging::kGET_HIP_POSITION:
        TheSkateJuiceMessaging::Get().GetHipPosition(msg.GetMsgId());
        break;
    case Juice::JuiceMessaging::kSET_DEBUG_CAMERA_INFO:
        TheSkateJuiceMessaging::Get().SetDebugCameraInfo(msg.GetMsgId(), msg.GetIntValue());
        break;
    case Juice::JuiceMessaging::kENABLE_DEBUG_DRAWING:
        TheJuiceSkatePresManager::Get().GetJuiceDebugDraw()->SetEnableDebugDraw(msg.GetIntValue() == 1);
        break;
    case Juice::JuiceMessaging::kADD_DEBUG_LINE:
    {
        // The line runs from the matrix value's x axis to its y axis.
        rw::math::vpu::Matrix44Affine line = msg.GetMatrix44AffineValue();
        TheJuiceSkatePresManager::Get().GetJuiceDebugDraw()->GetJuiceDebugLines()->Add(line.GetX(), line.GetY(), msg.GetIntValue());
        break;
    }
    case Juice::JuiceMessaging::kCLEAR_DEBUG_LINES:
        TheJuiceSkatePresManager::Get().GetJuiceDebugDraw()->GetJuiceDebugLines()->Clear();
        break;
    case Juice::JuiceMessaging::kADD_DEBUG_TEXT:
    {
        // The text goes at the screen position in the matrix value's x axis x and y.
        Juice::JuiceMessaging::JuiceString text = msg.GetStringValue();
        rw::math::vpu::Matrix44Affine position = msg.GetMatrix44AffineValue();
        TheJuiceSkatePresManager::Get().GetJuiceDebugDraw()->GetJuiceDebugTexts()->Add((int)position.GetX().GetX(), (int)position.GetX().GetY(), text.GetString(), msg.GetIntValue());
        break;
    }
    case Juice::JuiceMessaging::kCLEAR_DEBUG_TEXTS:
        TheJuiceSkatePresManager::Get().GetJuiceDebugDraw()->GetJuiceDebugTexts()->Clear();
        break;
    default:
        break;
    }
}

} // namespace Sk8
