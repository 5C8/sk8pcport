// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateShopCmdTranslator: Apt command translator of the skate shop coffee table: sponsor offers and
/// their board/shoe/truck/wheel lists, the sponsor texts and the magazine covers.

#include "skateshopcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_fe.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/skateshop/bestate_shopmagazines.h"
#include "be/bestates/skateshop/bestate_shopsponsers.h"
#include "be/map/be_logbook.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "xcore/impl/xallocator.h"
#include "render/renderman.h"

#include <string.h>

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The challenge progression manager singleton.
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;
/// The core memory allocator singleton.
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

AptNativeFunction *SkateShopCmdTranslator::psMethod_ExitCoffeeTable;
AptNativeFunction *SkateShopCmdTranslator::psMethod_OnMenuSelect;
AptNativeFunction *SkateShopCmdTranslator::psMethod_EnterSponsersState;
AptNativeFunction *SkateShopCmdTranslator::psMethod_EnterMagazinesState;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetMagazineState;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetSponserState;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetSponsorBonusValue;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetAppendString;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetAppendStringNonHash;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetPrimarySponsorMessage;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetSecondarySponsorMessage;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetProfileName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetSkateShopType;
AptNativeFunction *SkateShopCmdTranslator::psMethod_OpenSponsorConfirmationPopup;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetCoverageState;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetBoardCount;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetBoardName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetBoardProName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetBoardInfoName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetBoardIconName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetShoeCount;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetShoeName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetShoeProName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetShoeInfoName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetShoeIconName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetTruckCount;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetTruckName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetTruckProName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetTruckInfoName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetTruckIconName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetWheelCount;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetWheelName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetWheelProName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetWheelInfoName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetWheelIconName;
AptNativeFunction *SkateShopCmdTranslator::psMethod_IsMagUnlocked;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetSponsorStateText;
AptNativeFunction *SkateShopCmdTranslator::psMethod_GetIsSponsorVideoUnlocked;
AptNativeFunction *SkateShopCmdTranslator::psMethod_LoadMagazineThumbnail;

// 0x837ECA88
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void SkateShopCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(ExitCoffeeTable);
    APT_REGISTER_METHOD(OnMenuSelect);
    APT_REGISTER_METHOD(EnterSponsersState);
    APT_REGISTER_METHOD(EnterMagazinesState);
    APT_REGISTER_METHOD(GetMagazineState);
    APT_REGISTER_METHOD(GetSponserState);
    APT_REGISTER_METHOD(GetSponsorBonusValue);

    APT_REGISTER_METHOD(GetAppendString);
    APT_REGISTER_METHOD(GetAppendStringNonHash);
    APT_REGISTER_METHOD(GetPrimarySponsorMessage);
    APT_REGISTER_METHOD(GetSecondarySponsorMessage);
    APT_REGISTER_METHOD(GetSponsorStateText);

    APT_REGISTER_METHOD(GetProfileName);
    APT_REGISTER_METHOD(GetSkateShopType);

    APT_REGISTER_METHOD(OpenSponsorConfirmationPopup);
    APT_REGISTER_METHOD(GetCoverageState);

    APT_REGISTER_METHOD(GetBoardCount);
    APT_REGISTER_METHOD(GetBoardName);
    APT_REGISTER_METHOD(GetBoardProName);
    APT_REGISTER_METHOD(GetBoardInfoName);
    APT_REGISTER_METHOD(GetBoardIconName);
    APT_REGISTER_METHOD(GetShoeCount);
    APT_REGISTER_METHOD(GetShoeName);
    APT_REGISTER_METHOD(GetShoeProName);
    APT_REGISTER_METHOD(GetShoeInfoName);
    APT_REGISTER_METHOD(GetShoeIconName);
    APT_REGISTER_METHOD(GetTruckCount);
    APT_REGISTER_METHOD(GetTruckName);
    APT_REGISTER_METHOD(GetTruckProName);
    APT_REGISTER_METHOD(GetTruckInfoName);
    APT_REGISTER_METHOD(GetTruckIconName);
    APT_REGISTER_METHOD(GetWheelCount);
    APT_REGISTER_METHOD(GetWheelName);
    APT_REGISTER_METHOD(GetWheelProName);
    APT_REGISTER_METHOD(GetWheelInfoName);
    APT_REGISTER_METHOD(GetWheelIconName);

    APT_REGISTER_METHOD(IsMagUnlocked);

    APT_REGISTER_METHOD(LoadMagazineThumbnail);
    APT_REGISTER_METHOD(GetIsSponsorVideoUnlocked);
}

// 0x837ED298
/**
  \brief Leaves the coffee table (pops the back-end state).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 76
AptValue *SkateShopCmdTranslator::sMethod_ExitCoffeeTable(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Get().PopState();
    return AptValueFactory::CreateUndefined();
}

// 0x837ED2D0
/**
  \brief A sponsor movie was picked.
  \param pThis    Unused.
  \param nParams  Two: its row and column (parameters 0 and 1).
  \return         Undefined.
*/
#line 82
AptValue *SkateShopCmdTranslator::sMethod_OnMenuSelect(AptValue *pThis, int nParams)
{
    int sponserMovieRowID = GetIntParam(0);
    int sponserMovieColID = static_cast<int>(GetFloatParam(1));


    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();

    Sk8::BackEndState_ShopSponsers *be_sss = static_cast<Sk8::BackEndState_ShopSponsers *>(be.GetBackEndState(eSk8HUDState_SkateShopSponsers));

    be_sss->OnMenuSelect(sponserMovieRowID, sponserMovieColID);

    return AptValueFactory::CreateUndefined();
}

// 0x837ED348
/**
  \brief Opens the sponsors screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 97
AptValue *SkateShopCmdTranslator::sMethod_EnterSponsersState(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    be.PushState(eSk8HUDState_SkateShopSponsers);

    return AptValueFactory::CreateUndefined();
}

// 0x837ED388
/**
  \brief Opens the magazines screen.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 105
AptValue *SkateShopCmdTranslator::sMethod_EnterMagazinesState(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    be.PushState(eSk8HUDState_SkateShopMagazines);

    return AptValueFactory::CreateUndefined();
}

// 0x837ED3C8
/**
  \brief A magazine cover's state.
  \param pThis    Unused.
  \param nParams  One: the magazine (parameter 0).
  \return         The state as an integer.
*/
#line 113
AptValue *SkateShopCmdTranslator::sMethod_GetMagazineState(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_ShopMagazines *be_ssm = static_cast<Sk8::BackEndState_ShopMagazines *>(be.GetBackEndState(eSk8HUDState_SkateShopMagazines));

    int item = GetIntParam(0);

    return AptValueFactory::CreateInteger(be_ssm->GetMagState(item));
}

// 0x837ED420
/**
  \brief A sponsor offer's state.
  \param pThis    Unused.
  \param nParams  Two: the row (sponsor type) and the item (parameters 0 and 1).
  \return         The Sk8::BackEndState_ShopSponsers::eShopSponsersState as an integer.
*/
#line 123
AptValue *SkateShopCmdTranslator::sMethod_GetSponserState(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_ShopSponsers *be_sss = static_cast<Sk8::BackEndState_ShopSponsers *>(be.GetBackEndState(eSk8HUDState_SkateShopSponsers));

    int row = GetIntParam(0);
    int item = GetIntParam(1);

    return AptValueFactory::CreateInteger(be_sss->GetSponserState(row, item));
}

// 0x837ED488
/**
  \brief Not done in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The placeholder "TO DO".
*/
#line 134
AptValue *SkateShopCmdTranslator::sMethod_GetSponsorBonusValue(AptValue *pThis, int nParams)
{






















    return AptValueFactory::CreateString("TO DO");
}

// 0x837ED4B8
/**
  \brief Two localization ids, localized and joined by the append text.
  \param pThis    Unused.
  \param nParams  Two: the localization ids (parameters 0 and 1).
  \return         The text as a string.
*/
#line 161
AptValue *SkateShopCmdTranslator::sMethod_GetAppendString(AptValue *pThis, int nParams)
{


    unsigned int length;
    unsigned int loc_id = 0xF2C40524; // string id hash
    char localizedString[512];
    char localizedString2[512];
    eastl::basic_string<char,eastl::allocator> text = GetStringParam(0);
    unsigned int hash = EA::Localizer::LocalizerManager::StringHash(text.c_str());
    EA::Localizer::LocalizerManager::GetPackedString(localizedString, 512, hash, true);

    char formattedName[512];
    eastl::basic_string<char,eastl::allocator> text2 = GetStringParam(1);
    unsigned int hash2 = EA::Localizer::LocalizerManager::StringHash(text2.c_str());
    EA::Localizer::LocalizerManager::GetPackedString(localizedString2, 512, hash2, true);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, localizedString, localizedString2);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837ED5D8
/**
  \brief A localization id, localized, joined by the append text to a plain string.
  \param pThis    Unused.
  \param nParams  Two: the localization id and the string (parameters 0 and 1).
  \return         The text as a string.
*/
#line 187
AptValue *SkateShopCmdTranslator::sMethod_GetAppendStringNonHash(AptValue *pThis, int nParams)
{



    unsigned int loc_id = 0xF2C40524; // string id hash
    char localizedString[512];
    char formattedName[512];
    eastl::basic_string<char,eastl::allocator> text = GetStringParam(0);
    unsigned int hash = EA::Localizer::LocalizerManager::StringHash(text.c_str());
    EA::Localizer::LocalizerManager::GetPackedString(localizedString, 512, hash, true);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, localizedString, GetStringParam(1).c_str());
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837ED6C8
/**
  \brief The primary sponsor offer's message with the sponsor's localized name (a placeholder is passed for the other text).
  \param pThis    Unused.
  \param nParams  One: the sponsor's localization id (parameter 0).
  \return         The text as a string.
*/
#line 208
AptValue *SkateShopCmdTranslator::sMethod_GetPrimarySponsorMessage(AptValue *pThis, int nParams)
{


    unsigned int length;
    unsigned int loc_id = 0x8561FE79; // string id hash
    char formattedName[512];
    const char undefinedText[128] = "TD:NONE?";
    const char *localizedString = undefinedText;
    char localizedString2[512];

    eastl::basic_string<char,eastl::allocator> text2 = GetStringParam(0);
    unsigned int hash2 = EA::Localizer::LocalizerManager::StringHash(text2.c_str());
    EA::Localizer::LocalizerManager::GetPackedString(localizedString2, 512, hash2, true);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, localizedString, localizedString2);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837ED7F0
/**
  \brief The secondary sponsor offer's message with the sponsor's and the item type's localized names (a placeholder is passed for the other text).
  \param pThis    Unused.
  \param nParams  Two: the sponsor's and the type's localization ids (parameters 0 and 1).
  \return         The text as a string.
*/
#line 232
AptValue *SkateShopCmdTranslator::sMethod_GetSecondarySponsorMessage(AptValue *pThis, int nParams)
{


    unsigned int length;
    unsigned int loc_id = 0xCCE5BFD8; // string id hash
    char formattedName[512];
    const char undefinedText[128] = "TD:NONE?";
    const char *localizedString = undefinedText;
    char localizedString2[512];
    char localizedStringType[512];
    eastl::basic_string<char,eastl::allocator> text2 = GetStringParam(0);
    unsigned int hash2 = EA::Localizer::LocalizerManager::StringHash(text2.c_str());
    EA::Localizer::LocalizerManager::GetPackedString(localizedString2, 512, hash2, true);


    eastl::basic_string<char,eastl::allocator> text3 = GetStringParam(1);
    unsigned int hash3 = EA::Localizer::LocalizerManager::StringHash(text3.c_str());
    EA::Localizer::LocalizerManager::GetPackedString(localizedStringType, 512, hash3, true);

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, localizedString, localizedStringType, localizedString2);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(formattedName);
}

// 0x837ED958
/**
  \brief The profile's name, marked as not to be localized.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
#line 261
AptValue *SkateShopCmdTranslator::sMethod_GetProfileName(AptValue *pThis, int nParams)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    eastl::basic_string<char,eastl::allocator> nickName("#");
    nickName.append(profileBackEnd->GetProfileName());

    return AptValueFactory::CreateString(nickName.c_str());
}

// 0x837ED9E0
/**
  \brief The skate shop being visited.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::BE::eFESkateShopTypes as an integer.
*/
#line 270
AptValue *SkateShopCmdTranslator::sMethod_GetSkateShopType(AptValue *pThis, int nParams)
{
    Sk8::BE::FEBackEnd *feBackEnd = static_cast<Sk8::BE::FEBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE));
    return AptValueFactory::CreateInteger(feBackEnd->GetSkateShopType());
}

// 0x837EDA20
/**
  \brief Asks whether to accept a sponsor offer that is available.
  \param pThis    Unused.
  \param nParams  Two: the sponsor type and index (parameters 0 and 1).
  \return         Undefined.
*/
#line 276
AptValue *SkateShopCmdTranslator::sMethod_OpenSponsorConfirmationPopup(AptValue *pThis, int nParams)
{
    int sponsorType = GetIntParam(0);
    int sponsorIndex = static_cast<int>(GetFloatParam(1));

    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));

    if (shopbestate->GetSponserState(sponsorType, sponsorIndex) == Sk8::BackEndState_ShopSponsers::eSHOPSPONSERS_NEW)
    {
        shopbestate->SetPendingSponsorship(sponsorType, sponsorIndex);


        FrontEndManager &fe = TheFrontEndManager::Get();
        fe.OpenPopup(eSk8FEPopup_Skateshop_SponsorConfirmation, Sk8::BackEndState_ShopSponsers::SponsorConfirmationPopupCallback, NULL);
    }


    return AptValueFactory::CreateUndefined();
}

// 0x837EDAD0
/**
  \brief The magazine coverage status from the logbook.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::BE::eCoverageStatus as an integer.
*/
#line 297
AptValue *SkateShopCmdTranslator::sMethod_GetCoverageState(AptValue *pThis, int nParams)
{

    Sk8::BE::LogBookBackend *pLogBookBE = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));

    return AptValueFactory::CreateInteger(pLogBookBE->GetCoverageStatus());
}

// 0x837EDB10
/**
  \brief The number of board sponsors.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 306
AptValue *SkateShopCmdTranslator::sMethod_GetBoardCount(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateInteger(shopbestate->GetBoardCount());
}

// 0x837EDB50
/**
  \brief A board sponsor's name.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 313
AptValue *SkateShopCmdTranslator::sMethod_GetBoardName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetBoardName(index));
}

// 0x837EDBA0
/**
  \brief A board sponsor's pro's name.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 321
AptValue *SkateShopCmdTranslator::sMethod_GetBoardProName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetBoardProName(index));
}

// 0x837EDBF0
/**
  \brief A board sponsor's info text.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 329
AptValue *SkateShopCmdTranslator::sMethod_GetBoardInfoName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetBoardInfoName(index));
}

// 0x837EDC40
/**
  \brief A board sponsor's icon.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 337
AptValue *SkateShopCmdTranslator::sMethod_GetBoardIconName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetBoardIconName(index));
}

// 0x837EDC90
/**
  \brief The number of shoe sponsors.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 345
AptValue *SkateShopCmdTranslator::sMethod_GetShoeCount(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateInteger(shopbestate->GetShoeCount());
}

// 0x837EDCD0
/**
  \brief A shoe sponsor's name.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 352
AptValue *SkateShopCmdTranslator::sMethod_GetShoeName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetShoeName(index));
}

// 0x837EDD20
/**
  \brief A shoe sponsor's pro's name.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 360
AptValue *SkateShopCmdTranslator::sMethod_GetShoeProName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetShoeProName(index));
}

// 0x837EDD70
/**
  \brief A shoe sponsor's info text.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 368
AptValue *SkateShopCmdTranslator::sMethod_GetShoeInfoName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetShoeInfoName(index));
}

// 0x837EDDC0
/**
  \brief A shoe sponsor's icon.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 376
AptValue *SkateShopCmdTranslator::sMethod_GetShoeIconName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetShoeIconName(index));
}

// 0x837EDE10
/**
  \brief The number of truck sponsors.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 384
AptValue *SkateShopCmdTranslator::sMethod_GetTruckCount(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateInteger(shopbestate->GetTruckCount());
}

// 0x837EDE50
/**
  \brief A truck sponsor's name.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 391
AptValue *SkateShopCmdTranslator::sMethod_GetTruckName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetTruckName(index));
}

// 0x837EDEA0
/**
  \brief A truck sponsor's pro's name.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 399
AptValue *SkateShopCmdTranslator::sMethod_GetTruckProName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetTruckProName(index));
}

// 0x837EDEF0
/**
  \brief A truck sponsor's info text.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 407
AptValue *SkateShopCmdTranslator::sMethod_GetTruckInfoName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetTruckInfoName(index));
}

// 0x837EDF40
/**
  \brief A truck sponsor's icon.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 415
AptValue *SkateShopCmdTranslator::sMethod_GetTruckIconName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetTruckIconName(index));
}

// 0x837EDF90
/**
  \brief The number of wheel sponsors.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 423
AptValue *SkateShopCmdTranslator::sMethod_GetWheelCount(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateInteger(shopbestate->GetWheelCount());
}

// 0x837EDFD0
/**
  \brief A wheel sponsor's name.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 430
AptValue *SkateShopCmdTranslator::sMethod_GetWheelName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetWheelName(index));
}

// 0x837EE020
/**
  \brief A wheel sponsor's pro's name.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 438
AptValue *SkateShopCmdTranslator::sMethod_GetWheelProName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetWheelProName(index));
}

// 0x837EE070
/**
  \brief A wheel sponsor's info text.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 446
AptValue *SkateShopCmdTranslator::sMethod_GetWheelInfoName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetWheelInfoName(index));
}

// 0x837EE0C0
/**
  \brief A wheel sponsor's icon.
  \param pThis    Unused.
  \param nParams  One: the sponsor index (parameter 0).
  \return         The text as a string.
*/
#line 454
AptValue *SkateShopCmdTranslator::sMethod_GetWheelIconName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetWheelIconName(index));
}

// 0x837EE110
/**
  \brief Whether a magazine cover of the shop's magazine is unlocked: below the coverage reached, the first cover only once its challenge is done.
  \param pThis    Unused.
  \param nParams  One: the cover index (parameter 0).
  \return         A number (1 unlocked, 0 locked); false outside the street and punk shops.
*/
#line 462
AptValue *SkateShopCmdTranslator::sMethod_IsMagUnlocked(AptValue *pThis, int nParams)
{
    int index = static_cast<int>(GetFloatParam(0));

    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));

    bool unlocked = false;

    Sk8::BE::FEBackEnd *feBackEnd = static_cast<Sk8::BE::FEBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE));
    if (feBackEnd->GetSkateShopType() == Sk8::BE::eFESkateShopTypes_Street)
    {
        int skaterCoverageCount = profileBackEnd->GetHeroCoverageIndex();
        if (skaterCoverageCount == 1 && !TheProgressionManager::Get().IsChallengeCompleted("he_u4_goto01"))
            skaterCoverageCount = 0;

        return AptValueFactory::CreateInteger(index < skaterCoverageCount);
    }
    else if (feBackEnd->GetSkateShopType() == Sk8::BE::eFESkateShopTypes_Punk)
    {
        int thrasherCoverageCount = profileBackEnd->GetAntiHeroCoverageIndex();

        if (thrasherCoverageCount == 1 && !TheProgressionManager::Get().IsChallengeCompleted("ah_u3_follow01"))
            thrasherCoverageCount = 0;

        return AptValueFactory::CreateInteger(index < thrasherCoverageCount);
    }

    return AptValueFactory::CreateBoolean(unlocked);
}

// 0x837EE290
/**
  \brief A sponsor offer's state text.
  \param pThis    Unused.
  \param nParams  Two: the sponsor type and index (parameters 0 and 1).
  \return         The text as a string.
*/
#line 493
AptValue *SkateShopCmdTranslator::sMethod_GetSponsorStateText(AptValue *pThis, int nParams)
{
    int sponsor = GetIntParam(0);
    int index = static_cast<int>(GetFloatParam(1));

    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateString(shopbestate->GetSponsorStateText(sponsor, index));
}

// 0x837EE300
/**
  \brief Whether a sponsor's video is unlocked.
  \param pThis    Unused.
  \param nParams  Two: the sponsor type and index (parameters 0 and 1).
  \return         A boolean.
*/
#line 503
AptValue *SkateShopCmdTranslator::sMethod_GetIsSponsorVideoUnlocked(AptValue *pThis, int nParams)
{
    int sponsortype = GetIntParam(0);
    int index = GetIntParam(1);

    Sk8::BackEndState_ShopSponsers *shopbestate = static_cast<Sk8::BackEndState_ShopSponsers *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_SkateShopSponsers));
    return AptValueFactory::CreateBoolean(shopbestate->GetIsSponsorVideoUnlocked(sponsortype, index));
}

// 0x837EE360
/**
  \brief Loads a magazine cover into the front-end picture: the cover photo (cropped to the magazine's aspect) when unlocked, else the online placeholder texture.
  \param pThis    Unused.
  \param nParams  One: the cover index in the shop's magazine (parameter 0).
  \return         Undefined.
*/
#line 514
AptValue *SkateShopCmdTranslator::sMethod_LoadMagazineThumbnail(AptValue *pThis, int nParams)
{
    int index = static_cast<int>(GetFloatParam(0));



    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    eastl::basic_string<char,eastl::allocator> jpgToLoad;

    FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();
    fePic->Reset();

    EA::Allocator::ICoreAllocator &allocator = TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);
    JPEG::tImageData imgData;
    assman::cAssetID assetID;

    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_ShopMagazines *be_ssm = static_cast<Sk8::BackEndState_ShopMagazines *>(be.GetBackEndState(eSk8HUDState_SkateShopMagazines));
    float width = 0.0f;
    float height = 0.0f;

    const float pictureWidth = 640.0f;
    const float pictureHeight = 360.0f;

    Sk8::BE::UnlockablesBackEnd *unlockBackEnd = static_cast<Sk8::BE::UnlockablesBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_UNLOCKABLES));

    Sk8::BE::FEBackEnd *feBackEnd = static_cast<Sk8::BE::FEBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE));

    // The street shop's covers (Skater) follow the punk shop's (Thrasher) in the coverage list.
    index = feBackEnd->GetSkateShopType() == Sk8::BE::eFESkateShopTypes_Street ? index + 7 : index;
    XCORE_ASSERT(index >= 0 && index < 14);
    Sk8::BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES coverageType = static_cast<Sk8::BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES>(index);

    if (unlockBackEnd->IsUnlocked(Sk8::BE::UnlockablesBackEnd::eUNLOCK_COVERAGE, index))
    {
        bool bOKAY = JPEG::ReadJPEG(profileBackEnd->GetMagazineCoveragePhotoBuffer(coverageType), profileBackEnd->GetMagazineCoveragePhotoBufferSize(coverageType), imgData, allocator, true);
        XCORE_ASSERT(bOKAY);
        be_ssm->GetMagCoverWidthHeight(coverageType, width, height);

        bool bOk = Sk8::Render::RenderMan::Get()->GetImageOperateMan()->GetTextureAssetFromJPEG(imgData, assetID, kMemCategory_FE);
        XCORE_ASSERT(bOk);
        // Crop the photo's width to the cover's aspect, centred.
        const float scaledWidth = height / pictureHeight * pictureWidth;


        rw::math::vpu::Vector2 uv0((1.0f - width / scaledWidth) * 0.5f, 0.0f);
        rw::math::vpu::Vector2 uv1(1.0f - (1.0f - width / scaledWidth) * 0.5f, 0.0f);
        rw::math::vpu::Vector2 uv2(1.0f - (1.0f - width / scaledWidth) * 0.5f, 1.0f);
        rw::math::vpu::Vector2 uv3((1.0f - width / scaledWidth) * 0.5f, 1.0f);


        fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FEMediaBrowserJPEGTextureFromAsset(assetID, pictureWidth, pictureHeight, uv0, uv1, uv2, uv3));
    }
    else
    {
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(0));
    }

    delete[] imgData.data;

    fePic->Setup(1);

    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
