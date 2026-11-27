// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_PartyPlay: the party play setup (number of players, controllers, skaters, game, location).

#include "bestate_partyplay.h"

#include "be/be_eastereggs.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/be_unlockables.h"
#include "be/bestates/bestate_manager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "juice/juicehookmanager.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "recipes/marqueeskaterloader.h"
#include "sim/sim.h"

namespace Sk8 {

// The skater list is the marquee skaters (indices 0 to mTotalMarqueeSkater - 1) followed by the pros.
BackEndState_PartyPlay::tProSkaterItem BackEndState_PartyPlay::mProSkaters[] =
{
    { "ID_COMMON_ALEX_CHALMERS",   "source/images/players/photo_pro_chalmers.swf",  true, false, Schema::eMarqueeRecipe_alex_chalmers },
    { "ID_COMMON_ALI_BOULALA",     "source/images/players/photo_pro_boulala.swf",   true, false, Schema::eMarqueeRecipe_ali_boulala },
    { "ID_COMMON_CHRIS_COLE",      "source/images/players/photo_pro_cole.swf",      true, false, Schema::eMarqueeRecipe_chris_cole },
    { "ID_COMMON_CHRIS_HASLAM",    "source/images/players/photo_pro_haslam.swf",    true, false, Schema::eMarqueeRecipe_chris_haslam },
    { "ID_COMMON_COLIN_MACKAY",    "source/images/players/photo_pro_mackay.swf",    true, false, Schema::eMarqueeRecipe_colin_mckay },
    { "ID_COMMON_DANNY_WAY",       "source/images/players/photo_pro_way.swf",       true, true,  Schema::eMarqueeRecipe_danny_way },
    { "ID_COMMON_DENNIS_BUSENTIZ", "source/images/players/photo_pro_busenitz.swf",  true, false, Schema::eMarqueeRecipe_dennis_busenitz },
    { "ID_COMMON_JASON_DILL",      "source/images/players/photo_pro_dill.swf",      true, true,  Schema::eMarqueeRecipe_jason_dill },
    { "ID_COMMON_JERRY_HSU",       "source/images/players/photo_pro_hsu.swf",       true, false, Schema::eMarqueeRecipe_jerry_hsu },
    { "ID_COMMON_JOHN_RATTRAY",    "source/images/players/photo_pro_rattray.swf",   true, false, Schema::eMarqueeRecipe_john_rattray },
    { "ID_COMMON_GONZ",            "source/images/players/photo_pro_gonz.swf",      true, false, Schema::eMarqueeRecipe_mark_gonzales },
    { "ID_COMMON_MIKE_CARROLL",    "source/images/players/photo_pro_carroll.swf",   true, true,  Schema::eMarqueeRecipe_mike_carroll },
    { "ID_COMMON_PAT_DUFFY",       "source/images/players/photo_pro_duffy.swf",     true, false, Schema::eMarqueeRecipe_pat_duffy },
    { "ID_COMMON_PAUL_RODRIGUEZ",  "source/images/players/photo_pro_rodriguez.swf", true, true,  Schema::eMarqueeRecipe_paul_rodriguez },
    { "ID_COMMON_PJ_LADD",         "source/images/players/photo_pro_ladd.swf",      true, false, Schema::eMarqueeRecipe_pj_ladd },
    { "ID_COMMON_ROB_DYRDEK",      "source/images/players/photo_pro_dyrdek.swf",    true, false, Schema::eMarqueeRecipe_rob_dyrdek },
    { "ID_COMMON_RYAN_GALLANT",    "source/images/players/photo_pro_gallant.swf",   true, false, Schema::eMarqueeRecipe_rhyan_gallant },
    { "ID_COMMON_RYAN_SMITH",      "source/images/players/photo_pro_smith.swf",     true, false, Schema::eMarqueeRecipe_ryan_smith },
    { "ID_COMMON_TERRY_KENNEDY",   "source/images/players/photo_pro_kennedy.swf",   true, false, Schema::eMarqueeRecipe_terry_kennedy }
};

BackEndState_PartyPlay::tMarqueeSkaterItem BackEndState_PartyPlay::mMarqueeSkaters[] =
{
    { "ID_MARQUEE_SHINGO",  "IP_shingo",  "source/images/players/photo_pro_ip_shingo.swf",  false, Schema::eMarqueeRecipe_ip_shingo },
    { "ID_MARQUEE_ERIC",    "ip_eric",    "source/images/players/photo_pro_ip_eric.swf",    false, Schema::eMarqueeRecipe_ip_eric },
    { "ID_MARQUEE_JOEL",    "ip_joel",    "source/images/players/photo_pro_ip_joel.swf",    false, Schema::eMarqueeRecipe_ip_joel },
    { "ID_MARQUEE_FABIO",   "ip_fabio",   "source/images/players/photo_pro_ip_fabio.swf",   false, Schema::eMarqueeRecipe_ip_fabio },
    { "ID_MARQUEE_FREEWAY", "ip_freeway", "source/images/players/photo_pro_ip_freeway.swf", false, Schema::eMarqueeRecipe_ip_freeway },
    { "ID_MARQUEE_SAMMY",   "ip_sammy",   "source/images/players/photo_pro_ip_sammy.swf",   false, Schema::eMarqueeRecipe_ip_sammy },
    { "ID_MARQUEE_MIKE",    "ip_mike",    "source/images/players/photo_pro_ip_mike.swf",    false, Schema::eMarqueeRecipe_ip_mike1 },
    { "ID_MARQUEE_SLAPPY",  "ip_slappy",  "source/images/players/photo_pro_ip_slappy.swf",  false, Schema::eMarqueeRecipe_ip_slappy }
};

// The game index also selects the row of mLocations.
BackEndState_PartyPlay::tGameItem BackEndState_PartyPlay::mGames[] =
{
    { "ID_MISSION_TEMPLATE_SKATE_TITLE",          "ID_MISSION_TEMPLATE_SKATE_DESCRIPTION",         "source/images/challenge_icons/icon_partyplay_skate.swf",        false },
    { "ID_MISSION_TEMPLATE_PARTYPLAY_SPOTBATTLE", "ID_MISSION_TEMPLATE_OWN_THE_SPOT_DESCRIPTION",  "source/images/challenge_icons/icon_partyplay_own_the_spot.swf", true }
};

// Per game, the locations: challenge name, world file, portrait, unlock string (an own the spot challenge that must
// be owned when mUseUnlock is set), flags. The remaining entries are zero: a NULL name ends the list.
BackEndState_PartyPlay::tLocationItem BackEndState_PartyPlay::mLocations[2][29] =
{
    {
        { "mp_skate_financial_library",       "BAM", "source/images/locations/05_location_photo_loweroldtown.swf",     "", false, false },
        { "mp_he_a1_skate02",                 "BAM", "source/images/locations/00_location_photo_centralplaza.swf",     "", false, false },
        { "mp_skate_financial_matrix",        "BAM", "source/images/locations/01_location_photo_matrixplaza.swf",      "", false, false },
        { "mp_skate_financial_parkade",       "BAM", "source/images/locations/03_location_photo_parkade.swf",          "", false, false },
        { "mp_skate_suburbs_communitycenter", "BAM", "source/images/locations/08_location_photo_communitycenter.swf",  "", false, false },
        { "mp_skate_suburbs_mansion",         "BAM", "source/images/locations/11_location_photo_pjmansion.swf",        "", false, false },
        { "mp_skate_suburbs_school",          "BAM", "source/images/locations/10_location_photo_elementaryschool.swf", "", false, false },
        { "mp_skate_urbanres_artgallery",     "BAM", "source/images/locations/07_location_photo_artGallery.swf",       "", false, false }
    },
    {
        { "mp_spotbattle_oldtown_warehouststeps", "BAM", "source/images/locations/02_location_photo_walrus.swf",         "",                                 false, false },
        { "mp_spotbattle_financial_matrixrail",   "BAM", "source/images/locations/04_location_photo_30stair.swf",        "",                                 false, false },
        { "mp_spotbattle_urbanres_minimega",      "BAM", "source/images/locations/06_location_photo_minimega.swf",       "",                                 false, false },
        { "mp_spotbattle_suburbs_dumpsters",      "BAM", "source/images/locations/09_location_photo_dumpsterdiving.swf", "",                                 false, false },
        { "mp_spotbattle_financial_xgames",       "BAM", "source/images/locations/13_location_photo_xgames.swf",         "mp_spotbattle_financial_xgames",   true,  true },
        { "mp_spotbattle_outskirts_megapark",     "BAM", "source/images/locations/14_location_photo_megacompound.swf",   "mp_spotbattle_outskirts_megapark", true,  false },
        { "mp_fp_u1_ownspot01",                   "BAM", "source/images/locations/15_location_photo_junkjiving.swf",     "fp_u1_ownspot01",                  true,  false },
        { "mp_fp_u1_ownspot02",                   "BAM", "source/images/locations/16_location_photo_therightgrind.swf",  "fp_u1_ownspot02",                  true,  false },
        { "mp_fp_u1_ownspot03",                   "BAM", "source/images/locations/17_location_photo_rooftorough.swf",    "fp_u1_ownspot03",                  true,  false },
        { "mp_fp_u1_ownspot_04",                  "BAM", "source/images/locations/18_location_photo_bombthebank.swf",    "fp_u1_ownspot04",                  true,  false },
        { "mp_fp_u1_ownspot_05",                  "BAM", "source/images/locations/19_location_photo_nomansland.swf",     "fp_u1_ownspot05",                  true,  false },
        { "mp_fp_u1_ownspot_06",                  "BAM", "source/images/locations/20_location_photo_theoldpool.swf",     "fp_u1_ownspot06",                  true,  false },
        { "mp_fp_u1_ownspot_07",                  "BAM", "source/images/locations/21_location_photo_bigasswall.swf",     "fp_u1_ownspot07",                  true,  false },
        { "mp_fp_u1_ownspot08",                   "BAM", "source/images/locations/22_location_photo_areyounuts.swf",     "fp_u1_ownspot08",                  true,  false },
        { "mp_fp_u1_ownspot_09",                  "BAM", "source/images/locations/23_location_photo_rampedup.swf",       "fp_u1_ownspot09",                  true,  false },
        { "mp_fp_u1_ownspot10",                   "BAM", "source/images/locations/24_location_photo_clankityclank.swf",  "fp_u1_ownspot10",                  true,  false },
        { "mp_fp_u1_ownspot11",                   "BAM", "source/images/locations/25_location_photo_grindinthepark.swf", "fp_u1_ownspot11",                  true,  false },
        { "mp_fp_u1_ownspot12",                   "BAM", "source/images/locations/26_location_photo_lakeside.swf",       "fp_u1_ownspot12",                  true,  false },
        { "mp_fp_u1_ownspot13",                   "BAM", "source/images/locations/27_location_photo_theclaw.swf",        "fp_u1_ownspot13",                  true,  false },
        { "mp_fp_u1_ownspot14",                   "BAM", "source/images/locations/28_location_photo_snakesbank.swf",     "fp_u1_ownspot14",                  true,  false },
        { "mp_fp_u1_ownspot15",                   "BAM", "source/images/locations/29_location_photo_claustrophobia.swf", "fp_u1_ownspot15",                  true,  false },
        { "mp_fp_u1_ownspot_16",                  "BAM", "source/images/locations/30_location_photo_thegauntlet.swf",    "fp_u1_ownspot16",                  true,  false },
        { "mp_fp_u1_ownspot_17",                  "BAM", "source/images/locations/31_location_photo_curvature.swf",      "fp_u1_ownspot17",                  true,  false },
        { "mp_fp_u1_ownspot_18",                  "BAM", "source/images/locations/32_location_photo_aspottostair.swf",   "fp_u1_ownspot18",                  true,  false },
        { "mp_fp_u1_ownspot19",                   "BAM", "source/images/locations/33_location_photo_trafficjam.swf",     "fp_u1_ownspot19",                  true,  false },
        { "mp_fp_u1_ownspot_20",                  "BAM", "source/images/locations/12_location_photo_hellavator.swf",     "fp_u1_ownspot20",                  true,  false }
    }
};




/// Starts with the music player music and a fresh setup.
// 0x838B3E60
BackEndState_PartyPlay::BackEndState_PartyPlay()
{
    mMusicMode = BE::ProfileBackEnd::eMusicMode_MusicPlayer;
    mPartyPlaySelection = ePartyPlaySelection_Normal;
    Clear();
}
/// Unlocks the controller port (any pad may join) and opens the party play screen.
// 0x838B3EC0
void BackEndState_PartyPlay::OnEnter()
{
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().UnlockControllerPort();
    OpenScreen(FE::eSk8FEScreenState_PartyPlay, NULL);
}

// 0x838B3F10
void BackEndState_PartyPlay::Clear()
{
    // A normal entry clears every player; re-entering to change the location or the game (an ePartyPlaySelection
    // set before) keeps the players and goes straight to that step.
    if (mPartyPlaySelection == ePartyPlaySelection_Normal)
    {
        for (int index = 0; index < MAX_PARTY_PLAY_PLAYERS; ++index)
        {
            mPartyPlayFlow[index] = ePartyPlay_NumberOfPlayers;
            mSkaterIndex[index] = -1;
            mControllerIndex[index] = -1;
        }
        mPlayerIndex = 0;
        mPlayerCount = 0;
        mLocationIndex = 0;
        mGameIndex = 0;
    }
    else if (mPartyPlaySelection == ePartyPlaySelection_Location)
    {
        CalculateLocationCount();
        mPartyPlayFlow[mPlayerIndex] = ePartyPlay_LocationSelect;
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, mPartyPlayFlow[mPlayerIndex]);
    }
    else if (mPartyPlaySelection == ePartyPlaySelection_Game)
    {
        mPartyPlayFlow[mPlayerIndex] = ePartyPlay_GameSelect;
        mLocationIndex = 0;
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, mPartyPlayFlow[mPlayerIndex]);
    }

    mTotalProSkater = sizeof(mProSkaters) / sizeof(mProSkaters[0]);
    mTotalMarqueeSkater = sizeof(mMarqueeSkaters) / sizeof(mMarqueeSkaters[0]);
    mTotalSkater = mTotalProSkater + mTotalMarqueeSkater;
}
// 0x838B40F8
void BackEndState_PartyPlay::OnIntroDone()
{
    Clear();
}

// 0x838B4120
void BackEndState_PartyPlay::OnLeave()
{
    CloseScreen(false);
    mPartyPlaySelection = ePartyPlaySelection_Normal;
}
/// Tracks the number of connected controllers and keeps the screen on the current player's step.
// 0x838B4168
void BackEndState_PartyPlay::OnUpdate(unsigned int dT)
{
    mControllerCount = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().GetControllerCount();

    if (mPartyPlaySelection == ePartyPlaySelection_Normal && mPlayerIndex >= 0)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.SetScreenState(mScreenId, mPartyPlayFlow[mPlayerIndex]);
    }
}























/// Back steps back (or leaves for the main menu from the first step); Start joins a player's controller;
/// Next advances; Left/Right cycle the skater, game or location of the current step. Past controller
/// selection only the current player's controller is listened to, except for the game and location steps.
/// \return Always false.
// 0x838B41F8
bool BackEndState_PartyPlay::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        if (mPartyPlayFlow[mPlayerIndex] == ePartyPlay_NumberOfPlayers)
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.SetState(FE::eSk8HUDState_MainMenu, -1);
        }
        else if (mPartyPlaySelection == ePartyPlaySelection_Normal || mPartyPlayFlow[mPlayerIndex] != ePartyPlay_GameSelect)
        {
            // Changing only the game (ePartyPlaySelection_Game) cannot back out of the game step.
            FE::GlobalFEPlaySound(FE::FE_SOUND_PARTY_PLAY_BACK);
            NavigateFlow(BACKWARD);
        }
    }

    if (mPartyPlayFlow[mPlayerIndex] == ePartyPlay_NumberOfPlayers)
    {
        return false;
    }

    if (mPartyPlayFlow[mPlayerIndex] == ePartyPlay_ControllerSelect)
    {
        // The pad that presses Start becomes the current player's controller.
        if (keycode == FE::eAptInput_AptStart)
        {
            mControllerIndex[mPlayerIndex] = controller;
            NavigateFlow(FORWARD);
            FE::GlobalFEPlaySound(FE::FE_SOUND_PARTY_PLAY_START);
        }
    }
    else
    {
        bool valid = false;
        if (mPartyPlayFlow[mPlayerIndex] >= ePartyPlay_GameSelect)
            valid = true;
        else if (mControllerIndex[mPlayerIndex] == controller)
            valid = true;

        if (valid)
        {
            if (keycode == FE::eAptInput_AptNext)
            {
                NavigateFlow(FORWARD);
                FE::GlobalFEPlaySound(FE::FE_SOUND_PARTY_PLAY_ADVANCE);
            }

            if (keycode == FE::eAptInput_AptLeft || keycode == FE::eAptInput_AptRight)
            {
                // The binary reads the console variable here and discards the value.
                (bool)kbEnableDownloadableDEMO;

                if (kbEnableDownloadableDEMO && mPartyPlayFlow[mPlayerIndex] == ePartyPlay_ProSelect && mPlayerIndex == 3)
                {
                    // Demo: no sound for the fourth player's skater selection.
                }
                else
                {
                    if (keycode == FE::eAptInput_AptLeft)
                        FE::GlobalFEPlaySound(FE::FE_SOUND_PARTY_PLAY_PREVIOUS);
                    else
                        FE::GlobalFEPlaySound(FE::FE_SOUND_PARTY_PLAY_NEXT);
                }

                switch (mPartyPlayFlow[mPlayerIndex])
                {
                case ePartyPlay_NumberOfPlayers:    // an empty case group the binary has (enumerator unprovable)
                    break;

                case ePartyPlay_ProSelect:
                    if (keycode == FE::eAptInput_AptLeft)
                        PreviousSkater();
                    else
                        NextSkater();
                    break;

                case ePartyPlay_GameSelect:
                    if (keycode == FE::eAptInput_AptLeft)
                        PreviousGame();
                    else
                        NextGame();
                    CalculateLocationCount();
                    break;

                case ePartyPlay_LocationSelect:
                    if (keycode == FE::eAptInput_AptLeft)
                        PreviousLocation();
                    else
                        NextLocation();
                    break;
                }
            }
        }
    }

    return false;
}


































/// The number of players menu: item 0 is two players.
// 0x838B4510
void BackEndState_PartyPlay::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    mPlayerCount = index + 2;
    NavigateFlow(FORWARD);
}


// 0x838B4558
void BackEndState_PartyPlay::NavigateFlow(int direction)
{
    // Moves the current player's step by direction (FORWARD or BACKWARD) and enters the new step. Backing out of a
    // player's first step returns to the previous player's skater selection; going forward past the game step moves
    // on to the next player's skater selection until every player has one. The last step creates the players, sets
    // up the game back end for the location's challenge and starts it.
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

    mPartyPlayFlow[mPlayerIndex] += direction;
    if (mPartyPlayFlow[mPlayerIndex] <= ePartyPlay_NumberOfPlayers)
    {
        if (mPlayerIndex > 0)
        {
            // Back to the previous player's skater.
            mSkaterIndex[mPlayerIndex] = -1;
            --mPlayerIndex;
            mPartyPlayFlow[mPlayerIndex] = ePartyPlay_ProSelect;
        }
    }

    if (mPlayerIndex >= 0)
    {
        switch (mPartyPlayFlow[mPlayerIndex])
        {
        case ePartyPlay_NumberOfPlayers:
            mPlayerCount = 0;
            mControllerIndex[mPlayerIndex] = -1;
            break;

        case ePartyPlay_ControllerSelect:
            mControllerIndex[mPlayerIndex] = -1;
            break;

        case ePartyPlay_ProSelect:
            if (SkaterAlreadySelected())
                NextSkater();

            if (kbEnableDownloadableDEMO)
            {
                // The demo offers only the pros marked for it.
                if (mSkaterIndex[mPlayerIndex] >= mTotalMarqueeSkater)
                {
                    if (!mProSkaters[mSkaterIndex[mPlayerIndex] - mTotalMarqueeSkater].mUseInDemo)
                        NextSkater();
                }
                else
                {
                    NextSkater();
                }
            }
            fe.SetScreenState(mScreenId, mPartyPlayFlow[mPlayerIndex]);
            break;

        case ePartyPlay_GameSelect:
            if (kbEnableDownloadableDEMO)
                NextGame();

            if (direction > 0)
            {
                // Each player picks a skater first; the game is picked once, after the last player.
                ++mPlayerIndex;
                if (mPlayerIndex < mPlayerCount)
                {
                    NextSkater();
                    NavigateFlow(FORWARD);
                }
                else
                {
                    --mPlayerIndex;
                    fe.SetScreenState(mScreenId, mPartyPlayFlow[mPlayerIndex]);
                }
            }
            else
            {
                fe.SetScreenState(mScreenId, mPartyPlayFlow[mPlayerIndex]);
            }
            break;

        case ePartyPlay_LocationSelect:
            CalculateLocationCount();
            if (kbEnableDownloadableDEMO)
                NextLocation();
            fe.SetScreenState(mScreenId, mPartyPlayFlow[mPlayerIndex]);
            break;

        case ePartyPlay_ToGame:
        {
            if (mPartyPlaySelection == ePartyPlaySelection_Normal)
            {
                BE::PlayersBackEnd *playerBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
                playerBackEnd->ResetPlayers();
                for (int i = 0; i < mPlayerCount; ++i)
                {
                    playerBackEnd->SetPlayerCharacter(i, GetSkaterRecipe(i));
                    playerBackEnd->CreatePlayer(i, BE::PT_Human, i);
                    playerBackEnd->SetPlayerControllerIndex(i, mControllerIndex[i]);
                }
            }

            unsigned __int64 key = Attrib::StringToKey(mLocations[mGameIndex][mLocationIndex].mNameID);
            ChallengeRuntime::cActivity *activity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
            BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

            if (!kbEnableDownloadableDEMO)
                gameBackEnd->SetWorldFile(mLocations[mGameIndex][mLocationIndex].mWorldFileName);

            gameBackEnd->SetLocationName(activity->Location().LocationName);
            gameBackEnd->SetChallengeKey(key);

            if (mPartyPlaySelection == ePartyPlaySelection_Normal)
            {
                fe.StartGameModule();
            }
            else
            {
                // A changed game or location restarts the party play challenge in the running game.
                SK8App->GetFlowMan().SendMessage(new Flow::StateMessage_StartNewPartyPlayChallenge());
            }

            SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Get().StartPartyPlayChallenge(activity);
            break;
        }
        }
    }
}


















// 0x838B4B30
void BackEndState_PartyPlay::SetSelection(ePartyPlaySelection selection)
{
    mPartyPlaySelection = selection;
}
/// Moves a player's controller to the next connected port. Shipped as is: the loop never stops at the first
/// connected port, so it ends on the last connected one in the order tried.
// 0x838B4B48
void BackEndState_PartyPlay::NextController(int index)
{
    for (int i = 0; i < MAX_PARTY_PLAY_PLAYERS; ++i)
    {
        int newIndex = (mControllerIndex[index] + i) % MAX_PARTY_PLAY_PLAYERS;
        bool status = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().GetControllerStatus(newIndex);
        if (status)
            mControllerIndex[index] = newIndex;
    }
}


















/// Whether another player already has the current player's skater.
// 0x838B4C10
bool BackEndState_PartyPlay::SkaterAlreadySelected()
{
    bool selected = false;

    for (int i = 0; i < mPlayerCount; ++i)
    {
        if (i == mPlayerIndex)
            continue;

        if (mSkaterIndex[i] == mSkaterIndex[mPlayerIndex])
            selected = true;
    }

    return selected;
}

/// Selects the current player's next skater (wrapping), skipping, by calling itself again, the skaters the
/// player may not take: in the demo the marquee skaters and the pros not marked for it, otherwise the
/// skaters not unlocked yet (unless the characters easter egg is on), and skaters other players have.
/// Shipped as is: nothing stops the recursion when no skater qualifies.
// 0x838B4CA8
void BackEndState_PartyPlay::NextSkater()
{
    BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));

    bool isCharactersEasterEggUnlocked = easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_CHARACTERUNLOCK, false) == true || easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, false) == true;

    mSkaterIndex[mPlayerIndex]++;
    if (mSkaterIndex[mPlayerIndex] == mTotalSkater)
    {
        mSkaterIndex[mPlayerIndex] = 0;
    }

    if (mSkaterIndex[mPlayerIndex] >= mTotalMarqueeSkater)
    {
        if (kbEnableDownloadableDEMO)
        {
            if (!mProSkaters[mSkaterIndex[mPlayerIndex] - mTotalMarqueeSkater].mUseInDemo)
                NextSkater();
        }
        else if (!isCharactersEasterEggUnlocked)
        {
            // A pro is available once his character is unlocked.

            char name[64];
            Schema::MarqueeSkaterLoader::GetSkaterName(name, sizeof(name), mProSkaters[mSkaterIndex[mPlayerIndex] - mTotalMarqueeSkater].mRecipe);
            BE::UnlockablesBackEnd *unlockBackEnd = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
            if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS, BE::UnlockablesBackEnd::GetStringHash(name)))
                NextSkater();
        }
    }
    else
    {
        if (kbEnableDownloadableDEMO)
        {
            // No marquee skaters in the demo.
            NextSkater();
        }
        else if (mSkaterIndex[mPlayerIndex] < mTotalMarqueeSkater)
        {
            if (!isCharactersEasterEggUnlocked)
            {
                // Same unlock check for a marquee skater.

                char name[64];
                Schema::MarqueeSkaterLoader::GetSkaterName(name, sizeof(name), mMarqueeSkaters[mSkaterIndex[mPlayerIndex]].mRecipe);
                BE::UnlockablesBackEnd *unlockBackEnd = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
                if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS, BE::UnlockablesBackEnd::GetStringHash(name)))
                    NextSkater();
            }
        }
    }

    if (SkaterAlreadySelected())
        NextSkater();
}









/// Selects the next game (wrapping); the demo skips the games not marked for it.
// 0x838B4FA0
void BackEndState_PartyPlay::NextGame()
{
    mGameIndex++;
    if (mGameIndex == sizeof(mGames) / sizeof(mGames[0]))
    {
        mGameIndex = 0;
    }

    if (kbEnableDownloadableDEMO && !mGames[mGameIndex].mUseInDemo)
        NextGame();
}




/// Selects the previous game (wrapping); the demo skips the games not marked for it.
// 0x838B5038
void BackEndState_PartyPlay::PreviousGame()
{
    mGameIndex--;
    if (mGameIndex < 0)
    {
        mGameIndex = sizeof(mGames) / sizeof(mGames[0]) - 1;
    }

    if (kbEnableDownloadableDEMO && !mGames[mGameIndex].mUseInDemo)
        PreviousGame();
}




/// NextSkater backwards.
// 0x838B50D0
void BackEndState_PartyPlay::PreviousSkater()
{
    BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));

    bool isCharactersEasterEggUnlocked = easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_CHARACTERUNLOCK, false) == true || easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, false) == true;

    mSkaterIndex[mPlayerIndex]--;
    if (mSkaterIndex[mPlayerIndex] < 0)
    {
        mSkaterIndex[mPlayerIndex] = mTotalSkater - 1;
    }

    if (mSkaterIndex[mPlayerIndex] >= mTotalMarqueeSkater)
    {
        if (kbEnableDownloadableDEMO)
        {
            if (!mProSkaters[mSkaterIndex[mPlayerIndex] - mTotalMarqueeSkater].mUseInDemo)
                PreviousSkater();
        }
        else if (!isCharactersEasterEggUnlocked)
        {
            char name[64];
            Schema::MarqueeSkaterLoader::GetSkaterName(name, sizeof(name), mProSkaters[mSkaterIndex[mPlayerIndex] - mTotalMarqueeSkater].mRecipe);
            BE::UnlockablesBackEnd *unlockBackEnd = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
            if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS, BE::UnlockablesBackEnd::GetStringHash(name)))
                PreviousSkater();
        }
    }
    else
    {
        if (kbEnableDownloadableDEMO)
        {
            PreviousSkater();
        }
        else if (mSkaterIndex[mPlayerIndex] < mTotalMarqueeSkater)
        {
            if (!isCharactersEasterEggUnlocked)
            {
                char name[64];
                Schema::MarqueeSkaterLoader::GetSkaterName(name, sizeof(name), mMarqueeSkaters[mSkaterIndex[mPlayerIndex]].mRecipe);
                BE::UnlockablesBackEnd *unlockBackEnd = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
                if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS, BE::UnlockablesBackEnd::GetStringHash(name)))
                    PreviousSkater();
            }
        }
    }

    if (SkaterAlreadySelected())
        PreviousSkater();
}











/// Selects the next location of the game (wrapping), skipping, by calling itself again, the locations not in
/// the demo or, unless the locations easter egg is on, those whose own the spot challenge is not owned yet.
/// Shipped as is: the "UNLOCKED" print also follows a skipped location's recursion.
// 0x838B53C8
void BackEndState_PartyPlay::NextLocation()
{
    BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));

    bool isLocationsEasterEggUnlocked = easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_LOCATIONSUNLOCK, false) == true || easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, false) == true;

    mLocationIndex++;
    if (mLocationIndex == mLocationCount)
    {
        mLocationIndex = 0;
    }

    if (kbEnableDownloadableDEMO)
    {
        if (!mLocations[mGameIndex][mLocationIndex].mUseInDemo)
        {
            NextLocation();
        }
    }
    else
    {
        if (!isLocationsEasterEggUnlocked)
        {
            // Locked until its own the spot challenge is owned.
            BE::UnlockablesBackEnd *unlockBackEnd = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
            if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT_OWNED, BE::UnlockablesBackEnd::GetStringHash(mLocations[mGameIndex][mLocationIndex].mUnlockString)) && mLocations[mGameIndex][mLocationIndex].mUseUnlock)
            {
                XCORE_PRINT("FE", "index = %d, %s is locked\n", mLocationIndex, mLocations[mGameIndex][mLocationIndex].mUnlockString);
                NextLocation();
            }
        }
        XCORE_PRINT("FE", "index = %d, %s is UNLOCKED\n", mLocationIndex, mLocations[mGameIndex][mLocationIndex].mUnlockString);
    }
}
/// NextLocation backwards.
// 0x838B5648
void BackEndState_PartyPlay::PreviousLocation()
{
    BE::EasterEggsBackEnd *easterEggsBackEnd = static_cast<BE::EasterEggsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_EASTEREGGS));

    bool isLocationsEasterEggUnlocked = easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_LOCATIONSUNLOCK, false) == true || easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, false) == true;

    mLocationIndex--;
    if (mLocationIndex < 0)
    {
        mLocationIndex = mLocationCount - 1;
    }

    if (kbEnableDownloadableDEMO)
    {
        if (!mLocations[mGameIndex][mLocationIndex].mUseInDemo)
        {
            PreviousLocation();
        }
    }
    else
    {
        if (!isLocationsEasterEggUnlocked)
        {
            BE::UnlockablesBackEnd *unlockBackEnd = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
            if (!unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT_OWNED, BE::UnlockablesBackEnd::GetStringHash(mLocations[mGameIndex][mLocationIndex].mUnlockString)) && mLocations[mGameIndex][mLocationIndex].mUseUnlock)
            {

                XCORE_PRINT("FE", "index = %d, %s is locked\n", mLocationIndex, mLocations[mGameIndex][mLocationIndex].mUnlockString);
                PreviousLocation();
            }
        }
        XCORE_PRINT("FE", "index = %d, %s is UNLOCKED\n", mLocationIndex, mLocations[mGameIndex][mLocationIndex].mUnlockString);
    }
}
/// The location ID string of the selected location's challenge, or "INVALID LOCATION".
// 0x838B58C8
const char *BackEndState_PartyPlay::GetLocationName()
{
    unsigned __int64 key = Attrib::StringToKey(mLocations[mGameIndex][mLocationIndex].mNameID);
    ChallengeRuntime::cActivity *activity = TheSimulation::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);

    XCORE_ASSERT(activity);
    const char *location = activity->LocationID();
    if (location != NULL)
    {
        return location;
    }
    else
    {
        return "INVALID LOCATION";
    }
}
/// Counts the selected game's locations (the list ends at a NULL name) and selects the first.
// 0x838B59A8
void BackEndState_PartyPlay::CalculateLocationCount()
{
    mLocationIndex = 0;
    mLocationCount = 0;
    while (mLocations[mGameIndex][mLocationCount].mNameID != NULL)
    {
        ++mLocationCount;
    }
}

// 0x838B5A10
const char *BackEndState_PartyPlay::GetPortraitFile() const
{
    int index = GetSkaterIndex();
    if (index < mTotalMarqueeSkater)
    {
        return mMarqueeSkaters[index].mFlashPortrait;
    }
    else
    {
        return mProSkaters[index - mTotalMarqueeSkater].mFlashPortrait;
    }
}

// 0x838B5A98
Schema::eMarqueeRecipe BackEndState_PartyPlay::GetSkaterRecipe(int index) const
{
    int marqueeIndex = mSkaterIndex[index];
    if (marqueeIndex < mTotalMarqueeSkater)
    {
        return mMarqueeSkaters[marqueeIndex].mRecipe;
    }
    else
    {
        return mProSkaters[marqueeIndex - mTotalMarqueeSkater].mRecipe;
    }
}

// 0x838B5B18
const char *BackEndState_PartyPlay::GetSkaterName() const
{
    int index = GetSkaterIndex();
    if (index < mTotalMarqueeSkater)
    {
        return mMarqueeSkaters[index].mMarqueeNameID;
    }
    else
    {
        return mProSkaters[index - mTotalMarqueeSkater].mNameID;
    }
}

// 0x838B5B98
const char *BackEndState_PartyPlay::GetSkaterNameFromPlayerIndex(int playerIndex) const
{
    int index = GetSkaterIndex(playerIndex);
    if (index < mTotalMarqueeSkater)
    {
        return mMarqueeSkaters[index].mMarqueeNameID;
    }
    else
    {
        return mProSkaters[index - mTotalMarqueeSkater].mNameID;
    }
}
// 0x838B5C20
int BackEndState_PartyPlay::GetSkaterIndex(int playerIndex) const
{
    XCORE_ASSERT(playerIndex >= 0 && playerIndex < MAX_PARTY_PLAY_PLAYERS);
    return mSkaterIndex[playerIndex];
}

} // namespace Sk8
