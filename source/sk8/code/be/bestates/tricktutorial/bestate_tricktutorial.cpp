// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_TrickTutorial: the trick book screen, which lists the tricks of a category and difficulty
/// and has a skater demonstrate the selected one.

#include "bestate_tricktutorial.h"

#include "be/be_tricks.h"
#include "be/bestates/bestate_manager.h"
#include "challenge/progressionmanager.h"
#include "EASTL/sort.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "generated/eventsys/messages/cmsgsetrendermode.h"
#include "generated/eventsys/messages/cmsgsetscenecharacterviewanim.h"
#include "generated/eventsys/messages/cmsgsetscenecharacterviewmode.h"
#include "presentation/presentation.h"
#include "score/trickdatabase.h"
#include "score/trickscoringsettings.h"

namespace Sk8 {

const Schema::eMarqueeRecipe BackEndState_TrickTutorial::mTTCharacterID = Schema::eMarqueeRecipe_a_hero_skater;



/// Orders the trick list by the trick book's sorting index.
// 0x83906A50
bool SortTricks::operator()(const BackEndState_TrickTutorial::sTrickDetail trick1, const BackEndState_TrickTutorial::sTrickDetail trick2) const
{
    return trick1.sortValue < trick2.sortValue;
}



// 0x838D3630
BackEndState_TrickTutorial::~BackEndState_TrickTutorial()
{
    // Nothing to release here: OnLeave shuts the camera down.






















}
/// Switches the scene to the full screen character view, opens the trick book and sets up its camera.
// 0x838D3668
void BackEndState_TrickTutorial::OnEnter()
{
    rw::core::stdc::StringCopy(mLastSelectedTrickName, "NONE");

    mVisibleTricksOffset = 0;
    mNumTricksDisplayed = 0;
    mStatus = eTrickTutorialStatus_LoadingCharacter;
    mPopSelfAfterUnload = false;

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.EnableRenderBackground(true);

    cMsgSetRenderMode msgRenderMode(Render::eRenderModeFullScreenFE);
    msgRenderMode.SetRenderMode(Render::eRenderModeFullScreenFE);
    Presentation::Get()->GetBroadcaster().SendMsg(msgRenderMode);

    cMsgSetSceneCharacterViewMode enableCharacter(true);
    Presentation::Get()->GetBroadcaster().SendMsg(enableCharacter);

    OpenScreen(FE::eSk8FEScreenState_TrickTutorial, NULL);





    XCORE_ASSERT_MSG(mCamera == NULL, "Trick Tutorial camera not unloaded properly on last use. Memory leak occurs right here.");
    mCamera = new (kMemCategory_FE, "BESTATE_TrickTutorial", 1) FE::FECamera();

    mCamera->Start();
    mCamera->SetFOV(66.0f);
    mCamera->SetPosition(rw::math::vpu::Vector3(4.0f, 1.0f, -2.0f));
    mCamera->SetRotation(-0.4f);
    mCamera->SetPitch(10.0f);
    mCamera->SetNearPlane(0.05f);
    mCamera->UpdateCameraPosition();

    mAnimChangeTimer = kANIMCHANGETIMEOUT;
}
/// Switches the scene back, shuts the camera and the screen down and tells the progression the trick book
/// was seen.
// 0x838D38C0
void BackEndState_TrickTutorial::OnLeave()
{











    mStatus = eTrickTutorialStatus_Idle;

    mPopSelfAfterUnload = false;

    cMsgSetRenderMode msgRenderMode(Render::eRenderMode3DScene);
    msgRenderMode.SetRenderMode(Render::eRenderMode3DScene);
    Presentation::Get()->GetBroadcaster().SendMsg(msgRenderMode);

    ShutdownCamera();
    CloseScreen(false);

    cMsgSetSceneCharacterViewMode enableCharacter(false);
    Presentation::Get()->GetBroadcaster().SendMsg(enableCharacter);

    cMsgProgressActionDone msgActionDone(cProgressionManager::eActionType_Screen);
    TheSimulation::Get().GetBroadcaster().SendMsg(msgActionDone);
}

// 0x838D39B0
void BackEndState_TrickTutorial::OnLoaded()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.EnableRenderBackground(false);
}

// 0x838D39E8
void BackEndState_TrickTutorial::OnUpdate(unsigned int dT)
{
    switch (mStatus)
    {
    case eTrickTutorialStatus_LoadingCharacter:
        {


            mStatus = eTrickTutorialStatus_Idle;
        }





        break;
    case eTrickTutorialStatus_Idle:
        {
            if (mAnimChangeTimer > 0.0f) mAnimChangeTimer -= dT;
            int cmp = rw::core::stdc::StringCompare(mSelectedTrickName, mLastSelectedTrickName);
            if (mAnimChangeTimer <= 0.0f && cmp != 0)
            {

                cMsgSetSceneCharacterViewAnim anim(mSelectedTrickName);
                Presentation::Get()->GetBroadcaster().SendMsg(anim);

                rw::core::stdc::StringCopy(mLastSelectedTrickName, mSelectedTrickName);


                mAnimChangeTimer = kANIMCHANGETIMEOUT;
            }
        }
        break;

    case eTrickTutorialStatus_UnloadingCharacter:
        {










            mStatus = eTrickTutorialStatus_Unloaded;
            if (mPopSelfAfterUnload)
            {
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Get().PopState();
            }
        }
        break;
    }



}
// 0x838D3B68
bool BackEndState_TrickTutorial::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return true;
}
// 0x838D3B80
bool BackEndState_TrickTutorial::OnMenuGetItemCheckBoxEnabled(int menuId, int index)
{
    return true;
}
// 0x838D3B98
bool BackEndState_TrickTutorial::OnMenuGetItemCheckBoxState(int menuId, int index)
{

    if (mNumTricksDisplayed <= 0)
        return false;


    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, 0);

    if (mVisibleTricksOffset + index >= mNumTricksDisplayed)
        return false;


    return mTrickCheckBoxStates[mVisibleTricksOffset + index];
}

// 0x838D3C38
bool BackEndState_TrickTutorial::OnMenuGetItemEnabled(int menuId, int index)
{
    return true;
}
// 0x838D3C50
void BackEndState_TrickTutorial::UnloadCharacter()
{
    mStatus = eTrickTutorialStatus_UnloadingCharacter;
}
// 0x838D3C68
void BackEndState_TrickTutorial::ShutdownCamera()
{
    if (mCamera != NULL)
    {
        mCamera->Quit();
        delete mCamera;
        mCamera = NULL;
    }
}
// 0x838D3D00
void BackEndState_TrickTutorial::GetTrickDetails(int category, int difficulty, eastl::vector<BackEndState_TrickTutorial::sTrickDetail,eastl::allocator> &tricks)
{

    Score::ETrickType categoryType = Score::eTrickTypeNone;
    switch (category)
    {
    case 0:
        categoryType = Score::eTrickTypeFlip;
        break;
    case 1:
        categoryType = Score::eTrickTypeGrind;
        break;
    case 2:
        categoryType = Score::eTrickTypeGrab;
        break;
    }

    int diffType = difficulty;
    if (diffType > Score::eTrickDifficultyNone)
        diffType = Score::eTrickDifficultyNone;

    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    int totalNumTricks = SingletonHolder<Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Score::TrickDatabase> >::Get().GetNumTricksInAttribulator();
    Score::TrickScoringSettings settings;

    for (int n = 0; n < kMaxTricksDisplayed; n++)
    {
        mTrickCheckBoxStates[n] = false;
    }
    mNumTricksDisplayed = 0;

    for (int i = 0; i < totalNumTricks; i++)
    {
        settings.Set(i);

        if (categoryType == settings.GetTrickTutorialType() && diffType == settings.GetDifficulty())
        {
            sTrickDetail detail;
            detail.name = settings.GetTrickName();
            detail.nameHal = settings.GetTrickNameHal();
            detail.descHal = settings.GetTrickDescriptionHal();
            detail.type = settings.GetTrickType();
            detail.difficulty = settings.GetDifficulty();
            detail.attemptCount = pTrickBE->GetTrickAttemptCount(detail.name);
            detail.successCount = pTrickBE->GetTrickSuccessCount(detail.name);
            detail.wipeoutCount = pTrickBE->GetTrickWipeoutCount(detail.name);
            detail.locked = pTrickBE->GetTrickLocked(detail.name);
            const Score::ETrickInput *buttonInputs = settings.GetTrickInputs();
            const Score::ETrickInput *buttonInputsGoofy = settings.GetTrickInputsGoofy();
            for (int k = 0; k < KMaxTrickButtonInputs; k++)
            {
                detail.inputs[k] = buttonInputs[k];
                detail.inputsGoofy[k] = buttonInputsGoofy[k];
            }
            detail.sortValue = settings.GetTrickBookSortingIndex();

            tricks.push_back(detail);
        }
    }


    eastl::sort(tricks.begin(), tricks.end(), SortTricks());

    for (unsigned int i = 0; i < tricks.size(); i++)
    {

        XCORE_PRINT("FE", "trick name = %s, sorting value = %d\n", tricks[i].name, tricks[i].sortValue);

        // A landed trick gets its check box.
        mTrickCheckBoxStates[mNumTricksDisplayed++] = (tricks[i].successCount > 0);
    }

}
// 0x838D40A0
void BackEndState_TrickTutorial::SetNewTrickName(const char *trickname)
{
    rw::core::stdc::StringCopy(mSelectedTrickName, trickname);
}

/// Unloads the demonstration skater; OnUpdate pops the state once it is gone.
// 0x838D40D8
void BackEndState_TrickTutorial::PopSelf()
{
    mStatus = eTrickTutorialStatus_UnloadingCharacter;
    mPopSelfAfterUnload = true;
}
// 0x838D40F8
bool BackEndState_TrickTutorial::IsInputEnabled()
{





    return IsScreenReady();
}

} // namespace Sk8
