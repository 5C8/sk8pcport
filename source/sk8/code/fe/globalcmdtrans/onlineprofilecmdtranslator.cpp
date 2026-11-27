// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::OnlineProfileCmdTranslator: the "onlineprofile" Apt command translator, which gives the online
/// profile screens the viewed profile's name, ranked statistics, rankings, progression and media headers.

#include "onlineprofilecmdtranslator.h"

#include "aptvaluefactory.h"
#include "netmessages.h"
#include "AptValue/aptboolean.h"
#include "AptValue/aptinteger.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_profile.h"
#include "Localizer/localizer.hpp"

#include <exception>

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the profile state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/// Localized string labels (hashes) of the profile texts; their text lives in the language data.
enum
{
    kLabel_ProfileName = 0xC032A44A,      ///< The profile name line (GetName).
    kLabel_ProfileMediaHeader = 0x18A9386A ///< Another player's shared media header (GetMediaHeader).
};

AptNativeFunction *OnlineProfileCmdTranslator::psMethod_IsDataInitialized;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetName;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRankedRacePoints;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRankedTrickPoints;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRankedTotalPoints;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRankedTrickPlayed;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRankedRacePlayed;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRankedTotalPlayed;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRankedTrickWins;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRankedRaceWins;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetBestEvent;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetOverallRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetTrickRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetSkateRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetOwnTheSpotRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetJamRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetBestTrickRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRaceRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetDeathRaceRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetP2PRank;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_IsProgressionInitialized;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetRaceProgression;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetTrickProgression;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetProfileType;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetMediaHeader;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetPhotoHeader;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetVideoHeader;
AptNativeFunction *OnlineProfileCmdTranslator::psMethod_GetIsFromGuide;

// 0x837C1768
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void OnlineProfileCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(IsDataInitialized);
    APT_REGISTER_METHOD(GetName);
    APT_REGISTER_METHOD(GetRankedRacePoints);
    APT_REGISTER_METHOD(GetRankedTrickPoints);
    APT_REGISTER_METHOD(GetRankedTotalPoints);
    APT_REGISTER_METHOD(GetRankedTrickPlayed);
    APT_REGISTER_METHOD(GetRankedTotalPlayed);
    APT_REGISTER_METHOD(GetRankedRacePlayed);
    APT_REGISTER_METHOD(GetRankedTrickWins);
    APT_REGISTER_METHOD(GetRankedRaceWins);
    APT_REGISTER_METHOD(GetBestEvent);

    APT_REGISTER_METHOD(IsProgressionInitialized);
    APT_REGISTER_METHOD(GetRaceProgression);
    APT_REGISTER_METHOD(GetTrickProgression);

    APT_REGISTER_METHOD(GetOverallRank);
    APT_REGISTER_METHOD(GetTrickRank);
    APT_REGISTER_METHOD(GetSkateRank);
    APT_REGISTER_METHOD(GetOwnTheSpotRank);
    APT_REGISTER_METHOD(GetJamRank);
    APT_REGISTER_METHOD(GetBestTrickRank);

    APT_REGISTER_METHOD(GetRaceRank);
    APT_REGISTER_METHOD(GetDeathRaceRank);
    APT_REGISTER_METHOD(GetP2PRank);

    APT_REGISTER_METHOD(GetProfileType);
    APT_REGISTER_METHOD(GetMediaHeader);
    APT_REGISTER_METHOD(GetVideoHeader);
    APT_REGISTER_METHOD(GetPhotoHeader);

    APT_REGISTER_METHOD(GetIsFromGuide);
}

// 0x837C1D38
/**
  \brief Whether the profile state has its data.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_IsDataInitialized(AptValue *pThis, int nParams)
{
    return AptBoolean::Create(GetBEStateProfile()->IsInitialized());
}

// 0x837C1D68
/**
  \brief The profile name line.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The localized text as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetName(AptValue *pThis, int nParams)
{
    char buf[34];

    EA::Localizer::LocalizerManager::FormatString(buf, kLabel_ProfileName, GetBEStateProfile()->GetProfileName());
    return AptValueFactory::CreateString(buf);
}

// 0x837C1DB0
/**
  \brief The profile's ranked race points.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count, formatted, as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRankedRacePoints(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    EA::Localizer::LocalizerManager::FormatNumber(buf, be->GetNumRacePoints(), true, 0);
    return AptValueFactory::CreateString(buf);
}

// 0x837C1E00
/**
  \brief The profile's ranked trick points.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count, formatted, as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRankedTrickPoints(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    EA::Localizer::LocalizerManager::FormatNumber(buf, be->GetNumTrickPoints(), true, 0);
    return AptValueFactory::CreateString(buf);
}

// 0x837C1E50
/**
  \brief The profile's total ranked points.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count, formatted, as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRankedTotalPoints(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    EA::Localizer::LocalizerManager::FormatNumber(buf, be->GetNumTotalPoints(), true, 0);
    return AptValueFactory::CreateString(buf);
}

// 0x837C1EA0
/**
  \brief The number of ranked trick challenges the profile played.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count, formatted, as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRankedTrickPlayed(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    EA::Localizer::LocalizerManager::FormatNumber(buf, be->GetNumRankedTrick(), true, 0);
    return AptValueFactory::CreateString(buf);
}

// 0x837C1EF0
/**
  \brief The number of ranked races the profile played.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count, formatted, as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRankedRacePlayed(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    EA::Localizer::LocalizerManager::FormatNumber(buf, be->GetNumRankedRace(), true, 0);
    return AptValueFactory::CreateString(buf);
}

// 0x837C1F40
/**
  \brief The number of ranked challenges the profile played.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count, formatted, as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRankedTotalPlayed(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    EA::Localizer::LocalizerManager::FormatNumber(buf, be->GetNumTotal(), true, 0);
    return AptValueFactory::CreateString(buf);
}

// 0x837C1F90
/**
  \brief The number of ranked trick challenges the profile won.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count, formatted, as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRankedTrickWins(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    EA::Localizer::LocalizerManager::FormatNumber(buf, be->GetNumTrickWins(), true, 0);
    return AptValueFactory::CreateString(buf);
}

// 0x837C1FE0
/**
  \brief The number of ranked races the profile won.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count, formatted, as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRankedRaceWins(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    EA::Localizer::LocalizerManager::FormatNumber(buf, be->GetNumRaceWins(), true, 0);
    return AptValueFactory::CreateString(buf);
}

// 0x837C2030
/**
  \brief The name of the profile's best event.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetBestEvent(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    return AptValueFactory::CreateString(be->GetBestEventString());
}

// 0x837C2068
/**
  \brief The profile's overall ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetOverallRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetOverallRank());
    return AptValueFactory::CreateString(buf);
}

// 0x837C20B0
/**
  \brief The profile's trick ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetTrickRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetTrickRank());
    return AptValueFactory::CreateString(buf);
}

// 0x837C20F8
/**
  \brief The profile's S.K.A.T.E. ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetSkateRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetEventRank(Net::Challenge_SKATE));
    return AptValueFactory::CreateString(buf);
}

// 0x837C2148
/**
  \brief The profile's Own the Spot ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetOwnTheSpotRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetEventRank(Net::Challenge_OwnTheSpot));
    return AptValueFactory::CreateString(buf);
}

// 0x837C2198
/**
  \brief The profile's jam ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetJamRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetEventRank(Net::Challenge_Jam));
    return AptValueFactory::CreateString(buf);
}

// 0x837C21E8
/**
  \brief The profile's best trick ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetBestTrickRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetEventRank(Net::Challenge_BestTrick));
    return AptValueFactory::CreateString(buf);
}

// 0x837C2238
/**
  \brief The profile's race ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRaceRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetRaceRank());
    return AptValueFactory::CreateString(buf);
}

// 0x837C2280
/**
  \brief The profile's death race ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetDeathRaceRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetEventRank(Net::Challenge_DeathRace));
    return AptValueFactory::CreateString(buf);
}

// 0x837C22D0
/**
  \brief The profile's point-to-point (spot race) ranking position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position, formatted (or "not ranked"), as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetP2PRank(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    char buf[16];

    FormatRankingOutput(buf, be->GetEventRank(Net::Challenge_SpotRace));
    return AptValueFactory::CreateString(buf);
}

// 0x837C2320
/**
  \brief Whether the profile state has the progression data.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_IsProgressionInitialized(AptValue *pThis, int nParams)
{
    return AptBoolean::Create(GetBEStateProfile()->GetIsProgressionInitialized());
}

// 0x837C2350
/**
  \brief The profile's race progression level.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Net::ProgressionLevel value as an integer.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetRaceProgression(AptValue *pThis, int nParams)
{
    return AptInteger::Create(GetBEStateProfile()->GetRaceProgressionLevel());
}

// 0x837C2380
/**
  \brief The profile's trick progression level.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Net::ProgressionLevel value as an integer.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetTrickProgression(AptValue *pThis, int nParams)
{
    return AptInteger::Create(GetBEStateProfile()->GetTrickProgressionLevel());
}

// 0x837C23B0
/**
  \brief Whether the viewed profile is the player's own or another player's.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::eOnlineProfileType value as an integer.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetProfileType(AptValue *pThis, int nParams)
{
    return AptInteger::Create(BE::OnlineBackEnd::GetProfileType());
}

// 0x837C23E0
/**
  \brief The header of the shared media screen: the player's own, or another player's with the profile name.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetMediaHeader(AptValue *pThis, int nParams)
{
    char buf[128];

    if (BE::OnlineBackEnd::GetProfileType() == BE::eONLINE_PROFILE_PERSONAL)
    {
        rw::core::stdc::Snprintf(buf, sizeof(buf), "ID_MEDIA_MY_SHARED_MEDIA_HEADER");
    }
    else
    {
        EA::Localizer::LocalizerManager::FormatString(buf, kLabel_ProfileMediaHeader, GetBEStateProfile()->GetProfileName());
    }

    return AptValueFactory::CreateString(buf);
}

// 0x837C2450
/**
  \brief The header of the shared photos screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The string id as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetPhotoHeader(AptValue *pThis, int nParams)
{
    if (BE::OnlineBackEnd::GetProfileType() == BE::eONLINE_PROFILE_PERSONAL)
    {
        return AptValueFactory::CreateString("ID_MEDIA_MY_SHARED_MEDIA_HEADER");
    }
    else
    {
        return AptValueFactory::CreateString("ID_SIDEKICK_SKATE_PROFILE_HEADER_PHOTOS");
    }
}

// 0x837C24A0
/**
  \brief The header of the shared videos screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The string id as a string.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetVideoHeader(AptValue *pThis, int nParams)
{
    if (BE::OnlineBackEnd::GetProfileType() == BE::eONLINE_PROFILE_PERSONAL)
    {
        return AptValueFactory::CreateString("ID_MEDIA_MY_SHARED_MEDIA_HEADER");
    }
    else
    {
        return AptValueFactory::CreateString("ID_SIDEKICK_SKATE_PROFILE_HEADER_VIDEOS");
    }
}

// 0x837C24F0
/**
  \brief Whether the profile was opened from the Xbox guide.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The result as a boolean.
*/
AptValue *OnlineProfileCmdTranslator::sMethod_GetIsFromGuide(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Profile *be = GetBEStateProfile();
    return AptValueFactory::CreateBoolean(be->GetIsFromGuide());
}

// 0x83834B10
/**
  \brief The back end's profile state.
  \return The state.
*/
// The binary has this as a COMDAT among the header inlines, so it was defined inline here.
inline Sk8::BackEndState_Profile *OnlineProfileCmdTranslator::GetBEStateProfile()
{
    return static_cast<Sk8::BackEndState_Profile *>(TheStateManagerBackEnd::Get().GetBackEndState(eSk8HUDState_Profile));
}

// 0x837C2528
/**
  \brief Formats a ranking position, or the "not ranked" string id for a negative one.
  \param buf  The output buffer.
  \param val  The position; negative when not ranked.
*/
void OnlineProfileCmdTranslator::FormatRankingOutput(char *buf, int val)
{
    if (val < 0)
    {
        strcpy(buf, "ID_ONLINE_NOT_RANKED");
    }
    else
    {
        EA::Localizer::LocalizerManager::FormatNumber(buf, val, true);
    }
}

} // namespace FE
} // namespace Sk8
